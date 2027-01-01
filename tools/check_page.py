"""Validate handheld and PSTV players, downloads and historical media."""

import hashlib
from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import urlsplit


class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.targets = []
        self.ids = set()

    def handle_starttag(self, tag, attrs):
        for name, value in attrs:
            if name == "id":
                assert value and value not in self.ids, value
                self.ids.add(value)
            if name in ("href", "src", "poster") and value:
                self.targets.append(value)


root = Path(__file__).resolve().parents[1]
page = (root / "index.html").read_text(encoding="utf-8")
parser = Links()
parser.feed(page)
assert "Main download · A3.5-dev541 · 6.48 MiB" in page
assert 'id="download" class="button" href="https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-A3.5-dev541.vpk"' in page
assert 'id="digest" data-size="6790694" data-build="dev541">966d26372fd0f5bd2dbdc36fef52f53d85b5551743d02785f726a31a83b98a0b</code>' in page
assert "https://github.com/TheGh0stShip/RenegadeVita/releases/download/A3.5-dev541/RenegadeVita-A3.5-dev541.vpk.sha256" in page
assert "A3.5-dev541/RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip" in page
assert "dev541, dev433 or dev419" in (root / "verify.js").read_text(encoding="utf-8")
assert "Dev541 · Main download" in page and "Dev518 · Internal" in page
assert "Dev519 · Internal" in page and "DEV519_LOOK_AND_OBJECTIVES.md" in page
assert "Dev520 · Internal" in page and "DEV520_DIALOGUE_AND_VISIBILITY.md#pstv-performance" in page
assert "DEV522_RETAIL_FONTS.md#handheld-captures" in page and "All 15 text styles on Vita and PSTV" in page
assert "For dev541 and the older public builds, put both font files beside Data." in page
assert "16 matched PSTV runs" in page and "36.56 FPS" in page and "25.98 FPS" in page
assert "invert-look" in parser.ids
assert "Look/Mouse → Invert Mouse Look" in page and "Look → Invert Look" in page
look = page.split('<div id="invert-look">', 1)[1].split("</div>", 1)[0]
older, newer = look.split("<strong>Dev541 and dev433</strong>")
assert "Tap the checkbox on Vita" in older and "touchpointer.html" in older
assert "Cross" not in older and "Cross" in newer
assert "Right three times" in newer and "Up four times" in newer
assert "Down four times" in newer and "Cross twice" in newer
assert "DEV519_LOOK_AND_OBJECTIVES.md#right-stick-direction" in newer
assert "Circle" in newer and "Checked means pushing up looks down." in newer
assert "240 frames" in page and "awaits a console run" not in page
assert 'data-size="6852339" data-build="dev433"' in page
assert "22249c63e78ea58188a1defac529b649638b00deb3646d6793e91e1c1c1c0a91" in page
assert "A3.5-dev433/RenegadeVita-A3.5-dev433.vpk" in page
assert "RenegadeVita-ffp-6e7fe40-m28-w0-p1ebc26ded322.zip" in page and "docs/SHADERS.md" in page
assert "1,386 precompiled" in page and "18 starter" in page
assert "physical-test-report.yml" in page and "01-startup.yml" in page
assert {"feedback", "shaders", "digest", "digest419", "digest433", "prerelease", "release-notes"} <= parser.ids
assert "A3.5-dev419/RenegadeVita-A3.5-dev419.vpk" in page
assert "df064075743681c1718083cec72a644cd15eeabc58f06bdd6a7fa837a876a24f" in page
assert "Dev265 · Physical Vita" in page
assert "Armored Assault (M02)" in page
assert "DEV265_PHYSICAL_CAMPAIGN.md" in page
assert 'data-size="6401638" data-build="dev419"' in page
assert 'Dev285 · Physical Vita' in page and 'Dev419 · Previous VPK' in page
assert 'DEV287_STATIC_ALPHA.md' in page and 'verify.js?v=541' in page
assert "Dev207 download" not in page
assert "147 numbered builds plus A3.1" in page and "timeline" in parser.ids
assert 'href="#timeline"' in page and "Deadly Reunion on dev541" in page
assert "HISTORICAL_SCREENSHOT_TIMELINE.md#current-capture-completeness" in page
assert '<a href="dev541-m05.png"><img src="dev541-m05.png"' in page
assert "HISTORICAL_SCREENSHOT_TIMELINE.md" in page
assert "/issues/1" in page
for build in (205, 206, 207, 265, 287, 419, 433, 541):
    assert f"releases/tag/A3.5-dev{build}" in page
assert "Dev204 LiveArea in Vita3K" in page
assert "Historical Dev87" in page
assert "physical Vita acceptance remain open" in page
assert "Full Practice gameplay" in page
assert "no audio track" in page
assert 'https://hits.sh/thegh0stship.github.io/RenegadeVita.svg?label=visitors&amp;color=d4473c&amp;labelColor=38474a' in page
assert "Renegade Vita visitor count" in page
assert {"main", "install", "controls", "footage", "progress", "checker", "digest"} <= parser.ids
assert "DEV282_PHYSICAL_STARTUP.md" in page and "DEV269_PHYSICAL_CAMPAIGN.md" in page
assert "ux0:data/renegade/retail/" in page and "libshacccg.suprx" in page
for target in parser.targets:
    url = urlsplit(target)
    if target.startswith("#"):
        assert url.fragment in parser.ids, target
        continue
    if url.scheme:
        assert url.scheme == "https", target
        continue
    path = (root / url.path).resolve()
    assert path.is_relative_to(root) and path.is_file(), target
