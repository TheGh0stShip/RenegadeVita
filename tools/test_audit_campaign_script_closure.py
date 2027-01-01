import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path

from tools import audit_campaign_script_closure as closure


SOURCE_A = '''
#define EV_PING 1001
#define EV_PONG 1002
enum { EV_RANGE_LOW = 2000, EV_RANGE_HIGH = 2010 };
DECLARE_SCRIPT(Alpha_Script, "Zone:int,Name:string")
{
	void Created(GameObject *obj) {
		int zone = Get_Int_Parameter("Zone");
		const char *extra = Get_Parameter(5);
		Commands->Send_Custom_Event(obj, obj, EV_PING, 0, 0);
		Commands->Send_Custom_Event(obj, obj, 3333, 0, 0);
		Commands->Attach_Script(obj, "Beta_Script", "1");
		Commands->Attach_Script(obj, "Missing_Script", "1");
	}
	void Custom(GameObject *obj, int type, int param, GameObject *sender) {
		if (type == EV_PONG) { }
		if (type >= EV_RANGE_LOW && type <= EV_RANGE_HIGH) { }
		switch (type) { case 7: break; }
	}
};
DECLARE_SCRIPT(Beta_Script, "")
{
	void Custom(GameObject *obj, int type, int param, GameObject *sender) {
		if (type == EV_PING) { }
	}
};
#if 0
DECLARE_SCRIPT(Disabled_Script, "")
#endif
'''
SOURCE_B = '''
DECLARE_SCRIPT(alpha_script, "")
{
};
DECLARE_SCRIPT(Gamma_Script, "A:int")
{
};
'''


class ClosureTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = Path(self.tmp.name)
        (self.dir / 'Mission01.cpp').write_text(SOURCE_A)
        (self.dir / 'Other.cpp').write_text(SOURCE_B)
        self.rows = closure.scan_registrations(self.dir, {'Mission01.cpp'})

    def tearDown(self):
        self.tmp.cleanup()

    def test_registrations_skip_disabled_code_and_record_selection(self):
        names = {row['name']: row['compiled'] for row in self.rows}
        self.assertNotIn('Disabled_Script', names)
        self.assertTrue(names['Alpha_Script'])
        self.assertFalse(names['Gamma_Script'])
        self.assertEqual(next(r for r in self.rows if r['name'] == 'Alpha_Script')['descriptor'],
                         'Zone:int,Name:string')

    def test_collisions_are_case_insensitive_and_severity_tracks_compilation(self):
        findings, registry = closure.registry_findings(self.rows)
        self.assertEqual([f['name'] for f in findings], ['alpha_script'])
        self.assertEqual(findings[0]['severity'], 'requires review')  # only one copy is compiled
        self.assertEqual(len(registry['alpha_script']), 2)
        both = closure.scan_registrations(self.dir, {'Mission01.cpp', 'Other.cpp'})
        self.assertEqual(closure.registry_findings(both)[0][0]['severity'], 'blocks completion')

    def test_binding_classification(self):
        _, registry = closure.registry_findings(self.rows)
        dll = {'alpha_script'}

        def kinds(name, parameters, placed=True, dll_names=dll):
            group = registry.get(name.lower(), [])
            return {(f['kind'], f['severity']) for f in closure.classify_binding(
                {'name': name, 'parameters': parameters}, group, dll_names, placed)}

        self.assertEqual(kinds('Nope_Script', '', dll_names=set()),
                         {('unregistered_script', 'blocks completion')})
        self.assertEqual(kinds('Nope_Script', '', placed=False, dll_names=None),
                         {('unregistered_script', 'blocks completion')})
        self.assertEqual(kinds('Nope_Script', '', dll_names={'nope_script'}),
                         {('unregistered_script', 'blocks completion')})
        self.assertEqual(kinds('Nope_Script', '', placed=False, dll_names={'nope_script'}),
                         {('unregistered_script', 'blocks completion')})
        self.assertEqual(kinds('Gamma_Script', '1', dll_names={'gamma_script'}),
                         {('registered_in_uncompiled_unit', 'blocks completion')})
        found = kinds('Alpha_Script', '')
        self.assertIn(('fewer_supplied_values', 'requires review'), found)
        self.assertIn(('read_beyond_supplied_values', 'requires review'), found)
        self.assertIn(('read_index_beyond_descriptor', 'requires review'), found)
        self.assertIn(('excess_supplied_values', 'requires review'), kinds('Beta_Script', '1,2'))

    def test_events_and_literal_attachments(self):
        senders, receivers, names, attachments = closure.scan_events(self.dir, self.rows)
        self.assertEqual({r['value'] for r in senders}, {1001, 3333})
        alpha = next(r for r in receivers if r['script'] == 'Alpha_Script')
        self.assertEqual(alpha['exact'], [7, 1002])
        self.assertEqual(alpha['range'], (2000, 2010))
        compiled = {'Mission01.cpp'}
        found, summary = closure.event_findings(senders, receivers, names, compiled, {2005, 9999})
        values = {(f['kind'], f['value']) for f in found}
        self.assertIn(('sender_without_receiver', 3333), values)
        self.assertNotIn(('sender_without_receiver', 1001), values)
        self.assertIn(('cinematic_send_custom_without_receiver', 9999), values)
        self.assertNotIn(('cinematic_send_custom_without_receiver', 2005), values)
        self.assertEqual(summary['per_unit']['Mission01.cpp']['senders_literal'], 2)
        # A receiver living only in an unselected unit is a port-side gap.
        found, _ = closure.event_findings(senders, receivers, names, set(), set())
        self.assertEqual(found, [])
        _, registry = closure.registry_findings(self.rows)
        attach = closure.attachment_findings(registry, attachments, compiled)
        self.assertEqual([(f['target'], f['severity']) for f in attach], [('Missing_Script', 'blocks completion')])

    def test_only_an_equal_retail_registry_settles_an_unknown_name(self):
        compiled = [row for row in self.rows if row['compiled']]
        table = {row['name']: row['descriptor'] for row in compiled}
        receipt = {'dlls': [{'registrations': len(table), 'registry_sha256': closure.digest(table)}]}
        retail = closure.retail_names(self.rows, receipt, {})
        self.assertEqual(retail, {'alpha_script', 'beta_script'})
        for changed in ({**table, 'Extra_Script': ''}, {**table, 'Beta_Script': 'A:int'}):
            other = {'dlls': [{'registrations': len(changed), 'registry_sha256': closure.digest(changed)}]}
            self.assertIsNone(closure.retail_names(self.rows, other, {}))
        self.assertIsNone(closure.retail_names(self.rows, None, {}))
        _, registry = closure.registry_findings(self.rows)
        binding = {'name': 'Nope_Script', 'parameters': ''}
        self.assertEqual(closure.classify_binding(binding, [], None, True, retail)[0]['severity'], 'matches retail')
        self.assertEqual(closure.classify_binding(binding, [], None, True, None)[0]['severity'], 'blocks completion')
        gamma = {'name': 'Gamma_Script', 'parameters': '1'}
        self.assertEqual(closure.classify_binding(gamma, registry['gamma_script'], None, True, retail)[0]['severity'],
                         'blocks completion')

    def test_missing_in_both_registries_still_counts_as_unresolved(self):
        report = {'maps': {'M08': {'bindings': 4, 'unresolved': [
            {'severity': 'matches retail'}, {'severity': 'blocks completion'}]}},
            'findings': []}
        headline = closure.headline(report)
        self.assertIn('**2 remain unresolved**', headline)
        self.assertIn('names used by 1 of those bindings', headline)
        self.assertIn('1 potential completion blocker.', headline)
        self.assertNotIn('blockers to content acceptance', headline)

    def test_legacy_report_requires_rescan(self):
        with self.assertRaisesRegex(ValueError, 'Rescan'):
            closure.render_markdown({'schema_version': 1})

    def test_receiver_extension_preserves_existing_cases_and_tracks_parameters(self):
        receiver = dict(owner='A.cpp', script='A', exact=[3], param_exact=[9], range=None)
        old = closure.event_surface([receiver])
        new = closure.event_surface([dict(receiver, exact=[3, 4], param_exact=[9, 10])])
        self.assertFalse(old - new)
        self.assertEqual(new - old, {('A.cpp', 'A', 'exact', 4), ('A.cpp', 'A', 'param_exact', 10)})
        self.assertEqual(old - closure.event_surface([dict(receiver, param_exact=[])]),
                         {('A.cpp', 'A', 'param_exact', 9)})

    def test_receiver_admission_guards_preserve_only_the_accepted_events(self):
        constants = {'ARRIVED': '8033', 'STATUS': '8037'}

        def exact(body):
            return closure.receiver_values('{' + body + '}', constants, 'type')['exact']
        self.assertEqual(exact('if (type != STATUS) return; Follow();'), [8037])
        self.assertEqual(exact('if (type != ARRIVED && type != 123 &&\n'
                               '    type != STATUS) { return; } Drop();'), [123, 8033, 8037])
        for condition in ('type != STATUS || type != ARRIVED', 'type != STATUS && enabled',
                          'param != STATUS', 'other_type != STATUS', 'type != STATUS && param != 0'):
            with self.subTest(condition=condition):
                self.assertEqual(exact('if (' + condition + ') return; Drop();'), [])
        for body in ('if (type != STATUS) Drop();', 'if (type != STATUS) return;',
                     '/* if (type != STATUS) return; */ Drop();',
                     'if (type != STATUS) { Drop(); return; } Next();'):
            self.assertEqual(exact(body), [])

    def test_receiver_only_in_unselected_unit_blocks(self):
        senders = [{'owner': 'A.cpp', 'script': 'S', 'expression': '5', 'value': 5}]
        receivers = [{'owner': 'B.cpp', 'script': 'R', 'exact': [5], 'range': None, 'computed': []}]
        found, _ = closure.event_findings(senders, receivers, {}, {'A.cpp'}, set())
        self.assertEqual([(f['kind'], f['severity']) for f in found],
                         [('receiver_only_in_uncompiled_unit', 'blocks completion')])

    def test_named_parameter_event_identity_pairs_type_zero_senders(self):
        # Mission01-style: Send_Custom_Event(obj, to, 0, NAMED_CONSTANT, 0) and receivers testing `param`.
        (self.dir / 'Mission01.cpp').write_text('''
#define M01_GO 77
DECLARE_SCRIPT(Sender_S, "")
{ void Created(GameObject *o) { Commands->Send_Custom_Event(o, o, 0, M01_GO, 0); } };
DECLARE_SCRIPT(Receiver_S, "")
{ void Custom(GameObject *o, int type, int param, GameObject *s) { if (param == M01_GO) { } } };
''')
        rows = closure.scan_registrations(self.dir, {'Mission01.cpp'})
        senders, receivers, names, _ = closure.scan_events(self.dir, rows)
        self.assertEqual((senders[0]['value'], senders[0]['param_value']), (0, 77))
        self.assertEqual(receivers[-1]['param_exact'], [77])
        found, summary = closure.event_findings(senders, receivers, names, {'Mission01.cpp'}, set())
        self.assertEqual(found, [])
        self.assertEqual(summary['per_unit']['Mission01.cpp']['receiver_values_without_literal_sender'], 0)

    def test_cinematic_attachment_parser_uses_original_loader_rules(self):
        records, _ = closure.parse_payload(b'1.0 Attach_Script, 3, Alpha_Script, "1,2"\n2.0 Destroy_Object 3\n'
                                           b'3.0 Send_Custom, 1, 40, 0\n')
        sends = set()
        rows = closure.cinematic_attachments('x.txt', records, 'M01.mix', sends)
        self.assertEqual([(r['name'], r['location']) for r in rows], [('Alpha_Script', 'M01.mix:x.txt:1')])
        self.assertEqual(sends, {40})

    def test_shared_control_precedence_and_fallback(self):
        class Archive:
            def __init__(self, path):
                self.updated = path.name == 'Always2.dat'
                self.entries = ['Drop.txt'] if self.updated else ['drop.txt', 'other.txt']

            def read_binary(self, member):
                if member == 'other.txt':
                    return b'1 Attach_Script, 1, Other\n'
                if self.updated:
                    return b'1 Attach_Script, 3, Sniper\n2 Send_Custom, 1, 40, 0\n'
                return b'1 Attach_Script, 3, Old\n2 Send_Custom, 1, 41, 0\n'

        (self.dir / 'always.dat').touch()
        with patch.object(closure, 'MixArchive', Archive):
            sends = set()
            rows, hidden = closure.shared_cinematics(self.dir, sends)
            self.assertEqual(([r['name'] for r in rows], hidden, sends), (['Old', 'Other'], [], {41}))
            (self.dir / 'Always2.dat').touch()
            sends = set()
            rows, hidden = closure.shared_cinematics(self.dir, sends)
            self.assertEqual(([r['name'] for r in rows], sends), (['Sniper', 'Other'], {40}))
            self.assertEqual(hidden[0]['attachments'][0]['name'], 'Old')
            self.assertEqual(hidden[0]['send_types'], [41])

    def test_dll_membership_requires_a_supplied_dll(self):
        self.assertIsNone(closure.dll_script_names([]))
        path = self.dir / 'x.dll'
        path.write_bytes(b'\0\0Some_Script_Name\0junk\0ab\0')
        self.assertIn('some_script_name', closure.dll_script_names([path]))


if __name__ == '__main__':
    unittest.main()
