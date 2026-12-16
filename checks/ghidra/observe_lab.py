"""Educational exercise. Run with the trusted Surge package's embedded Python."""

import json
from pathlib import Path
import sys
import time

# Load only the modules beside this interpreter in the extracted Surge ZIP.
app = Path(sys.executable).resolve().parents[1] / "app"
if not (app / "native/build/lab_module_v2.dll").is_file():
    raise SystemExit("Use resources/python/python.exe from the Surge Windows ZIP.")
sys.path.insert(0, str(app))
from native_stream import NativeSession


def observe():
    session = NativeSession("v2")
    try:
        if not session.ready.wait(5):
            raise RuntimeError("The owned sample did not start.")
        deadline = time.monotonic() + 8
        while session.status()["samples"] < 5 and time.monotonic() < deadline:
            time.sleep(0.05)
    finally:
        status = session.stop()
    if status["state"] != "stopped" or session.process.returncode != 0:
        raise RuntimeError("The owned sample did not finish normally.")
    # Compare the first five samples, even if a sixth arrives during shutdown.
    rows = [r for r in session.snapshot() if r["stream_sequence"] <= 5]
    keys = ("module_sha256", "range_name", "range_rva", "range_size",
            "stream_sequence", "observed_sha256", "memory_status", "baseline_approved")
    return [{key: row[key] for key in keys} for row in rows]


if __name__ == "__main__":
    print(json.dumps(observe(), indent=2))
