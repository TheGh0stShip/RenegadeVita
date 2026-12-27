"""The copyright notice below the last line of a generated source file."""
import re

NOTICE = re.compile(r"\n// Renegade Vita, the PS Vita and PlayStation TV port\.[^\n]*\n(?://[^\n]*\n)*\Z")


def kept(path):
    """The notice at the end of the file, or nothing: written again after the generated part."""
    found = NOTICE.search(path.read_text()) if path.exists() else None
    return found.group() if found else ""
