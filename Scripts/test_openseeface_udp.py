"""Exercise the real UE UDP receiver, expressions, calibration and signal loss.
Uses synthetic OpenSeeFace-format datagrams; never opens a webcam.
"""
import argparse
from pathlib import Path
import socket
import struct
import subprocess
import time

parser = argparse.ArgumentParser()
parser.add_argument("--engine-root", required=True, type=Path)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
log = root / "Saved/Logs/UDPIntegration.log"
log.parent.mkdir(parents=True, exist_ok=True)
if log.exists():
    log.unlink()
packet = bytearray(1785)
struct.pack_into("<di4fBf", packet, 0, 1.0, 0, 640., 480., .8, .25, 1, .1)
struct.pack_into("<3f", packet, 49, -180., -20., 90.)
for index, value in [(8, .4), (10, .8), (12, .7)]:
    struct.pack_into("<f", packet, 1729 + index * 4, value)
process = subprocess.Popen([
    str(args.engine_root / "Engine/Binaries/Win64/UnrealEditor-Cmd.exe"),
    str(root / "VTuberLab.uproject"), "/Engine/Maps/Entry", "-game", "-nullrhi",
    "-nosound", "-unattended", "-VTuberUDPTest", f"-abslog={log}",
], creationflags=subprocess.CREATE_NO_WINDOW)
try:
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError(f"Unreal exited before readiness: {process.returncode}")
        if log.exists() and "VTuberLab: UDP test ready" in log.read_text(errors="replace"):
            break
        time.sleep(.2)
    else:
        raise TimeoutError("Unreal did not initialize within 120s")
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sender:
        for _ in range(90):
            sender.sendto(packet, ("127.0.0.1", 11574))
            time.sleep(1 / 30)
    # Stopping datagrams must clear face/expressions and close the test process.
    code = process.wait(timeout=30)
    assert code == 0, f"Unreal exit code: {code}"
    assert "VTuberLab: UDP expressions, calibration and loss PASS" in log.read_text(errors="replace")
    print("PASS: real UDP reception, mouth, smile, independent blinks, recalibration and signal loss.")
finally:
    if process.poll() is None:
        process.kill()
        process.wait()
