"""Every console source that asks for the development checkpoint define gets it.

CMakeLists.txt gives RENEGADE_VITA_DEVELOPMENT_CHECKPOINT to listed files only,
so that switching it does not rebuild the engine. In a file that is not listed
the define is missing, `#if` reads it as 0, and the code inside is in no build.
Nothing else reports that.
"""
from collections import defaultdict
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
DEFINE = 'RENEGADE_VITA_DEVELOPMENT_CHECKPOINT'
SOURCES = ('.cpp', '.c')
HEADERS = ('.h', '.hpp', '.inc', '.inl')
# Path: why the file is right without the define.
EXCEPTIONS = {
    'staging/combat/scriptzone.cpp': 'The pilot include and observer are exclusive to the interactive host.',
}


def listed_files(cmake):
    """The SOURCE lists of all set_property calls that pass the define."""
    files = set()
    for names, body in re.findall(r'set_property\(SOURCE\s([^()]*?)\sAPPEND\s+PROPERTY\s+'
                                  r'COMPILE_DEFINITIONS\s([^()]*)', cmake):
        if DEFINE + '=' in body:
            files.update(names.split())
    return files


def without_comments(text):
    return re.sub(r'/\*.*?\*/', ' ', re.sub(r'//[^\n]*', '', text), flags=re.S)


def users(texts):
    """Sources whose code depends on the define, each with the file that asks.

    A header counts for every source that includes it, directly or through
    other headers. Headers are matched by file name, so a shared name can only
    name one source too many.
    """
    includers = defaultdict(set)
    asking = []
    for path, text in texts.items():
        text = without_comments(text)
        if re.search(r'^[ \t]*#[ \t]*(?:el)?if[^\n]*\b' + DEFINE + r'\b', text, re.M):
            asking.append(path)
        for name in re.findall(r'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', text, re.M):
            includers[name.replace('\\', '/').rsplit('/', 1)[-1].lower()].add(path)
    found = {}
    for origin in asking:
        pending, seen = [origin], {origin}
        while pending:
            path = pending.pop()
            if path.endswith(SOURCES):
                found.setdefault(path, set()).add(origin)
            for includer in includers[path.rsplit('/', 1)[-1].lower()] - seen:
                seen.add(includer)
                pending.append(includer)
    return found


def read_tree(root):
    return {path.relative_to(root).as_posix(): path.read_text(errors='replace')
            for folder in ('port', 'staging') for path in (root / folder).rglob('*')
            if path.suffix.lower() in SOURCES + HEADERS and path.is_file()}


class DevelopmentCheckpointDefineTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.listed = listed_files((ROOT / 'CMakeLists.txt').read_text())
        cls.users = users(read_tree(ROOT))

    def test_every_user_is_listed_or_explained(self):
        missing = {path: sorted(origins) for path, origins in self.users.items()
                   if path not in self.listed and path not in EXCEPTIONS}
        self.assertEqual(missing, {}, 'add these to set_property in CMakeLists.txt; '
                                      'the define is asked for in the files on the right')

    def test_lists_hold_nothing_stale(self):
        for path in sorted(self.listed):
            self.assertTrue((ROOT / path).is_file() or path.startswith('staging/'), path)
        self.assertEqual(sorted(self.listed - set(self.users)), [], 'no longer asks for the define')
        self.assertEqual(sorted(set(EXCEPTIONS) - set(self.users)), [])
        self.assertEqual(sorted(set(EXCEPTIONS) & self.listed), [])

    def test_zone_observer_is_exclusive_to_the_interactive_host(self):
        source = (ROOT / 'staging/combat/scriptzone.cpp').read_text()
        guard = 'RENEGADE_HOST_PILOT_ZONES'
        self.assertNotIn(guard, (ROOT / 'CMakeLists.txt').read_text())
        self.assertEqual(self.users['staging/combat/scriptzone.cpp'], {'port/developer/campaign_pilot.h'})
        blocks = re.findall(r'^#if defined\(' + guard + r'\)\n(.*?)^#endif', source, re.M | re.S)
        self.assertEqual(len(blocks), 2)
        self.assertEqual(blocks[0].strip(), '#include "campaign_pilot.h"')
        self.assertNotIn('#', blocks[1])
        self.assertIn('Campaign_Pilot_Zone_Entered(', blocks[1])
        self.assertEqual(source.count('campaign_pilot.h'), 1)
        self.assertEqual(source.count('Campaign_Pilot_'), 1)
        self.assertNotIn(DEFINE, source)

    def test_the_search_finds_each_kind_of_gap(self):
        texts = {
            'port/a.cpp': '#if defined(__vita__) && ' + DEFINE + '\n#endif\n',
            'port/b.cpp': '#include "mid.h"\n',
            'port/mid.h': '#  include <sub/Deep.h>\n',
            'port/sub/deep.h': '#ifdef X\n#elif ' + DEFINE + '\n#endif\n',
            'port/c.cpp': '// #if ' + DEFINE + '\n/*\n#if ' + DEFINE + '\n*/\n#include "other.h"\n',
        }
        self.assertEqual(users(texts), {'port/a.cpp': {'port/a.cpp'},
                                        'port/b.cpp': {'port/sub/deep.h'}})
        self.assertEqual(listed_files('set_property(SOURCE x.cpp\n  y.cpp APPEND PROPERTY\n'
                                      '  COMPILE_DEFINITIONS\n  ' + DEFINE + '=$<BOOL:1>)\n'
                                      'set_property(SOURCE z.cpp APPEND PROPERTY\n'
                                      '  COMPILE_DEFINITIONS\n  OTHER=1)\n'), {'x.cpp', 'y.cpp'})


if __name__ == '__main__':
    unittest.main()
