import hashlib
import pathlib
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from tools.audit_tt_reference import audit_reference, audit_supplemental


ROOT = pathlib.Path(__file__).resolve().parents[1]


class ScriptProviderComparisonTests(unittest.TestCase):
    @staticmethod
    def registry(rows):
        return "".join(f"a31.script_factory {i} {name.encode().hex()} {params.encode().hex()}\n"
                       for i, (name, params) in enumerate(rows)) + f"a31.script_factories={len(rows)}\n"

    def test_missing_duplicate_and_out_of_order_provider_rows_are_errors(self):
        from tools.audit_tt_script_registry import linked_provider
        text = self.registry([("Map_Event", ""), ("Entry", "x=0:int")])
        self.assertEqual(linked_provider(text), {"map_event": "", "entry": "x=0:int"})
        for invalid in ("", text.splitlines()[0], text.replace("factory 1", "factory 0"),
                        text.replace("factories=2", "factories=3"), text + text,
                        self.registry([("Once", ""), ("ONCE", "x:int")])):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                linked_provider(invalid)

    def test_source_scan_ignores_comments_literals_and_macro_definition(self):
        from tools.audit_tt_script_registry import script_declarations
        source = ('// REGISTER_SCRIPT(hidden, "")\n'
                  '/* ScriptRegistrant<A> fake("A",""); */\n'
                  'const char *x = "REGISTER_SCRIPT(Quoted, 0)";\n'
                  '#define REGISTER_SCRIPT(n,p) ScriptRegistrant<n> n##R(#n, p)\n'
                  'REGISTER_SCRIPT(Point, "Team=0:int," \n "Hint=x//y:string");\n'
                  'ScriptRegistrant < Old > R( "Alias", "");\n'
                  'ScriptRegistrant<Other> Z("Indirect", DEFAULTS);')
        self.assertEqual(list(script_declarations(source, "mock.cpp")), [
            ("Point", "Team=0:int,Hint=x//y:string", 5), ("Alias", "", 7), ("Indirect", None, 8)])
        with self.assertRaisesRegex(ValueError, "Unknown registrar"):
            list(script_declarations("ScriptRegistrant<A> item(ALIAS, VALUE);", "mock.cpp"))

    def test_compare_release_active_duplicates_header_and_optional(self):
        from tools.audit_tt_script_registry import inventory
        with tempfile.TemporaryDirectory() as temporary:
            path = pathlib.Path(temporary)
            archive = path / "source.zip"
            live = path / "live.txt"
            live.write_text(self.registry([("Alias", ""), ("Order", "a, b"), ("Third", "new")]))
            with zipfile.ZipFile(archive, "w") as z:
                z.writestr("source/scripts/scripts.vcxproj",
                           '<Project xmlns="msbuild"><ClCompile Include="a.cpp"/>'
                           '<ClCompile Include="off.cpp"><ExcludedFromBuild '
                           'Condition="&apos;cfg&apos;==&apos;Release|Win32&apos;">true</ExcludedFromBuild>'
                           '</ClCompile></Project>')
                z.writestr("source/scripts/A.cpp", 'REGISTER_SCRIPT(One, "");REGISTER_SCRIPT(ONE, "");\n'
                           'ScriptRegistrant<Legacy> f("alias", "");\nREGISTER_SCRIPT(Order, "a,b");\n'
                           'REGISTER_SCRIPT(Third, "old");')
                z.writestr("source/scripts/off.cpp", 'REGISTER_SCRIPT(Off, "");')
                z.writestr("source/scripts/example.h", 'REGISTER_SCRIPT(Header, "");')
                z.writestr("source/Optional/game.cpp", 'REGISTER_SCRIPT(Addon, "");')
            with self.assertRaisesRegex(ValueError, "digest mismatch"):
                inventory(archive, live)
            sha = hashlib.sha256(archive.read_bytes()).hexdigest()
            with patch("tools.audit_tt_script_registry.TT_ARCHIVE_SHA256", sha):
                result = inventory(archive, live)
            self.assertFalse(result["behavior_verified"])
            groups = result["project_groups"]
            self.assertEqual(groups["core"]["names"], 4)
            self.assertEqual(groups["core"]["unique_names_absent"], 1)
            self.assertEqual(groups["core"]["duplicates"], {"one": 2})
            self.assertEqual(groups["core"]["lookup_counts"], {
                "absent": 2, "same parameters": 1, "separator whitespace": 1, "different parameters": 1})
            for group in ("header", "optional", "inactive"):
                self.assertEqual(groups[group]["names"], 1)
            self.assertEqual(len(list(path.iterdir())), 2)


