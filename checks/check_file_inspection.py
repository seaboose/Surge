"""Run in a fresh process with a trusted build of native/inspection_marker.cpp."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from desktop_worker import Workspace
from import_errors import ImportFailure


def check(build):
    launches = []

    def observe(event, args):
        if event in {"subprocess.Popen", "os.startfile", "os.system", "os.spawn"}:
            launches.append(event)

    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        probe = root / "probe.exe"
        marker = probe.with_suffix(".started")
        shutil.copyfile(build / "inspection_marker.exe", probe)
        disguised = probe.with_suffix(".jsonl")
        shutil.copyfile(probe, disguised)
        records = root / "records.jsonl"
        records.write_text('{"seq":1,"reading":23}\n', encoding="utf-8")

        worker = Workspace()
        sys.addaudithook(observe)
        worker.dispatch("import", {"role": "current", "path": str(records)})
        original = worker.current
        if original is None or original.rows[0]["reading"] != 23:
            raise AssertionError("Valid record was not imported")
        for candidate in (probe, disguised):
            try:
                worker.dispatch("import", {"role": "current", "path": str(candidate)})
            except ImportFailure:
                pass
            else:
                raise AssertionError(f"Accepted {candidate.name}")
            if worker.current is not original:
                raise AssertionError("Rejected file replaced the active evidence")
        if launches or marker.exists():
            raise AssertionError(f"Unexpected execution during import: {launches}")

        # Run only the compiled test target, after inspection, to check both signals.
        subprocess.run([str(probe)], cwd=root, check=True, timeout=10)
        if launches != ["subprocess.Popen"] or not marker.is_file():
            raise AssertionError("The launch control did not trigger both signals")
        print("Worker kept valid evidence. No launch observed. Both controls passed.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
