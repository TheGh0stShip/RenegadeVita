#!/usr/bin/env python3
"""Campaign-wide script binding closure (static, read-only, deterministic).

For M13 and M01..M11 (optionally M00) this joins every script attachment found
in retail data against the sources that are actually selected for the Vita
target:

* level data (.ldd/.lsd): persisted, spawner and CombatManager start scripts;
* preset definitions (always.dbs objects.ddb plus the mission .ddb overlays);
* cinematic .txt `Attach_Script` commands (mission archives, always.dat and
  Always2.dat) parsed with the original Test_Cinematic loader rules.

Checks: registration present in a TU selected by CMake, no registration name
collisions (the original ScriptRegistrar matches names with stricmp, so
collisions are case-insensitive), parameter-read indices versus supplied value
counts (original Get_Parameter(int) returns "" outside the supplied range),
literal source-to-source attachments, and sender/receiver consistency of the
script custom-event constants.

Nothing is built, launched or executed.  Retail archives and the optional retail
Scripts2.dll are opened read-only; the generated JSON/Markdown contain script
names, counts, member names and offsets only (no parameter values or payloads).
Unresolved bindings block content acceptance regardless of DLL token evidence.
The one exception is a registry receipt (tools/retail_script_registry.py). It
identifies every registration in the original DLL, not strings. When the
Vita-selected registrations equal it, apart from the port's own scripts named in
PORT_SCRIPTS, a name missing from both cannot be created by the retail game
either and is reported as matching retail.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re

from tools.audit_cinematic_command_coverage import CAMPAIGN, SHARED, classify, parse_payload
from tools.audit_m13_level_owners import chunks, definitions, level_records, reference_fields
from tools.audit_mission_content_bindings import constant_branch_code, masked
from tools.audit_mission_event_routes import numeric_constants
from tools.audit_mission_text_routes import constant_id
from tools.audit_script_parameter_reads import descriptor_names, reads
from tools.check_m13_script_coverage import DECLARE, selected_owners
from tools.renegade_cinematic_dependency_scan import MixArchive
from tools.retail_script_registry import RECEIPT, digest

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_DATA = ROOT / 'retail-pc' / 'Data'
SCOPE = ['M00_Tutorial.mix'] + CAMPAIGN
SEVERITIES = ('blocks completion', 'requires review', 'matches retail')
MISSION_OWNERS = {'Mission00.cpp': 'M00', 'Mission01.cpp': 'M01', 'Mission02.cpp': 'M02',
                  'Mission03.cpp': 'M03', 'Mission04.cpp': 'M04', 'Mission05.cpp': 'M05',
                  'Mission06.cpp': 'M06', 'Mission07.cpp': 'M07', 'mission08.cpp': 'M08',
                  'Mission09.cpp': 'M09', 'Mission10.cpp': 'M10', 'Mission11.cpp': 'M11',
                  'MissionX0.cpp': 'M13'}
# CUSTOM_EVENT_SYSTEM_FIRST (gameobjobserver.h): engine-originated events.
SYSTEM_EVENT_FIRST = 1000000000
# Scripts that the port adds and the retail DLL does not have: exact name and
# parameter descriptor. No retail level, preset or cinematic can name them.
PORT_SCRIPTS = {
    # Attached to the tutorial's controller by Mission00.cpp. It shows hints for
    # the controls of the Vita; the retail script and voices name the keyboard's.
    'MTU_Lesson_Hints': '',
}
STRING = re.compile(r'"(?:\\.|[^"\\])*"')
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.MULTILINE)
CUSTOM_DEF = re.compile(r'\bCustom\s*\(\s*GameObject\s*\*\s*\w+\s*,\s*int\s+(\w+)\s*,\s*int\s+(\w+)\s*,[^)]*\)\s*(?:const\s*)?\{')


# --------------------------------------------------------------------------
# Source scanning
# --------------------------------------------------------------------------

def scan_registrations(directory, selected):
    """Every DECLARE_SCRIPT in directory/*.cpp; `selected` is the compiled TU set."""
    rows = []
    for path in sorted(directory.glob('*.cpp')):
        text = path.read_text(encoding='latin1')
        source = constant_branch_code(masked(text))
        code = masked(source, strings=True)
        declarations = list(DECLARE.finditer(code))
        for index, match in enumerate(declarations):
            end = declarations[index + 1].start() if index + 1 < len(declarations) else len(source)
            desc = re.match(r'\s*((?:"(?:\\.|[^"\\])*"\s*)+)\)', source[match.end():])
            descriptor = ''.join(eval_literal(s) for s in STRING.findall(desc[1])) if desc else None
            rows.append({'name': match[1], 'owner': path.name,
                         'line': source.count('\n', 0, match.start()) + 1,
                         'descriptor': descriptor, 'body': source[match.end():end],
                         'start': match.start(), 'compiled': path.name in selected})
    return rows


def eval_literal(token):
    import ast
    return ast.literal_eval(token)


def registry_findings(rows):
    by_name = defaultdict(list)
    for row in rows:
        by_name[row['name'].lower()].append(row)
    findings = []
    for key, group in sorted(by_name.items()):
        if len(group) < 2:
            continue
        compiled = [row for row in group if row['compiled']]
        spellings = sorted({row['name'] for row in group})
        severity = 'blocks completion' if len(compiled) > 1 else 'requires review'
        findings.append({'kind': 'registration_name_collision', 'name': key, 'spellings': spellings,
                         'owners': sorted(f"{row['owner']}:{row['line']}" for row in group),
                         'compiled_count': len(compiled), 'severity': severity})
    return findings, by_name


def include_closure(directory, path, seen=None, depth=3):
    """Texts of local quoted includes (case-insensitive lookup), shallow depth."""
    seen = set() if seen is None else seen
    names = {item.name.lower(): item for item in directory.iterdir()} if directory.is_dir() else {}
    texts = []
    source = path.read_text(encoding='latin1')
    if depth:
        for include in INCLUDE.findall(masked(source)):
            target = names.get(include.replace('\\', '/').split('/')[-1].lower())
            if target and target.suffix.lower() == '.h' and target not in seen:
                seen.add(target)
                texts.extend(include_closure(directory, target, seen, depth - 1))
    texts.append(source)
    return texts


CALL = re.compile(r'\bCommands\s*->\s*(\w+)\s*\(')


def find_calls(source, code, wanted):
    """Linear scan of `Commands->X(...)` calls; `code` is masked(source, strings=True)."""
    pairs = {'(': ')', '[': ']', '{': '}'}
    for match in CALL.finditer(code):
        if match[1] not in wanted:
            continue
        stack, begin, spans = [')'], match.end(), []
        for pos in range(match.end(), len(code)):
            char = code[pos]
            if char in pairs:
                stack.append(pairs[char])
            elif char in ')]}':
                if not stack or stack.pop() != char:
                    break
                if not stack:
                    spans.append(source[begin:pos].strip())
                    break
            elif char == ',' and len(stack) == 1:
                spans.append(source[begin:pos].strip())
                begin = pos + 1
        else:
            continue
        yield {'command': match[1], 'offset': match.start(), 'arguments': spans}


def brace_body(code, open_index):
    depth = 0
    for pos in range(open_index, len(code)):
        depth += (code[pos] == '{') - (code[pos] == '}')
        if depth == 0:
            return pos + 1
    return len(code)


def admitted_event_values(code, type_name):
    """An early return for everything except a literal list admits those values."""
    # Only accept a pure conjunction on the same argument. A negative test
    # alone, a mixed condition or a return at the end proves no such path.
    reject = re.compile(re.escape(type_name) + r'\s*!=\s*([A-Za-z_]\w*|-?\d+)')
    guards = re.finditer(r'\bif\s*\(([^(){};]+)\)\s*'
                         r'(?:return\s*;|\{\s*return\s*;\s*\})\s*(?=[^}\s])', code)
    for guard in guards:
        terms = [reject.fullmatch(term.strip()) for term in guard[1].split('&&')]
        if all(terms):
            yield from (term[1] for term in terms)


def receiver_values(body, constants, type_name):
    """Values compared against the Custom() type argument inside one body."""
    code = masked(body, strings=True)
    exact, lows, highs, computed = set(), [], [], []

    def resolve(expression):
        expression = expression.strip()
        value = constant_id(expression, constants)
        return value

    for match in re.finditer(r'\b' + re.escape(type_name) + r'\s*(==|>=|<=|>|<)\s*([A-Za-z_]\w*(?:\s*[+-]\s*\w+)?|-?\d+)', code):
        value = resolve(match[2])
        if value is None:
            computed.append(match[2].strip())
        elif match[1] == '==':
            exact.add(value)
        elif match[1] in ('>=', '>'):
            lows.append(value + (match[1] == '>'))
        else:
            highs.append(value - (match[1] == '<'))
    for match in re.finditer(r'([A-Za-z_]\w*|-?\d+)\s*==\s*' + re.escape(type_name) + r'\b', code):
        value = resolve(match[1])
        if value is None:
            computed.append(match[1])
        else:
            exact.add(value)
    for expression in admitted_event_values(code, type_name):
        value = resolve(expression)
        if value is None:
            computed.append(expression)
        else:
            exact.add(value)
    for match in re.finditer(r'\bcase\s+([^:;]+?)\s*:', code):
        value = resolve(match[1])
        if value is None:
            computed.append(match[1].strip())
        else:
            exact.add(value)
    span = (min(lows) if lows else None, max(highs) if highs else None) if (lows or highs) else None
    return {'exact': sorted(exact), 'range': span, 'computed': sorted(set(computed))}


def scan_events(directory, registrations):
    """Per TU: custom-event senders/receivers and literal Attach_Script calls (static, narrow)."""
    by_file = defaultdict(list)
    for row in registrations:
        by_file[row['owner']].append(row)
    senders, receivers, attachments = [], [], []
    names_used = defaultdict(lambda: defaultdict(set))
    for path in sorted(directory.glob('*.cpp')):
        text = path.read_text(encoding='latin1')
        constants = numeric_constants('\n'.join(include_closure(directory, path)))
        own = constant_branch_code(masked(text))
        code = masked(own, strings=True)
        scripts = sorted(by_file.get(path.name, []), key=lambda row: row['start'])

        def owner_of(offset):
            current = None
            for row in scripts:
                if row['start'] <= offset:
                    current = row['name']
            return current

        for call in find_calls(own, code, ('Send_Custom_Event', 'Attach_Script')):
            args = call['arguments']
            if call['command'] == 'Attach_Script':
                if len(args) >= 2:
                    attachments.append({'owner': path.name, 'script': owner_of(call['offset']),
                                        'target': literal_text(args[1])})
                continue
            if len(args) < 3:
                continue
            expression = args[2]
            value = constant_id(expression, constants)
            if re.fullmatch(r'[A-Za-z_]\w*', expression.strip()):
                names_used[expression.strip()][path.name].add(value)
            param = args[3].strip() if len(args) > 3 else ''
            param_value = (constant_id(param, constants) if re.fullmatch(r'[A-Za-z_]\w*', param) else None)
            senders.append({'owner': path.name, 'script': owner_of(call['offset']),
                            'expression': ' '.join(expression.split()), 'value': value,
                            'param_value': param_value})
        for match in CUSTOM_DEF.finditer(code):
            end = brace_body(code, match.end() - 1)
            info = receiver_values(own[match.end() - 1:end], constants, match[1])
            info['param_exact'] = receiver_values(own[match.end() - 1:end], constants, match[2])['exact']
            body = code[match.end() - 1:end]
            tokens = re.findall(r'(?:==|\bcase)\s*([A-Za-z_]\w*)', body)
            tokens.extend(admitted_event_values(body, match[1]))
            for token in tokens:
                if token in constants:
                    names_used[token][path.name].add(int(constants[token]))
            receivers.append({'owner': path.name, 'script': owner_of(match.start()), **info})
    return senders, receivers, names_used, attachments


def retail_names(registrations, receipt, port_scripts=PORT_SCRIPTS):
    """Lower-case retail registry, or None unless the compiled registry equals it.

    The receipt keeps a digest of every retail name and descriptor. Equality
    makes the compiled source list a faithful copy of the retail list. The
    port's own scripts have to be there exactly as listed and are then left out.
    """
    table = {row['name']: row['descriptor'] for row in registrations if row['compiled']}
    for name, descriptor in port_scripts.items():
        if table.pop(name, None) != descriptor:
            return None
    if not receipt or not receipt.get('dlls') or None in table.values():
        return None
    if any(row['registry_sha256'] != digest(table) or row['registrations'] != len(table)
           for row in receipt['dlls']):
        return None
    return {name.lower() for name in table}


def attachment_findings(registry, attachments, compiled, retail=None):
    """Literal Commands->Attach_Script(obj, "Name", ...) in compiled script units."""
    findings = []
    for row in attachments:
        if row['owner'] not in compiled or row['target'] is None:
            continue
        group = registry.get(row['target'].lower())
        if not group:
            findings.append({'kind': 'literal_attach_unregistered', 'script': row['script'],
                             'owner': row['owner'], 'target': row['target'],
                             'severity': unknown_severity(row['target'], retail)})
        elif not any(item['compiled'] for item in group):
            findings.append({'kind': 'literal_attach_uncompiled', 'script': row['script'],
                             'owner': row['owner'], 'target': row['target'], 'severity': 'blocks completion'})
    return findings


def event_findings(senders, receivers, names_used, compiled, cinematic_types):
    """Value-level sender/receiver closure plus cross-TU constant-name conflicts."""
    findings = []

    def covered(value, only_compiled, param=False):
        for row in receivers:
            if only_compiled and row['owner'] not in compiled:
                continue
            if value in row['exact'] or (param and value in row.get('param_exact', ())):
                return True
            lo, hi = row['range'] or (None, None)
            if row['range'] and (lo is None or value >= lo) and (hi is None or value <= hi):
                return True
        return False

    sent_values = defaultdict(set)
    for row in senders:
        if row['value'] is None:
            continue
        sent_values[row['value']].add(row['owner'])
        if row.get('param_value'):
            sent_values[row['param_value']].add(row['owner'])
        if row['owner'] not in compiled:
            continue
        identities = [row['value']] + ([row['param_value']] if row.get('param_value') else [])
        if any(covered(v, True, True) for v in identities) or row['value'] >= SYSTEM_EVENT_FIRST:
            continue
        if any(covered(v, False, True) for v in identities):
            findings.append({'kind': 'receiver_only_in_uncompiled_unit', 'value': row['value'],
                             'sender': f"{row['owner']}:{row['script']}", 'severity': 'blocks completion'})
        else:
            findings.append({'kind': 'sender_without_receiver', 'value': row['value'],
                             'sender': f"{row['owner']}:{row['script']}", 'severity': 'requires review'})
    summary = defaultdict(lambda: {'senders_literal': 0, 'senders_computed': 0, 'receiver_values': 0,
                                   'receiver_values_without_literal_sender': 0, 'range_receivers': 0})
    for row in senders:
        summary[row['owner']]['senders_literal' if row['value'] is not None else 'senders_computed'] += 1
    for row in receivers:
        if row['owner'] not in compiled:
            continue
        entry = summary[row['owner']]
        entry['range_receivers'] += row['range'] is not None
        for value in sorted(set(row['exact']) | set(row.get('param_exact', ()))):
            entry['receiver_values'] += 1
            if value < SYSTEM_EVENT_FIRST and value not in sent_values and value not in cinematic_types:
                entry['receiver_values_without_literal_sender'] += 1
    for value in sorted(cinematic_types):
        if value < SYSTEM_EVENT_FIRST and not covered(value, True):
            findings.append({'kind': 'cinematic_send_custom_without_receiver', 'value': value,
                             'severity': 'requires review'})
    # Different units can resolve the same constant name to different values.
    sent_names = defaultdict(lambda: defaultdict(set))
    for row in senders:
        if re.fullmatch(r'[A-Za-z_]\w*', row['expression']) and row['value'] is not None:
            sent_names[row['expression']][row['owner']].add(row['value'])
    reused = []
    for name, per_owner in sorted(sent_names.items()):
        for owner, values in sorted(per_owner.items()):
            others = {o: {v for v in vals if v is not None} for o, vals in names_used.get(name, {}).items() if o != owner}
            if any(vals and not (vals & values) for vals in others.values()):
                reused.append(name)
                break
    return findings, {'per_unit': {k: dict(v) for k, v in sorted(summary.items())},
                      'cross_unit_constant_name_reuse': reused}


def literal_text(expression):
    tokens = STRING.findall(expression.strip())
    if not tokens or STRING.sub('', expression).strip():
        return None
    return ''.join(eval_literal(token) for token in tokens)


# --------------------------------------------------------------------------
# Binding classification
# --------------------------------------------------------------------------

def value_count(parameters):
    return None if parameters is None else (parameters.count(',') + 1 if parameters else 0)


_READS = {}


def cached_reads(row, descriptor):
    key = (row['owner'], row['name'])
    if key not in _READS:
        _READS[key] = reads(row['body'], descriptor)
    return _READS[key]


def unknown_severity(name, retail):
    """ScriptRegistrar returns NULL for an unknown name and every caller skips it."""
    return 'matches retail' if retail is not None and name.lower() not in retail else 'blocks completion'


def classify_binding(binding, group, dll_names, placed, retail=None):
    """Findings for one authored binding. `group` = registrations sharing the name."""
    findings = []
    name = binding['name']
    in_dll = None if dll_names is None else name.lower() in dll_names
    if retail is not None:
        in_dll = name.lower() in retail
    compiled = [row for row in group if row['compiled']]
    if not group or not compiled:
        # Token scans cannot exclude another provider or dynamic attachment.
        # Placement only covers direct references, not script-created presets.
        # Only the complete retail registry settles an unknown name.
        severity = 'blocks completion' if group else unknown_severity(name, retail)
        findings.append({'kind': 'unregistered_script' if not group else 'registered_in_uncompiled_unit',
                         'severity': severity, 'in_retail_dll': in_dll, 'placed': placed,
                         'owners': sorted({row['owner'] for row in group})})
        return findings
    row = compiled[0]
    supplied = value_count(binding.get('parameters'))
    descriptor = row['descriptor']
    if descriptor is None:
        findings.append({'kind': 'descriptor_not_literal', 'severity': 'blocks completion'})
        return findings
    names = descriptor_names(descriptor) if descriptor else []
    if supplied is not None and supplied > len(names):
        findings.append({'kind': 'excess_supplied_values', 'severity': 'requires review',
                         'supplied': supplied, 'descriptor': len(names)})
    if supplied is not None and supplied < len(names):
        findings.append({'kind': 'fewer_supplied_values', 'severity': 'requires review',
                         'supplied': supplied, 'descriptor': len(names)})
    for read in cached_reads(row, descriptor):
        index = read['index']
        if read['category'] == 'literal_name_absent':
            findings.append({'kind': 'read_name_absent_from_descriptor', 'severity': 'requires review',
                             'read': read['name']})
        elif read['category'] in ('literal_name_matches', 'literal_index') and index is not None:
            if index >= len(names) and read['category'] == 'literal_index':
                findings.append({'kind': 'read_index_beyond_descriptor', 'severity': 'requires review',
                                 'index': index, 'descriptor': len(names)})
            elif supplied is not None and index >= supplied:
                findings.append({'kind': 'read_beyond_supplied_values', 'severity': 'requires review',
                                 'index': index, 'supplied': supplied})
    unique = {}
    for item in findings:
        unique[json.dumps(item, sort_keys=True)] = item
    return list(unique.values())


# --------------------------------------------------------------------------
# Retail data
# --------------------------------------------------------------------------

def preset_closure(defs, level):
    """Typed-reference closure from level-placed definitions (no script inference)."""
    pending = {row['definition_id'] for row in level['objects'] + level['spawners'] + level['physics']
               if row.get('definition_id')}
    reached = set()
    while pending:
        key = pending.pop()
        if key in reached or key not in defs:
            continue
        reached.add(key)
        pending.update(set(defs[key]['definition_references']) - reached)
    return reached


def mission_rows(data, name, schema, always_defs, sends):
    mission = MixArchive(data / name)
    defs = dict(always_defs)
    members = sorted(mission.entries)
    overlay_ids = set()
    for member in members:
        if member.endswith('.ddb'):
            overlay = definitions(chunks(mission.read_binary(member)), schema)
            overlay_ids.update(overlay)
            defs.update(overlay)
    level = {'script_records': [], 'objects': [], 'spawners': [], 'physics': []}
    for member in members:
        if member.endswith(('.ldd', '.lsd')):
            record = level_records(chunks(mission.read_binary(member)))
            for row in record['script_records']:
                level['script_records'].append({**row, 'member': member})
            for key in ('objects', 'spawners', 'physics'):
                level[key].extend(record[key])
    placed = preset_closure(defs, level)
    rows = []
    for binding in level['script_records']:
        rows.append({'source': 'level:' + binding['binding_kind'], 'name': binding['name'],
                     'location': f"{binding['member']}@{binding['offset']}",
                     'parameters': binding.get('parameters'), 'placed': True})
    for key in sorted(defs):
        if key not in placed and key not in overlay_ids:
            continue
        for binding in defs[key]['script_bindings']:
            rows.append({'source': 'preset', 'name': binding['name'],
                         'location': f"definition {key} ({defs[key]['name']})",
                         'parameters': binding.get('parameters'), 'placed': key in placed})
    cinematic = []
    for member in members:
        if not member.endswith('.txt'):
            continue
        records, _ = parse_payload(mission.read_binary(member))
        cinematic.extend(cinematic_attachments(member, records, name, sends))
    return {'rows': rows, 'cinematic': cinematic, 'definitions': len(defs), 'placed_definitions': len(placed),
            'placed_ids': placed, 'overlay_definitions': len(overlay_ids),
            'sha256': hashlib.sha256((data / name).read_bytes()).hexdigest()}


def cinematic_attachments(member, records, archive, sends):
    """Attach_Script rows; Send_Custom type arguments are collected into `sends`."""
    result = []
    for record in records:
        info = classify(record)
        if info['command'] == 'Send_Custom' and len(info['args']) > 1:
            try:
                sends.add(int(info['args'][1]))
            except ValueError:
                pass
        if info['command'] != 'Attach_Script':
            continue
        args = info['args']
        result.append({'source': 'cinematic', 'name': args[1] if len(args) > 1 else '',
                       'location': f"{archive}:{member}:{record['line']}",
                       'parameters': args[2] if len(args) > 2 else None, 'placed': True, 'archive': archive})
    return result


def shared_cinematics(data, sends):
    """Resolve the two shared DAT providers in FileFactoryList order.

    Retain displaced bindings for inspection. A shadowed Send_Custom must
    not count as a sender for the selected cinematic. Loose files, mission
    overrides and runtime activation still require independent evidence.
    """
    result = []
    selected = {}
    displaced = []
    for name in ('Always2.dat', 'always.dat'):
        if not (data / name).exists():
            continue
        archive = MixArchive(data / name)
        for member in sorted(archive.entries):
            if member.endswith('.txt'):
                records, _ = parse_payload(archive.read_binary(member))
                winner = selected.setdefault(member.lower(), name)
                if winner == name:
                    result.extend(cinematic_attachments(member, records, name, sends))
                else:
                    hidden_sends = set()
                    rows = cinematic_attachments(member, records, name, hidden_sends)
                    displaced.append({'member': member, 'selected': winner, 'shadowed': name,
                                      'attachments': rows, 'send_types': sorted(hidden_sends)})
    return result, displaced


def dll_script_names(paths):
    """Lower-case printable runs in retail DLLs; membership proves presence only."""
    paths = [path for path in paths or [] if path.exists()]
    if not paths:
        return None
    return {run.decode('latin1').lower() for path in paths
            for run in re.findall(rb'[A-Za-z0-9_]{4,}', path.read_bytes())}


# --------------------------------------------------------------------------
# Driver
# --------------------------------------------------------------------------

def event_surface(rows):
    """Compare individual literals. Extending a receiver does not remove its old cases."""
    result = set()
    for row in rows:
        owner = (row['owner'], row['script'] or '')
        if 'value' in row:
            result.add((*owner, 'send', row['value'], row.get('param_value')))
            continue
        result.add((*owner, 'receiver'))
        for field in ('exact', 'param_exact'):
            result.update((*owner, field, value) for value in row.get(field, ()))
        if row.get('range') is not None:
            result.add((*owner, 'range', *row['range']))
    return result


def build_report(root, data, maps, dll_paths, receipt=None):
    scripts_dir = root / 'staging/scripts'
    selected = selected_owners(root)['vita']
    registrations = scan_registrations(scripts_dir, selected)
    collisions, registry = registry_findings(registrations)
    dll_names = dll_script_names(dll_paths)
    retail = retail_names(registrations, receipt)
    compiled = set(selected)
    report = {'schema_version': 2, 'evidence_class': 'static_authored_metadata_and_cmake_selection',
              'content_inventory_complete': False, 'play_test_ready': False,
              'runtime_or_physical_acceptance': False, 'maps': {}, 'findings': [],
              'registrations': {'total': len(registrations),
                                'compiled': sum(row['compiled'] for row in registrations),
                                'uncompiled_units': sorted({row['owner'] for row in registrations if not row['compiled']}),
                                'compiled_units': len(compiled)}}
    report['findings'].extend({**item, 'scope': 'registry'} for item in collisions)
    senders, receivers, names_used, attachments = scan_events(scripts_dir, registrations)
    report['findings'].extend({**item, 'scope': 'source'} for item in attachment_findings(
        registry, attachments, compiled, retail))
    schema = reference_fields(root)
    always_defs = definitions(chunks(MixArchive(data / 'always.dbs').read_binary('objects.ddb')), schema)
    cinematic_values = set()
    shared, report['shadowed_shared_controls'] = shared_cinematics(data, cinematic_values)
    all_rows, placed_anywhere = {}, set()
    for name in maps:
        result = mission_rows(data, name, schema, always_defs, cinematic_values)
        all_rows[name] = result['rows'] + result['cinematic']
        placed_anywhere.update(result['placed_ids'])
        report['maps'][name] = {'archive_sha256': result['sha256'], 'definitions': result['definitions'],
                                'overlay_definitions': result['overlay_definitions'],
                                'placed_definitions': len(result['placed_ids'])}
    all_rows['objects.ddb (all presets)'] = [
        {'source': 'preset', 'name': binding['name'], 'location': f"definition {key} ({always_defs[key]['name']})",
         'parameters': binding.get('parameters'), 'placed': key in placed_anywhere}
        for key in sorted(always_defs) for binding in always_defs[key]['script_bindings']]
    report['maps']['objects.ddb (all presets)'] = {
        'archive_sha256': hashlib.sha256((data / 'always.dbs').read_bytes()).hexdigest(),
        'definitions': len(always_defs), 'placed_definitions': len(placed_anywhere & set(always_defs))}
    all_rows['always.dat+Always2.dat'] = shared
    report['maps']['always.dat+Always2.dat'] = {'archive_sha256': {
        n: hashlib.sha256((data / n).read_bytes()).hexdigest() for n in SHARED if (data / n).exists()}}
    found, report['custom_event_summary'] = event_findings(
        senders, receivers, names_used, compiled, cinematic_values)
    report['findings'].extend({**item, 'scope': 'custom_events'} for item in found)
    up_dir = root / 'upstream/CnC_Renegade/Code/Scripts'
    if up_dir.is_dir():
        up = scan_events(up_dir, scan_registrations(up_dir, set()))
        for label, mine, theirs in (('senders', senders, up[0]), ('receivers', receivers, up[1])):
            staged, original = event_surface(mine), event_surface(theirs)
            for change, delta, severity in (('removed', original - staged, 'blocks completion'),
                                            ('added', staged - original, 'requires review')):
                if delta:
                    report['findings'].append({
                        'scope': 'custom_events', 'kind': 'patched_event_surface_' + change,
                        'which': label, 'count': len(delta), 'severity': severity,
                        'items': sorted(':'.join(map(str, item)) for item in delta)})
        report['custom_event_summary']['staging_matches_upstream_event_surface'] = not any(
            f['kind'].startswith('patched_event_surface_') for f in report['findings'])
    for name, rows in all_rows.items():
        counts, per_source = Counter(), Counter()
        unresolved = []
        distinct = set()
        for row in rows:
            per_source[row['source']] += 1
            distinct.add(row['name'].lower())
            group = registry.get(row['name'].lower(), [])
            for finding in classify_binding(row, group, dll_names, row['placed'], retail):
                counts[(finding['kind'], finding['severity'])] += 1
                if finding['kind'] in ('unregistered_script', 'registered_in_uncompiled_unit',
                                       'descriptor_not_literal'):
                    unresolved.append({'name': row['name'], 'source': row['source'],
                                       'location': row['location'], **finding})
        report['maps'][name].update({
            'bindings': len(rows), 'distinct_scripts': len(distinct),
            'by_source': dict(sorted(per_source.items())),
            'finding_counts': {f'{kind} [{severity}]': n for (kind, severity), n in sorted(counts.items())},
            'unresolved': sorted(unresolved, key=lambda r: (r['name'], r['location']))})
    report['findings'].sort(key=lambda r: json.dumps(r, sort_keys=True))
    totals = Counter()
    for row in report['maps'].values():
        for key, count in row.get('finding_counts', {}).items():
            totals[key] += count
    report['binding_finding_totals'] = dict(sorted(totals.items()))
    report['severity_totals'] = dict(sorted(Counter(
        item['severity'] for item in report['findings']).items()))
    for name, row in report['maps'].items():
        for item in row.get('unresolved', []):
            report['severity_totals'][item['severity']] = report['severity_totals'].get(item['severity'], 0) + 1
    report['retail_registry'] = None if not receipt else {
        'matches_compiled': retail is not None, 'port_scripts': sorted(PORT_SCRIPTS), 'dlls': receipt['dlls']}
    report['dll'] = None if dll_names is None else {
        'files': {path.name: hashlib.sha256(path.read_bytes()).hexdigest() for path in dll_paths if path.exists()},
        'tokens': len(dll_names),
        # Calibration: how many compiled source registrations the DLL token match recognises.
        'compiled_source_names_found': sum(row['name'].lower() in dll_names for row in registrations if row['compiled']),
        'compiled_source_names': sum(row['compiled'] for row in registrations)}
    report['uncompiled_registrations'] = [
        {'name': row['name'], 'owner': row['owner'],
         'in_retail_dll': row['name'].lower() in retail if retail is not None else
         None if dll_names is None else row['name'].lower() in dll_names}
        for row in registrations if not row['compiled']]
    report['limits'] = [
        'Static joins only: authored bindings do not prove instantiation, zone entry or callback execution.',
        'Parameter reads resolve literal names/indices only; computed reads are not judged.',
        'Custom-event pairing is value-level across scripts (senders target dynamic objects); receiver ranges are approximate.',
        'Preset placement uses typed definition references from level-placed objects; script-created presets are not inferred.',
        'DLL scans record printable tokens only. Absence cannot establish retail behavior.',
        'Host/static evidence is not Vita3K or physical acceptance.']
    report['tool_sha256'] = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
    return report


def headline(report):
    maps = [row for row in report['maps'].values() if 'bindings' in row]
    unresolved = [item for row in maps for item in row['unresolved']]
    by_severity = Counter(item['severity'] for item in unresolved)
    blocking = by_severity.get('blocks completion', 0) + sum(
        item['severity'] == 'blocks completion' for item in report['findings'])
    return (f"Of {sum(row['bindings'] for row in maps)} authored bindings across {len(maps)} scopes, "
            f"**{len(unresolved)} remain unresolved** in the selected source. "
            f"The decoded retail registry also lacks the names used by {by_severity.get('matches retail', 0)} of those bindings. "
            f"The static checks flagged {blocking} potential completion blocker{'s' if blocking != 1 else ''}. "
            'The `matches retail` label compares registrations only. Each unresolved binding still needs '
            'a gameplay impact review. Mission progression and gameplay parity remain open.')


def retail_lines(report):
    row = report.get('retail_registry')
    if not row:
        return []
    names = ', '.join(f"`{d['file']}` linked {d['linked_utc']} (SHA-256 `{d['sha256']}`)" for d in row['dlls'])
    own = ', '.join(f'`{name}`' for name in row.get('port_scripts', []))
    state = ('equal the Vita-selected registrations in name and parameter descriptor' if row['matches_compiled']
             else '**differ** from the Vita-selected registrations') + (f", apart from the port's own {own}" if own else '')
    return ['## Retail registry', '',
            f"The {row['dlls'][0]['registrations']} registrations decoded from {names} {state}. "
            'The receipt comes from `tools/retail_script_registry.py`. ScriptRegistrar::CreateScript returns NULL '
            'for a name outside its list. Object presets, spawners, cinematics, Attach_Script and save loading '
            'all skip that script and continue.', '']


def render_markdown(report):
    if report.get('schema_version') != 2:
        raise ValueError('Rescan the selected retail data before rendering legacy severity labels')
    lines = ['# Campaign script binding closure', '',
             'Generated by `python3 -m tools.audit_campaign_script_closure` from static data and source selection.',
             'Scope: M00, M01..M11, M13 level data, objects.ddb presets with mission overlays, and cinematic `Attach_Script` text commands.', '',
             '## Headline', '',
             headline(report), '',
             '## Registry and CMake selection', '',
             f"- Registrations in `staging/scripts`: **{report['registrations']['total']}**; in Vita-selected units: **{report['registrations']['compiled']}**.",
             f"- Vita-selected script units: {report['registrations']['compiled_units']}; units with registrations that are not selected: "
             + (', '.join(f'`{u}`' for u in report['registrations']['uncompiled_units']) or 'none') + '.', '',
             *retail_lines(report),
             '## Per mission', '',
             '| Map | Bindings | Distinct scripts | Sources | Unresolved | Findings by kind [severity] |', '| --- | --- | --- | --- | --- | --- |']
    for name, row in report['maps'].items():
        if 'bindings' not in row:
            continue
        kinds = '; '.join(f'{k} x{v}' for k, v in row['finding_counts'].items()) or 'none'
        sources = ', '.join(f'{k} {v}' for k, v in row['by_source'].items())
        lines.append(f"| {name} | {row['bindings']} | {row['distinct_scripts']} | {sources} | {len(row['unresolved'])} | {kinds} |")
    if report.get('shadowed_shared_controls'):
        lines += ['', '## Shared archive overrides', '',
                  'Binding totals use the first available shared DAT control. '
                  'Loose files and mission overrides require a runtime check.', '']
        for control in report['shadowed_shared_controls']:
            names = ', '.join(f"`{r['name']}`" for r in control['attachments']) or 'none'
            lines.append(f"- `{control['member']}` uses `{control['selected']}` ahead of "
                         f"`{control['shadowed']}`. Displaced attachments include {names}.")
    lines += ['', '## Unresolved bindings', '']
    unresolved = [(name, item) for name, row in report['maps'].items() for item in row.get('unresolved', [])]
    if not unresolved:
        lines.append('None.')
    else:
        lines += ['| Map | Script | Source | Location | Kind | Severity | In retail Scripts DLLs |', '| --- | --- | --- | --- | --- | --- | --- |']
        for name, item in unresolved:
            lines.append(f"| {name} | `{item['name']}` | {item['source']} | {item['location']} | {item['kind']} | {item['severity']} | {item.get('in_retail_dll')} |")
    lines += ['', '## Registry, source-attachment and custom-event findings', '']
    if not report['findings']:
        lines.append('None.')
    else:
        lines += ['| Scope | Kind | Severity | Detail |', '| --- | --- | --- | --- |']
        for item in report['findings']:
            detail = {k: v for k, v in item.items() if k not in ('scope', 'kind', 'severity')}
            lines.append(f"| {item['scope']} | {item['kind']} | {item['severity']} | `{json.dumps(detail, sort_keys=True)}` |")
    summary = report['custom_event_summary']
    lines += ['', '## Custom-event closure per script unit', '',
              'Staged and upstream event sets match '
              f"**{summary.get('staging_matches_upstream_event_surface')}**. "
              'The comparison excludes multiplicity and cannot resolve dynamic event identities.', '',
              '| Unit | Literal senders | Computed senders | Receiver values | Without literal sender | Range receivers |',
              '| --- | --- | --- | --- | --- | --- |']
    for unit, row in summary['per_unit'].items():
        lines.append(f"| {unit} | {row['senders_literal']} | {row['senders_computed']} | {row['receiver_values']} | "
                     f"{row['receiver_values_without_literal_sender']} | {row['range_receivers']} |")
    lines += ['', 'Constant names reused with different values across translation units include '
              + (', '.join(f'`{n}`' for n in summary['cross_unit_constant_name_reuse']) or 'none') + '.', '',
              '## Registrations in units that are not selected for the Vita target', '',
              '| Script | Unit | In retail DLL |', '| --- | --- | --- |']
    for row in report['uncompiled_registrations']:
        lines.append(f"| `{row['name']}` | {row['owner']} | {row['in_retail_dll']} |")
    dll = report['dll']
    if dll:
        lines += ['', f"Retail DLL token calibration: {dll['compiled_source_names_found']} of {dll['compiled_source_names']} "
                  f"Vita-compiled source registrations are recognised in {', '.join(sorted(dll['files']))}."]
    lines += ['', '## Severity totals', '', '```json', json.dumps(report['severity_totals'], indent=2), '```',
              '', 'Binding findings include unresolved registrations and parameter reads requiring review.', '',
              '```json', json.dumps(report['binding_finding_totals'], indent=2), '```', '',
              '## Limits', ''] + [f'- {text}' for text in report['limits']]
    return '\n'.join(lines) + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--data', type=Path, default=DEFAULT_DATA)
    parser.add_argument('--retail-dll', type=Path, action='append', dest='dlls')
    parser.add_argument('--registry', type=Path, default=RECEIPT, help='retail registry receipt')
    parser.add_argument('--map', action='append', dest='maps')
    parser.add_argument('--json', type=Path)
    parser.add_argument('--render-json', type=Path, help='render --markdown from a saved --json without rescanning')
    parser.add_argument('--markdown', type=Path)
    args = parser.parse_args()
    if args.render_json:
        args.markdown.write_text(render_markdown(json.loads(args.render_json.read_text())))
        return
    receipt = json.loads(args.registry.read_text()) if args.registry.exists() else None
    report = build_report(args.root, args.data, args.maps or SCOPE, args.dlls, receipt)
    if args.json:
        args.json.write_text(json.dumps(report, indent=2, sort_keys=True) + '\n')
    if args.markdown:
        args.markdown.write_text(render_markdown(report))
    print(json.dumps({'maps': len(report['maps']), 'findings': len(report['findings']),
                      'severity_totals': report['severity_totals']}, sort_keys=True))


if __name__ == '__main__':
    main()
