"""Run the Unreal gallery and a local OpenSeeFace tracker together."""
import argparse
from pathlib import Path
import subprocess
import time

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--engine-root", type=Path, required=True)
parser.add_argument("--tracker", type=Path, required=True, help="Path to facetracker.exe")
parser.add_argument("--camera", type=int, default=0)
parser.add_argument("--check", action="store_true", help="Check paths without starting the camera")
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
editor = args.engine_root.resolve() / "Engine/Binaries/Win64/UnrealEditor.exe"
tracker = args.tracker.resolve()
project = root / "VTuberLab.uproject"
for path in (editor, tracker, project, root / "Content/VTuberTests/L_ExpressionGallery.umap"):
    if not path.is_file():
        parser.error(f"Missing file: {path}")
if args.camera < 0:
    parser.error("Camera index must be non-negative")
if args.check:
    print("OK: Unreal, project, gallery and tracker found. Camera inactive.")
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
