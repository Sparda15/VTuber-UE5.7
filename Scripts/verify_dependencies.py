"""Verify vendored dependency files without contacting the network."""
import hashlib
import json
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
manifest = json.loads((root / "dependencies.lock.json").read_text(encoding="utf-8"))
failed = []
for name, expected in manifest["sha256"].items():
    path = (root / name).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        failed.append(name)
    elif hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        failed.append(name)
if failed:
    print("Missing or modified dependencies:\n" + "\n".join(failed))
    sys.exit(1)
print(f"OK: {len(manifest['sha256'])} dependency files match SHA-256.")