class TiberianTechnologiesReferenceAuditTests(unittest.TestCase):
    def test_supplemental_archive_is_pinned_and_not_extracted(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = pathlib.Path(temporary) / "tools.zip"
            with zipfile.ZipFile(path, "w") as archive:
                archive.writestr("tool.exe", b"MZ-not-executable-test-fixture")
                archive.writestr("perfdocs.rtf", "performance notes")
            with self.assertRaisesRegex(ValueError, "digest mismatch"):
                audit_supplemental(path, "tools")
            data = path.read_bytes()
            pins = (hashlib.md5(data).hexdigest(), hashlib.sha256(data).hexdigest())
            with patch.dict("tools.audit_tt_reference.TT_SUPPLEMENTAL", {"tools": pins}):
                result = audit_supplemental(path, "tools")
            self.assertEqual(result["source_members"], [])
            self.assertEqual(result["member_count"], 2)
            self.assertTrue(result["performance_notes_present"])
            self.assertFalse(result["extracted_or_executed"])
            self.assertEqual(list(path.parent.iterdir()), [path])

    def test_pinned_official_reference_audit_is_read_only_and_semantic(self):
        with tempfile.TemporaryDirectory() as temporary:
            temp = pathlib.Path(temporary)
            local = temp / "local"
            (local / "staging/wwlib").mkdir(parents=True)
            (local / "staging/wwaudio").mkdir(parents=True)
            (local / "upstream/CnC_Renegade/Code/WWMath").mkdir(parents=True)
            (local / "upstream/CnC_Renegade/Code/wwlib").mkdir(parents=True)
            (local / "staging/wwlib/chunkio.cpp").write_text(
                "File->Seek(csize - pos,SEEK_CUR);\n"
                "PositionStack[StackIndex-1] += csize - pos;\n"
            )
            (local / "upstream/CnC_Renegade/Code/WWMath/lineseg.cpp").write_text(
                "Transform_Vector(tm,that.P0,&P0);\n"
                "Rotate_Vector(tm,that.Dir,&Dir);\n"
                "Length = that.Length;\n"
            )
            (local / "upstream/CnC_Renegade/Code/wwlib/systimer.h").write_text(
                "return time - StartTime; return time + WrapAdd;\n"
            )
            (local / "staging/wwaudio/AudioEvents.h").write_text(
                "this->Add ( AUDIO_CALLBACK_STRUCT<T> (pointer, user_data));\n"
                "return this->Vector[index].callback_ptr;\n"
                "this->Delete (index);\n"
            )
            (local / "staging/wwaudio/AudibleSound.cpp").write_text(
                "CHUNKID_VARIABLES = 0x00000100,\n"
                "CHUNKID_BASE_CLASS = 0x00000200,\n"
                "VARID_UNUSED1 = 0x01, VARID_UNUSED2, VARID_PRIORITY,\n"
                "WRITE_MICRO_CHUNK (csave, VARID_PRIORITY, m_Priority)\n"
                "READ_MICRO_CHUNK (cload, VARID_VIRTUAL_CHANNEL, m_VirtualChannel)\n"
            )

            archive_path = temp / "source.zip"
            with zipfile.ZipFile(archive_path, "w") as archive:
                archive.writestr(
                    "source/scripts/AudioCallbackListClass.h",
                    "Add(callbackStruct); return (*this)[index].callback; Remove(index);\n",
                )
                archive.writestr(
                    "source/scripts/AudibleSoundDefinitionClass.cpp",
                    "csave.Begin_Chunk(0x100); csave.Begin_Chunk(0x200);\n"
                    "WRITE_MICRO_CHUNK(csave,3,m_Priority);\n"
                    "READ_MICRO_CHUNK(cload,22,m_VirtualChannel);\n",
                )
                archive.writestr(
                    "source/scripts/COPYING",
                    "GNU GENERAL PUBLIC LICENSE\nVersion 2, June 1991\n",
                )
                archive.writestr(
                    "source/scripts/ChunkClasses.cpp",
                    "either version 2, or (at your option) any later\n"
                    "MCHeader.ChunkSize - MicroChunkPosition;\n"
                    "PositionStack[StackIndex-1] += value;\n",
                )
                archive.writestr(
                    "source/scripts/LineSegClass.cpp",
                    "Transform_Vector(transform, object.P0, &P0);\n"
                    "Rotate_Vector(transform, object.Dir, &Dir);\n"
                    "Length = object.Length;\n",
                )
                archive.writestr(
                    "source/scripts/SysTimeClass.cpp", "return uTimeInitNeg + u;\n"
                )
                archive.writestr(
                    "source/scripts/WWAudioClass.h",
                    "Get_Active_Sound_Page(void) { m_CurrPage; }\n",
                )
            diff_path = temp / "source.diff"
            diff_path.write_text(
                "diff -urN sourceold/scripts/A.h source/scripts/A.h\n"
            )
            archive_md5 = hashlib.md5(archive_path.read_bytes()).hexdigest()
            diff_md5 = hashlib.md5(diff_path.read_bytes()).hexdigest()
            archive_sha256 = hashlib.sha256(archive_path.read_bytes()).hexdigest()
            diff_sha256 = hashlib.sha256(diff_path.read_bytes()).hexdigest()
            result = audit_reference(
                archive_path,
                diff_path,
                local,
                archive_md5,
                diff_md5,
                archive_sha256,
                diff_sha256,
            )
            self.assertEqual(result["result"], "PASSED_NO_UNJUSTIFIED_SOURCE_IMPORT")
            self.assertEqual(result["release_diff"]["changed_files"], ["scripts/A.h"])
            self.assertEqual(
                result["active_vita_blocker_inventory"]["update_diff_matches"], []
            )
            self.assertTrue(
                all(
                    item["local_semantics_present"]
                    for item in result["portable_correctness_patterns"]
                )
            )
            self.assertEqual(len(result["portable_correctness_patterns"]), 5)
            self.assertTrue(
                all(item["observed"] for item in result["known_reference_hazards"])
            )

    def test_fetch_wrapper_pins_official_release_outside_the_tree(self):
        wrapper = (ROOT / "tools/fetch_tt_484_reference.sh").read_text()
        self.assertIn("/tmp/renegade-vita-tt-reference/4.8.4-r9000", wrapper)
        self.assertIn("5bf9acce0663514ea5e84ff5e0c16fb1", wrapper)
        self.assertIn("c746d12f7bbe06b99e3a15b6856ab3f4", wrapper)
        self.assertIn("8d3c2df2af0b2a7bb49b4e1a0353947b49fc2b228f849024e1a7bf18a0fddfcd", wrapper)
        self.assertIn("6a73ca645b1591b3c0456bb34c859d8b4644a64401503ae0f30a8ee68d1e314b", wrapper)
        self.assertNotIn("port/patches", wrapper)


if __name__ == "__main__":
    unittest.main()
