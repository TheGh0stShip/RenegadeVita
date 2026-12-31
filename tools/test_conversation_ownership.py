"""Exercise the selected dialogue engine through overlapping and reentrant events."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
COMBAT = ROOT / "staging/combat"


def method(source, name):
    pos = source.index("\n" + name + " (")
    start = source.rindex("\n", 0, pos) + 1
    return source[start:source.index("\n}", pos) + 2]


class ConversationOwnership(unittest.TestCase):
    def test_category_patch_replays(self):
        from tools.original_owner_source_replay import replay_to_patch

        with tempfile.TemporaryDirectory(prefix="dialogue-lookup-") as folder:
            name = "conversationmgr.cpp"
            replay_to_patch(folder, "combat", [name], "combat-conversation-category-ownership.patch")
            self.assertEqual((Path(folder) / name).read_bytes(), (COMBAT / name).read_bytes())

    def test_speakers_and_priority(self):
        header = (COMBAT / "physicalgameobj.h").read_text()
        active = (COMBAT / "activeconversation.cpp").read_text()
        manager = (COMBAT / "conversationmgr.cpp").read_text()
        commands = (COMBAT / "scriptcommands.cpp").read_text()
        signature = (COMBAT / "activeconversation.h").read_text()
        self.assertIn("ActionCompleteReason reason = ACTION_COMPLETE_CONVERSATION_ENDED", signature)
        owner = next(line for line in header.splitlines() if "Owns_Conversation(" in line)
        owner += "\n" + next(line for line in header.splitlines() if "Is_In_Conversation(" in line)
        methods = [method(active, "ActiveConversationClass::" + name) for name in
                   ("Add_Orator", "Start_Conversation", "Free_Orator_List",
                    "Stop_Conversation", "Say_Next_Remark", "Think")]
        methods.extend(method(manager, "ConversationMgrClass::" + name)
                       for name in ("Is_Key_Conversation_Playing", "Think", "Find_Active_Conversation"))
        # Both overloads return an owned definition, including when the same
        # name or ID occurs in both the global catalog and the current level.
        for arg in ("const char *conversation_name", "int conversation_id"):
            begin = manager.index("ConversationClass *\nConversationMgrClass::Find_Conversation (" + arg + ")")
            methods.append(manager[begin:manager.index("\n}", begin) + 2])
        start = commands.index("void\tStop_Conversation( int active_conversation_id )")
        methods.append(commands[start:commands.index("\n}", start) + 2])
        with tempfile.TemporaryDirectory(prefix="dialogue-owner-") as folder:
            work = Path(folder)
            (work / "conversation_owner.inc").write_text(owner + "\n")
            (work / "conversation_methods.inc").write_text("\n".join(methods))
            exe = work / "owners"
            subprocess.run([
                "g++", "-std=c++17", "-O1", "-g", "-DRENEGADE_VITA_PORT=1",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie",
                "-I", folder, str(ROOT / "tools/host_conversation_ownership_test.cpp"),
                "-o", str(exe),
            ], check=True, timeout=90)
            subprocess.run([str(exe)], check=True, timeout=10)


if __name__ == "__main__":
    unittest.main()
