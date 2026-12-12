"""Run the Unreal gallery and a local OpenSeeFace tracker together."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--engine-root", type=Path, required=True)
parser.add_argument("--tracker", type=Path, required=True, help="Path to facetracker.exe")
parser.add_argument("--panel", action="store_true", help="Select and start cameras inside Unreal")
selection = parser.add_mutually_exclusive_group()
selection.add_argument("--camera", type=int)
selection.add_argument("--camera-name")
parser.add_argument("--list-cameras", action="store_true")
parser.add_argument("--check", action="store_true", help="Check paths without starting the camera")
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
editor = args.engine_root.resolve() / "Engine/Binaries/Win64/UnrealEditor.exe"
tracker = args.tracker.resolve()
project = root / "VTuberLab.uproject"
for path in (editor, tracker, project, root / "Content/VTuberTests/L_ExpressionGallery.umap"):
    if not path.is_file():
        parser.error(f"Missing file: {path}")
if args.panel and not (args.check or args.list_cameras):
    if args.camera is not None:
        parser.error("Use --camera-name or select a device in the panel.")
    env = dict(os.environ, VTUBER_TRACKER=str(tracker), VTUBER_CAMERA=args.camera_name or "")
    raise SystemExit(subprocess.call([str(editor), str(project), "/Game/VTuberTests/L_ExpressionGallery",
                                     "-game", "-windowed", "-VTuberLive", "-VTuberPanel",
                                     "-NoLiveCoding"], env=env))
try:
    result = subprocess.run([str(tracker), "-l", "1"], cwd=tracker.parent,
                            capture_output=True, timeout=30, check=True,
                            creationflags=subprocess.CREATE_NO_WINDOW)
except (OSError, subprocess.SubprocessError) as error:
    parser.error(f"Cannot enumerate OpenSeeFace cameras: {error}")
devices = {}
for line in result.stdout.decode("utf-8", errors="replace").splitlines():
    match = re.fullmatch(r"(\d+): (.+)", line.strip())
    if match:
        devices[int(match[1])] = match[2]
for index, name in sorted(devices.items(), key=lambda item: item[1].casefold()):
    print(f"{index}: {name}")
if args.list_cameras:
    raise SystemExit(0)
if not devices:
    parser.error("No cameras reported by OpenSeeFace.")
if args.camera_name is not None:
    matches = [i for i, name in devices.items() if name.casefold() == args.camera_name.casefold()]
    if len(matches) != 1:
        parser.error("Camera name missing or ambiguous. Select a current --camera index.")
    args.camera = matches[0]
if args.camera is None:
    if len(devices) == 1:
        args.camera = next(iter(devices))
    elif not args.check:
        try:
            args.camera = int(input("Camera index: "))
        except (ValueError, EOFError):
            parser.error("Choose a listed camera index.")
if args.camera is not None:
    if args.camera not in devices:
        parser.error("Camera index unavailable.")
    print(f"Selected: {devices[args.camera]} ({args.camera})")
if args.check:
    print("Check complete. Camera inactive.")
    raise SystemExit(0)

game = subprocess.Popen([str(editor), str(project), "/Game/VTuberTests/L_ExpressionGallery",
                         "-game", "-windowed", "-VTuberLive", "-NoLiveCoding"])
capture = None
try:
    capture = subprocess.Popen([str(tracker), "-c", str(args.camera), "-i", "127.0.0.1",
                                "-p", "11573", "-s", "1"], cwd=tracker.parent,
                               creationflags=subprocess.CREATE_NO_WINDOW)
    while game.poll() is None:
        if capture.poll() is not None:
            raise SystemExit(f"OpenSeeFace stopped ({capture.returncode}). Check camera index and access.")
        time.sleep(.25)
    raise SystemExit(game.returncode)
finally:
    if capture is not None and capture.poll() is None:
        capture.terminate()
        capture.wait()
