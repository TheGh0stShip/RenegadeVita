import json
from pathlib import Path
import struct
import unittest

from tools import retail_script_registry as registry
from tools.audit_campaign_script_closure import PORT_SCRIPTS, retail_names, scan_registrations
from tools.check_m13_script_coverage import selected_owners

ROOT = Path(__file__).resolve().parents[1]
BASE, TEXT, DATA = 0x10000000, 0x1000, 0x2000


def image(scripts, stray=False):
    """Minimal PE32 with one registrant initializer per script."""
    data, code, at = b'', b'\xC3' + b'\x90' * 15, {}
    for text in [value for row in scripts for value in row]:
        at.setdefault(text, BASE + DATA + len(data))
        if at[text] == BASE + DATA + len(data):
            data += text.encode() + b'\0'
    for name, descriptor in scripts:
        code += b'\x68' + struct.pack('<I', at[descriptor]) + b'\x68' + struct.pack('<I', at[name])
        code += b'\xB9' + struct.pack('<I', BASE + 0x3000)
        code += b'\xE8' + struct.pack('<i', -(len(code) + 5))
    if stray:  # the same constructor reached without a decodable name
        code += b'\xE8' + struct.pack('<i', -(len(code) + 5))
    code, data = code.ljust(0x400, b'\x90'), data.ljust(0x400, b'\0')
    head = bytearray(0x400)
    head[:2] = b'MZ'
    struct.pack_into('<I', head, 60, 64)
    struct.pack_into('<4sHHI', head, 64, b'PE\0\0', 0x14C, 2, 0)
    struct.pack_into('<H', head, 64 + 20, 224)
    struct.pack_into('<HB', head, 64 + 24, 0x10B, 6)
    struct.pack_into('<I', head, 64 + 52, BASE)
    for index, (name, address, offset) in enumerate(((b'.text', TEXT, 0x400), (b'.data', DATA, 0x800))):
        struct.pack_into('<8sIIII', head, 64 + 24 + 224 + 40 * index, name, 0x400, address, 0x400, offset)
    return bytes(head) + code + data


class RetailScriptRegistryTests(unittest.TestCase):
    def test_reads_every_registration(self):
        scripts = [('M01_Alpha', 'Zone:int'), ('M01_Beta', '')]
        self.assertEqual(registry.registrations(image(scripts))[0], dict(scripts))

    def test_refuses_an_incomplete_table(self):
        with self.assertRaisesRegex(ValueError, 'not decoded'):
            registry.registrations(image([('M01_Alpha', ''), ('M01_Beta', '')], stray=True))
        with self.assertRaisesRegex(ValueError, 'twice'):
            registry.registrations(image([('M01_Alpha', ''), ('M01_Alpha', '')]))

    def test_compiled_registry_equals_retail(self):
        scripts = ROOT / 'staging/scripts'
        if not scripts.is_dir():
            self.skipTest('sources are not staged')
        rows = scan_registrations(scripts, selected_owners(ROOT)['vita'])
        receipt = json.loads(registry.RECEIPT.read_text())
        names = retail_names(rows, receipt)
        self.assertIsNotNone(names, 'the port no longer registers the scripts and parameters of the retail DLL')
        self.assertEqual(len(names), receipt['dlls'][0]['registrations'])
        self.assertFalse(names & {name.lower() for name in PORT_SCRIPTS})

    def names(self, compiled, port={'Port_Hints': ''}, retail={'M01_Alpha': 'Zone:int', 'M01_Beta': ''}):
        rows = [dict(name=name, descriptor=descriptor, compiled=True) for name, descriptor in compiled.items()]
        receipt = {'dlls': [{'registrations': len(retail), 'registry_sha256': registry.digest(retail)}]}
        return retail_names(rows, receipt, port)

    def test_only_the_listed_port_script_may_be_added(self):
        good = {'M01_Alpha': 'Zone:int', 'M01_Beta': '', 'Port_Hints': ''}
        self.assertEqual(self.names(good), {'m01_alpha', 'm01_beta'})

    def test_a_listed_port_script_has_to_be_there_as_listed(self):
        self.assertIsNone(self.names({'M01_Alpha': 'Zone:int', 'M01_Beta': ''}))
        self.assertIsNone(self.names({'M01_Alpha': 'Zone:int', 'M01_Beta': '', 'Port_Hints': 'Text:int'}))

    def test_a_script_nobody_listed_is_refused(self):
        for name in ('Port_Hints_2', 'port_hints', 'M01_Gamma'):
            self.assertIsNone(self.names({'M01_Alpha': 'Zone:int', 'M01_Beta': '', 'Port_Hints': '', name: ''}), name)

    def test_a_retail_script_that_is_missing_or_changed_is_refused(self):
        self.assertIsNone(self.names({'M01_Alpha': 'Zone:int', 'Port_Hints': ''}))
        self.assertIsNone(self.names({'M01_Alpha': 'Zone:float', 'M01_Beta': '', 'Port_Hints': ''}))

    def test_the_port_adds_one_script(self):
        self.assertEqual(PORT_SCRIPTS, {'MTU_Lesson_Hints': ''})


if __name__ == '__main__':
    unittest.main()
