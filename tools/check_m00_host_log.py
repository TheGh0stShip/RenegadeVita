"""Check both static-world probes in order, keeping archived evidence distinct."""
import argparse
from pathlib import Path


def expected(legacy):
    for restores in (1, 2 if legacy else 4):
        yield "runtime.checks=45" if legacy else "runtime.checks=46"
        yield "runtime.failures=0"
        if legacy:
            yield "world.render.geometry_checksum=34FFAD42"
        else:
            yield "world.render.geometry_checksum=2E5183CE"
            yield "world.render.mesh_name_checksum=E4403A07"
        yield f"world.default_render_target_resets={restores}"
        yield "A3.0 original M00 world runtime: PASS"


def validate(lines, retained=False):
    prefixes = tuple(line.partition("=")[0] + "=" for line in expected(False) if "=" in line)
    actual = [line.rstrip("\r\n") for line in lines
              if line.startswith(prefixes + ("A3.0 original M00 world runtime:",))]
    if actual == list(expected(False)):
        return "current"
    if retained and actual == list(expected(True)):
        return "historical (before translucent deferral and shutdown restore)"
    raise ValueError(f"M00 static and gameplay-seed fingerprints do not match: {actual[:14]}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--retained", action="store_true")
    args = parser.parse_args()
    with args.log.open(errors="replace") as stream:
        try:
            print("M00 host evidence:", validate(stream, args.retained))
        except ValueError as error:
            parser.error(str(error))
