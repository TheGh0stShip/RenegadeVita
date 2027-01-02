#!/usr/bin/env python3
"""Bounded, loopback-only original client/server world integration fixture."""
import argparse
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import time


def witnessed(log, name, value):
    return re.findall(rf"^a31\.{re.escape(name)}=(\S+)", log, re.MULTILINE) == [str(value)]


def driver_updates(server, client):
    """Cross-check the same occupied vehicles on both peers over time."""
    pattern = re.compile(r"^a31\.bot_driver frame=(\d+) team=([01]) vehicle=(\d+) owner=(-\d+) "
                         r"seat=1 active=1 .*? imports=(\d+) .*?ms=(\d+)\b", re.MULTILINE)

    def samples(log):
        histories = {}
        for frame, team, vehicle, owner, imports, ms in pattern.findall(log):
            histories.setdefault((team, vehicle, owner), []).append((int(frame), int(imports), int(ms)))
        return histories

    host, peer = samples(server), samples(client)
    sides, longest = set(), 0
    for key, source in host.items():
        history = peer.get(key, [])
        if not history:
            if source[-1][0] - source[0][0] >= 180:
                return False, longest
            continue
        # The two processes start at different frames. Use their common
        # steady clock to catch missing seats, including a truncated tail.
        index = 0
        for _, _, stamp in source:
            while index < len(history) and history[index][2] < stamp - 1500:
                index += 1
            if index == len(history) or history[index][2] > stamp + 1500:
                return False, longest
        start, previous, last_change = history[0]
        changed = False
        last_frame = start
        for frame, imports, stamp in history[1:]:
            if imports < previous or frame <= last_frame or stamp < last_change:
                return False, longest
            last_frame = frame
            longest = max(longest, frame - start)
            if stamp - last_change > 3000:
                return False, longest
            if imports > previous:
                changed = True
                previous, start, last_change = imports, frame, stamp
        if changed:
            sides.add(key[0])
    # High bandwidth loopback, sampled every 30 frames. Allow three
    # seconds for a half-second update, including sampling jitter.
    return sides == {"0", "1"} and longest <= 180, longest