assert "pstv" in parser.ids and 'href="#pstv"' in page
player = page.split('<figure id="pstv">', 1)[1].split("</figure>", 1)[0]
assert '<video controls playsinline preload="none"' in player
assert 'poster="dev483-pstv.jpg"' in player and 'src="dev483-pstv-m02.mp4"' in player
assert 'muted' not in player and 'autoplay' not in player
assert "DEV483_PSTV_VIDEO.md" in player and "25.3 fps" in page
assert "25.0 fps" in page and "DEV485_MOVIE_PLAYBACK.md" in page
assert "DEV490_SOUND_LOADING.md" in page and "522 gameplay frames" in page
assert "25.04 fps with recording and 25.15 fps without it" in page and "15 fps" in page
assert 'src="playback.js?v=539"' in page
assert 'href="#footage"' in page and 'href="#vita-m09"' in page
assert "waypoints" in page and "59.94 frames per second" in page
assert "CONTROLS.md#how-the-game-picks-the-prompts" in page
assert "DEV540_TEXTURES_AUDIO_AND_WEATHER.md" in page and "Dev540 · Internal" in page
for clip, video_digest, poster_digest in (
    ("vita-m08-dev538", "fda7c6e009b1c2ba6fdf58238e1b8e05ba485fc608484a0dfd3ce47a37500c8b",
     "f9c534b3a1316d4a1b109b912d734704e44ed9fd7b4e7c59824f299f7542c705"),
    ("vita-m09-dev539", "f5f7536a077c5a24ac99cbe152f3b70d5ba174e4161e52dad61e78d2af5ee328",
     "2b9a90d92efd99860aab1dfccdc037d429c70b6755e598eb3850722fb506bcd3"),
    ("vita-m04-dev532", "d556f7790c3c8291f0a4f5b9536c828a28e7948fda3cfc87f4b923c9367c2383",
     "ae97abfe6d2d4ba38c1deddc0154b94190b4687d9765164c21ce94955252db63"),
):
    anchor = clip.split("-dev")[0]
    block = page.split(f'id="{anchor}">', 1)[1].split("</figure>", 1)[0]
    assert '<video controls playsinline preload="none"' in block and "autoplay" not in block
    assert f'poster="{clip}.jpg"' in block and f'src="{clip}.mp4" type="video/mp4"' in block
    assert f'href="{clip}.mp4" download' in block and "aria-label=" in block
    assert hashlib.sha256((root / f"{clip}.mp4").read_bytes()).hexdigest() == video_digest
    assert hashlib.sha256((root / f"{clip}.jpg").read_bytes()).hexdigest() == poster_digest
assert 'href="dev483-pstv-m02.mp4#t=0"' in player
assert 'href="dev483-pstv-m02.mp4#t=15.691"' in player
assert hashlib.sha256((root / "dev483-pstv-m02.mp4").read_bytes()).hexdigest() == (
    "2db6ef6846a0abc890b309f06b64b44f89de845dd234e2e84c278a3ac7378f66")
assert hashlib.sha256((root / "dev483-pstv.jpg").read_bytes()).hexdigest() == (
    "9e689af9a991082889478dc5ec64ed300eb50a14e83f7983809573212110f828")
video = root / "RenegadeVita-A3.5-dev87-physical-M00.mp4"
assert video.stat().st_size == 44746182
assert hashlib.sha256(video.read_bytes()).hexdigest() == (
    "e6f10ac1add71090bfa83246f4829b668d2d7629f25e5c0f3dfd1eb09ea44aaf")
assert (root / "dev87-m00-poster.png").read_bytes().startswith(b"\x89PNG\r\n\x1a\n")
new_video = root / "dev202-practice-vita3k-silent.mp4"
assert hashlib.sha256(new_video.read_bytes()).hexdigest() == (
    "4e07cddc0d42911ad2f2cd5a81d05a32057e75c5c0938f5a54eb718286478899")
for name, digest in {
    "dev541-single.png": "125c2b11abe28d1bcc93cb843542cdde1257b602634c5779477a1a6343609ae9",
    "dev541-m05.png": "74ada5529bfee993e4f0fb0f06deedce3424ba297d0b8e03736fe83c4b8111e7",
    "dev526-m13.png": "f37b88fb94780750084b823f4387e7f2956675079f158d42f1c6a2d79827f7dd",
    "dev505-m10-entrance.png": "715c95928988a36cbb9c4c8ce465c22dd1b319b8977bf54b9af1f4f03642df02",
    "dev204-banner.png": "d00735971158b95138a5d698cf92bb5290a5aff1361e2634c7e1267035af1ddc",
    "dev204-icon.png": "e47a1c2a6cfe0bbbf8473363f1ecb419ebf19e9a2f38e95fd8c78a4a744e8d27",
    "dev204-livearea.png": "001e27fea0d44693ecee0c2b0139b4b176e8a36daabb02972a1c1c8f3838c10e",
    "dev202-main-menu.png": "58823a89f870d01565b3ba8a54ebde1ef7d50c073a7f881858802c9e8b4a8b6d",
    "dev202-practice-loading.png": "61f2f098cc755545e307e87b16d68878e2af096a2b7e9a5cc37f4b1e51f63b25",
    "dev202-practice-gameplay.png": "041a76808d9fe611b7176d660a718f3541e4212b84f77791537128eb0e04e9f2",
}.items():
    assert hashlib.sha256((root / name).read_bytes()).hexdigest() == digest
print("PASS: Three handheld players and PSTV, media hashes, packages, shaders, feedback and timeline")
