"""Run one local Survival round with the loopback dash authority."""
import argparse
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import time
import uuid

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT / "SurgeMovementLab.uproject"
LEVELS = ("easy", "medium", "hard", "inhumane")
# Fixed requests for the optional example, in elapsed milliseconds.
DEMO = """@125 root 300 -238
@500 bolt 280 -235
@710 attack_move 298 -225
@900 bolt 300 -230
@2300 walk -510 -200
@2700 dash 40 -645
@3400 dash -340 -510
@5350 attack_move 150 -315
@6480 bolt -100 -245
@7690 walk 375 -710
"""


def game_command(editor, folder, trial, port, level, demo):
    args = [
        str(editor), str(PROJECT), "/Engine/Maps/Entry?game=/Script/SurgeMovementLab.LabGameMode",
        "-game", "-NoVSync", "-ExecCmds=t.MaxFPS 60", "-d3d12", "-nosplash", "-nop4",
        "-NoEpicPortal", "-NoLiveCoding", "-NoAnalytics", "-DisablePython", "-nocrashreports",
        "-AssetGatherAll=false",
        "-DDC=(ProjectPak,InstalledProjectPak,EnginePak=InstalledEnginePak,Local=InstalledLocal)",
        "-SurviveSeed=1337", f"-SurviveDrill=spillway-{level}-v9", "-SurviveReadyGate",
        "-SurviveStudyExitAfterRound", f"-SurviveStudyTrial={trial}", f"-SurviveSavedDir={folder}",
        f"-abslog={folder / 'engine.log'}", "-SurviveLocalRecording", "-SurviveAsyncTelemetry",
        "-SurviveDashAuthority", f"-SurviveDashPort={port}", "-SurviveDecisionTrace",
        "-SurvivePresentation", "-SurviveClips",
    ]
    if demo:
        args += ["-SurviveStudyMode=scripted", "-SurviveTrialScript", "-windowed", "-ResX=1280",
                 "-ResY=720", "-unattended", "-nosound"]
    else:
        args += ["-SurviveStudyMode=human", "-fullscreen"]
    return args


def ready_port(server, folder, trial):
    ready = folder / "ready.json"
    deadline = time.monotonic() + 10
    while not ready.exists():
        if server.poll() is not None or time.monotonic() >= deadline:
            raise RuntimeError("The local dash server did not start.")
        time.sleep(.02)
    data = json.loads(ready.read_bytes())
    port = data.get("port")
    if (type(port) is not int or not 1024 <= port <= 65535 or
            data != dict(host="127.0.0.1", port=port, pid=server.pid, trial=trial, profile="direct")):
        raise RuntimeError("Unexpected local dash server.")
    return port


def check_capture(folder, demo):
    """Unreal may exit normally after a recording error or a manual close."""
    log = (folder / "engine.log").read_text(encoding="utf-8", errors="replace")
    ends = re.findall(r"Survive round ended: session=([0-9A-F]{32}) reason=(\w+) hits=\d+ capture_failed=(\d+)", log)
    if re.search(r"\b(?:overflow|fault|rejected|capture_failed)=[1-9]", log):
        raise RuntimeError("Recording failed. Keep the partial files for diagnosis.")
    if not demo and (not ends or ends[0][1] == "disconnect"):
        print("Round canceled. No complete recording.")
        return
    if len(ends) != 1 or ends[0][1] not in ("completed", "out_of_lives") or ends[0][2] != "0":
        raise RuntimeError("Missing or incomplete round summary.")
    source = folder / "Telemetry" / (ends[0][0] + ".jsonl")
    files = [folder / "ticks.csv", source]
    files.extend(source.with_suffix(f".jsonl.{kind}.csv")
                 for kind in ("timing", "contacts", "cursor", "dash", "view"))
    clips = re.findall(r"Survive clip requests=(\d+)", log)
    saved = sum(p.stat().st_size > 0 for p in (folder / "Clips").glob("*.jpg"))
    if not all(p.is_file() and p.stat().st_size for p in files) or not saved or clips != [str(saved)]:
        raise RuntimeError("Recording files or game images are incomplete.")
    print(f"Round complete. Saved {saved} game images.")


def play(engine, level, demo):
    editor = engine / "Engine/Binaries/Win64" / ("UnrealEditor-Cmd.exe" if demo else "UnrealEditor.exe")
    for file in (editor, PROJECT, ROOT / "Binaries/Win64/UnrealEditor-SurgeMovementLab.dll"):
        if not file.is_file():
            raise FileNotFoundError(f"Check the engine folder and build the project first. Missing {file}")
    trial = uuid.uuid4().hex
    folder = ROOT / "Saved/Rounds" / trial
    if folder.resolve() != folder or " " in str(folder):
        raise RuntimeError("Use a local project folder without spaces or links.")
    actions = folder / "StudyActions"
    actions.mkdir(parents=True)
    if demo:
        (actions / f"{trial}.txt").write_bytes(DEMO.encode("ascii"))
    print(f"Local recording folder {folder}", flush=True)
    env = dict(os.environ, SURGE_DASH_TOKEN=secrets.token_hex(16))
    server_cmd = [sys.executable, "-I", "-B", "-S", str(ROOT / "dash_server.py"),
                  str(folder), trial, "direct"]
    with subprocess.Popen(server_cmd, cwd=ROOT, env=env) as server:
        try:
            port = ready_port(server, folder, trial)
            command = game_command(editor, folder, trial, port, level, demo)
            subprocess.run(command, cwd=ROOT, env=env, timeout=265, check=True)
        finally:
            (folder / "stop").touch()
            try:
                server.wait(timeout=5)
            except subprocess.TimeoutExpired:
                server.kill()
                raise
        if server.returncode:
            raise RuntimeError("The dash server ended with an incomplete session.")
    check_capture(folder, demo)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True, help="Unreal Engine 5.8 installation")
    parser.add_argument("--level", choices=LEVELS, default="easy")
    parser.add_argument("--demo", action="store_true", help="play the scripted example and exit")
    args = parser.parse_args()
    if os.name != "nt":
        parser.error("This project targets Windows.")
    try:
        play(args.engine.resolve(), args.level, args.demo)
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        parser.exit(1, f"Survival could not finish. {error}\n")


if __name__ == "__main__":
    main()