def run(binary, retail, output, map_name="Skirmish00.mix", purchases=False, soak=False, scene=False,
        bots=0, teamplay=False, economy=False, round_end=False):
    if type(bots) is not int or not 0 <= bots <= 24 or (bots and (scene or purchases)):
        raise ValueError('Select 0..24 extra bots separately from scene and purchase fixtures')
    if (teamplay or economy) and (bots < 8 or (teamplay and economy)):
        raise ValueError('Use either --teamplay or --economy with at least 8 bots and two factories')
    if round_end and not bots:
        raise ValueError('Use --round-end with --bots to check the host player limit')
    if scene and purchases:
        raise ValueError('Select the scene fixture or purchases separately')
    if soak and not purchases:
        raise ValueError('The local soak requires --purchases')
    if Path(map_name).name != map_name or not map_name.lower().endswith('.mix'):
        raise ValueError('Expected a retail MIX basename')
    output.mkdir(parents=True, exist_ok=False)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as reserve:
        reserve.bind(("127.0.0.1", 0))
        port = reserve.getsockname()[1]
    processes = []
    streams = []
    result = {"transport": "loopback UDP", "port": port, "map": map_name, "purchases": purchases, "passed": False}
    try:
        def start(role):
            roots = []
            for name in ("user", "cache", "mods"):
                root = output / role / name
                root.mkdir(parents=True)
                roots.append(str(root.resolve()))
            log = (output / f"{role}.log").open("w")
            streams.append(log)
            mode = f"REMOTE_{role.upper()}_" + ("PURCHASE_SMOKE" if purchases else "SMOKE")
            command = [str(binary.resolve()), str(retail.resolve()), *roots, map_name, mode, str(port)]
            env = os.environ.copy()
            if round_end and role == "server":
                env["A31_HOST_BOT_ROUND_END"] = "1"
            else:
                env.pop("A31_HOST_BOT_ROUND_END", None)
            if teamplay:
                env["A31_HOST_BOT_TEAMPLAY"] = "1"
            else:
                env.pop("A31_HOST_BOT_TEAMPLAY", None)
            if economy:
                env["A31_HOST_BOT_ECONOMY"] = "1"
            else:
                env.pop("A31_HOST_BOT_ECONOMY", None)
            if bots:
                env["A31_HOST_LOCAL_BOTS"] = str(bots)
            else:
                env.pop("A31_HOST_LOCAL_BOTS", None)
            if scene:
                env["A31_HOST_LOCAL_SCENE"] = "1"
            else:
                env.pop("A31_HOST_LOCAL_SCENE", None)
            if soak:
                env["A31_HOST_LOCAL_PURCHASE_SOAK"] = "1"
            else:
                env.pop("A31_HOST_LOCAL_PURCHASE_SOAK", None)
            proc = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT, env=env)
            processes.append(proc)
            return proc

        server = start("server")
        deadline = time.monotonic() + 180
        while time.monotonic() < deadline:
            log = (output / "server.log").read_text(errors="replace")
            if "a31.remote_server_ready=true" in log:
                break
            if server.poll() is not None:
                raise RuntimeError(f"server exited before world readiness: {server.returncode}")
            time.sleep(0.1)
        else:
            raise TimeoutError("server world initialization timed out")
        client = start("client")
        result["client_exit"] = client.wait(timeout=600 if economy else 240 if (soak or teamplay) else 180)
        result["server_exit"] = server.wait(timeout=75)
        client_log = (output / "client.log").read_text(errors="replace")
        server_log = (output / "server.log").read_text(errors="replace")
        result["passed"] = (result["client_exit"] == result["server_exit"] == 0 and
                            witnessed(client_log, "remote_client_replicated_star", "true") and
                            witnessed(server_log, "remote_server_observed_disconnect", "true") and
                            witnessed(server_log, "remote_server_created_player", "true"))
        if bots:
            result["bots"] = bots
            if round_end:
                preset = output / "server/user/svrcfg_cnc.ini"
                result["round_end_slots"] = (
                    witnessed(server_log, "round_end_slots", "true") and
                    witnessed(server_log, "round_reload_slots", "true") and
                    preset.is_file() and
                    re.findall(rb"^MaxPlayers=([^\r\n]*)", preset.read_bytes(), re.MULTILINE) == [b"4"])
                result["passed"] &= result["round_end_slots"]
            frames = 15000 if economy else 3600 if teamplay else 1500
            if teamplay or economy:
                name = "economy" if economy else "teamplay"
                result[name] = all(witnessed(log, "bot_" + name, "PASS") for log in (client_log, server_log))
                fresh, result["longest_driver_update_frames"] = driver_updates(server_log, client_log)
                result["passed"] &= result[name] and fresh
            result["passed"] &= (witnessed(client_log, "remote_verified_simulation_frames", frames) and
                                 witnessed(client_log, "bots_client", "PASS") and
                                 witnessed(server_log, "bots_server", "PASS"))
        elif not scene and not purchases:
            result["passed"] &= all(witnessed(log, "bots_disabled", "PASS") for log in (client_log, server_log))
        if scene:
            doors = [re.findall(r"^scene\.door=(\d+) ", log, re.MULTILINE)
                     for log in (server_log, client_log)]
            result["scene"] = (len(doors[0]) == 1 and doors[0] == doors[1] and
                               "scene.door_moved=1 opened=1 closed=1 announcements=1/1 alerts=1" in client_log)
            result["passed"] &= result["scene"]
        if soak:
            result["soak"] = True
            result["passed"] &= ("a31.remote_verified_simulation_frames=3600" in client_log and
                                 client_log.count("a31.local_soak_rx=") == 6)
        if purchases:
            result["passed"] = (result["passed"] and
                                "multiplayer.remote_purchase_client=PASS" in client_log and
                                "multiplayer.remote_purchase_server=PASS" in server_log)
    except (RuntimeError, TimeoutError, subprocess.TimeoutExpired) as error:
        result["error"] = str(error)
    finally:
        for proc in processes:
            if proc.poll() is None:
                proc.terminate()
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait()
        for stream in streams:
            stream.close()
        (output / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result))
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--retail", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--map", default="Skirmish00.mix")
    parser.add_argument("--purchases", action="store_true")
    parser.add_argument("--scene", action="store_true",
                        help="Check an animated door and base warnings on a C&C map with two factories and harvesters")
    parser.add_argument("--soak", action="store_true", help="Verify 3,600 frames and continued updates with --purchases")
    parser.add_argument("--bots", type=int, choices=range(25), default=0, metavar="0..24",
                        help="Verify extra server AI slots, movement, replication and human disconnect")
    parser.add_argument("--round-end", action="store_true",
                        help="Reload four human slots and the bot roster after the client leaves")
    parser.add_argument("--teamplay", action="store_true",
                        help="Run 3,600 frames with bot upgrades, factory repairs, driving and team chat")
    parser.add_argument("--economy", action="store_true",
                        help="Run 15,000 frames from zero LAN credits and verify earned upgrades and driving")
    args = parser.parse_args()
    raise SystemExit(run(args.binary, args.retail, args.output, args.map, args.purchases,
                         args.soak, args.scene, args.bots, args.teamplay, args.economy, args.round_end))
