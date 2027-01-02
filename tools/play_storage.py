"""Read the original MIX member names behind the host game thread's storage trace."""
from pathlib import Path
import re

from tools.merge_play_loads import Archives

# Models, animations and effects are all .w3d files. Not watched here:
#  - pictures (.dds, .tga): the host engine does not open them, but it reports
#    those it first draws in play (pictures_in_play);
#  - sounds and music: they have their own read-ahead and tests.
WATCHED = (".w3d", ".txt", ".tbl")
# Name -> why play may still read it. Keep this short: a model that many
# missions meet belongs to RenegadeAssetStore, one that a mission's scripts
# create to list_script_presets.py, any other to recorded_first_use.txt.
ALLOWED = {}


class Names:
    """Position in an archive -> member name."""
    def __init__(self, folder):
        self.archives, self.folder, self.tables = Archives(folder), Path(folder), {}
        self.files = {path.name.lower(): path.name for path in self.folder.iterdir()}

    def find(self, archive, start, length):
        leaf = re.split(r"[\\/]", archive)[-1].lower()
        if leaf not in self.files:
            return f"{leaf}@{start}+{length}"
        if leaf not in self.tables:
            self.tables[leaf] = {(offset, size): name for name, (_, offset, size)
                                 in self.archives.index(self.files[leaf]).items()}
        return self.tables[leaf].get((start, length), f"{leaf}@{start}+{length}")


def reads_in_play(text, names):
    """[(frame, archive, name)] of everything the game thread opened on storage."""
    return [(int(frame), archive, names.find(archive, int(start), int(length))) for frame, archive, start, length in
            re.findall(r"^a31\.play_storage frame=(\d+) archive=(.+?) start=(\d+) length=(\d+)$", text, re.M)]


def offences(reads):
    """What breaks the rule; an unknown position counts, it may be anything."""
    return [(frame, name) for frame, archive, name in reads
            if (name.endswith(WATCHED) or "@" in name) and name not in ALLOWED]


def pictures_in_play(text):
    """[(frame, name)] of the pictures that the loading picture left to play."""
    return [(int(frame), name) for frame, name in re.findall(r"^a31\.play_picture frame=(\d+) name=(\S+)$", text, re.M)]
