#!/usr/bin/env python3
"""Validate public documentation links and evidence-status guardrails."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

DOCUMENTS = (
    "README.md",
    "CHANGELOG.md",
    "LICENSE-NOTICE.md",
    "CONTRIBUTING.md",
    "VERSIONING.md",
    "SECURITY.md",
    "CODE_OF_CONDUCT.md",
    "docs/ARCHITECTURE.md",
    "docs/BUILDING.md",
    "docs/BRANDING.md",
    "docs/CONTROLS.md",
    "docs/CURRENT_STATUS.md",
    "docs/DEMO_CAPTURE.md",
    "docs/DEVELOPMENT.md",
    "docs/EVIDENCE.md",
    "docs/HISTORICAL_SCREENSHOT_TIMELINE.md",
    "docs/HISTORICAL_CAPTURE_CAMPAIGN.md",
    "docs/INSTALLING.md",
    "docs/MULTIPLAYER.md",
    "docs/QUICKSTART.md",
    "docs/SHADERS.md",
    "docs/TROUBLESHOOTING.md",
    "docs/releases/A3.5-dev202.md",
    "docs/releases/A3.5-dev203.md",
    "docs/releases/A3.5-dev204.md",
    "docs/releases/A3.5-dev205.md",
    "docs/releases/A3.5-dev206.md",
    "docs/releases/A3.5-dev207.md",
    "docs/releases/A3.5-dev265.md",
    "docs/releases/A3.5-dev287.md",
    "docs/releases/A3.5-dev433.md",
    "docs/releases/A3.5-dev419.md",
    "docs/releases/A3.5-dev541.md",
)

LICENSE_FILES = {
    "LICENSE": "3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986",
    "EA-SOURCE-LICENSE.md": "c13278f0aa0fc48b06dc6e623ef7349788b9d79eff74fd50fefebd5315846005",
}

CURRENT_CANDIDATE_DOCUMENTS = (
    "README.md",
    "CHANGELOG.md",
    "docs/BUILDING.md",
    "docs/CURRENT_STATUS.md",
    "docs/INSTALLING.md",
    "docs/MULTIPLAYER.md",
    "docs/QUICKSTART.md",
)

REQUIRED_TEXT = {
    "README.md": ("A3.1.4", "not a finished game release", "physical Vita"),
    "LICENSE-NOTICE.md": ("GNU GPL version 3", "EA additional terms"),
    "docs/CURRENT_STATUS.md": ("A3.1.4", "Physical Vita", "Campaign status"),
    "docs/MULTIPLAYER.md": ("TLS certificate and hostname verification", "Current Limits"),
    "docs/EVIDENCE.md": ("capture.screen.v1", "physical Vita"),
    "docs/HISTORICAL_SCREENSHOT_TIMELINE.md": ("Dev87", "not a controlled same-camera comparison"),
    "docs/HISTORICAL_CAPTURE_CAMPAIGN.md": ("dev1 through dev93", "post-render M00 PNG", "READY"),
}

LINK = re.compile(r"!?(?:\[[^\]]*\])\(([^)\s]+)(?:\s+[^)]*)?\)")


def is_external(target: str) -> bool:
    return target.startswith(("#", "/", "http://", "https://", "mailto:", "tel:"))


def check_prerelease(root: Path, entry: dict, primary: str) -> list[str]:
    label = entry["label"]
    if not isinstance(label, str) or not re.fullmatch(r"A\d+\.\d+-dev\d+", label) or label == primary:
        raise ValueError("invalid or duplicate prerelease label")
    notes = f"docs/releases/{label}.md"
    if entry["report"] != notes or notes not in DOCUMENTS:
        raise ValueError("unregistered prerelease notes")
    failures = []
    for relative in ("README.md", "docs/INSTALLING.md", "docs/CURRENT_STATUS.md"):
        document = root / relative
        links = LINK.findall(document.read_text(encoding="utf-8"))
        if (root / notes).relative_to(document.parent).as_posix() not in links:
            failures.append(f"{relative}: missing prerelease notes for {label}")
    text = (root / notes).read_text(encoding="utf-8")
    package = f"RenegadeVita-{label}.vpk"
    url = f"https://github.com/TheGh0stShip/RenegadeVita/releases/download/{label}/{package}"
    for target in (url, url + ".sha256"):
        if target not in LINK.findall(text):
            failures.append(f"{notes}: missing prerelease link {target}")
    for key, title in (("vpk", package), ("eboot.bin", "eboot.bin inside the VPK")):
        digest = entry["sha256"][key]
        if not re.fullmatch("[0-9a-f]{64}", digest) or f"| {title} | `{digest}` |" not in text.splitlines():
            failures.append(f"{notes}: incorrect prerelease digest for {key}")
    return failures


def validate(root: Path) -> list[str]:
    root = root.resolve()
    failures: list[str] = []
    for relative, expected_hash in LICENSE_FILES.items():
        path = root / relative
        if not path.is_file():
            failures.append(f"missing complete license file: {relative}")
        elif hashlib.sha256(path.read_bytes()).hexdigest() != expected_hash:
            failures.append(f"{relative}: license text differs from reviewed source")
    try:
        state = json.loads((root / "reports/BUILD_STATE.json").read_text(encoding="utf-8"))
        candidate = state["public_candidate"]
        label = candidate["label"]
        if not isinstance(label, str) or not re.fullmatch(r"A\d+\.\d+-dev\d+", label):
            raise ValueError("invalid public candidate label")
        if "public_prerelease" in state:
            failures.extend(check_prerelease(root, state["public_prerelease"], label))
        report = (root / candidate["report"]).resolve()
        if not report.is_relative_to(root) or not report.is_file():
            raise ValueError("public candidate report is missing or outside the repository")
        if candidate.get("release_tag"):
            if candidate["release_tag"] != label:
                raise ValueError("public release tag differs from candidate label")
            notes = f"docs/releases/{label}.md"
            if notes not in DOCUMENTS:
                failures.append(f"{notes}: add the release notes to DOCUMENTS")
            package = f"RenegadeVita-{label}.vpk"
            download = f"https://github.com/TheGh0stShip/RenegadeVita/releases/download/{label}/{package}"
            digests = candidate["sha256"]
            for relative in ("README.md", "docs/INSTALLING.md", notes):
                path = root / relative
                if not path.is_file():
                    continue
                text = path.read_text(encoding="utf-8")
                links = LINK.findall(text)
                if download not in links:
                    failures.append(f"{relative}: missing direct download for {label}")
                if download + ".sha256" not in links:
                    failures.append(f"{relative}: missing checksum link for {label}")
                if relative != "README.md":
                    for key, title in (("vpk", package), ("eboot.bin", "eboot.bin inside the VPK")):
                        digest = digests[key]
                        if (not isinstance(digest, str) or not re.fullmatch("[0-9a-f]{64}", digest)
                                or f"| {title} | `{digest}` |" not in text.splitlines()):
                            failures.append(f"{relative}: incorrect release digest for {key}")
        for relative in CURRENT_CANDIDATE_DOCUMENTS:
            document = root / relative
            if document.is_file() and label not in document.read_text(encoding="utf-8"):
                failures.append(f"{relative}: missing current candidate {label}")
        for relative in ("README.md", "docs/BUILDING.md", "docs/QUICKSTART.md"):
            document = root / relative
            if document.is_file() and re.search(
                    r"RENEGADE_CANDIDATE_LABEL=A\d+\.\d+-dev\d+\b",
                    document.read_text(encoding="utf-8")):
                failures.append(f"{relative}: build example reuses a published candidate label")
    except (OSError, ValueError, KeyError, TypeError) as error:
        failures.append(f"invalid public candidate metadata: {error}")

    for relative in DOCUMENTS:
        document = root / relative
        if not document.is_file():
            failures.append(f"missing required public document: {relative}")
            continue
        text = document.read_text(encoding="utf-8")
        for required in REQUIRED_TEXT.get(relative, ()):
            if required not in text:
                failures.append(f"{relative}: missing required status text {required!r}")
        for raw_target in LINK.findall(text):
            target = raw_target.strip("<>").split("#", 1)[0]
            if not target or is_external(target):
                continue
            resolved = (document.parent / target).resolve()
            try:
                resolved.relative_to(root)
            except ValueError:
                failures.append(f"{relative}: link escapes repository: {raw_target}")
                continue
            if not resolved.exists():
                failures.append(f"{relative}: missing linked path: {raw_target}")

    return failures


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path("."))
    args = parser.parse_args()
    failures = validate(args.root)
    if failures:
        print("\n".join(f"FAIL: {failure}" for failure in failures), file=sys.stderr)
        return 1
    print(f"PASS: validated {len(DOCUMENTS)} public documents")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
