"""Review a source export and, in a checkout, compare it with the Git index."""

import json
import re
import subprocess

if __package__:
    from .release_files import ROOT, source_files
else:
    from release_files import ROOT, source_files

PATTERNS = (
    re.compile(r"(?i)[a-z]:[/\\]+Users[/\\]+[^/\\\s]+"),
    re.compile(r"/[U]sers/[^/\s]+/"),
    re.compile(r"gh[pousr]_[A-Za-z0-9]{30,}"),
    re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----"),
)


def compare_inventory(reviewed, tracked):
    """The source ZIP and the repository should expose the same set of paths."""
    for name in sorted(tracked - reviewed):
        yield f"Tracked but absent from the source manifest: {name}"
    for name in sorted(reviewed - tracked):
        yield f"Listed for export but absent from the Git index: {name}"


def inspect_source(root, paths):
    if (root / ".git").exists():
        raw = subprocess.check_output(["git", "ls-files", "--cached", "-z"], cwd=root)
        tracked = set(raw.decode("utf-8").split("\0")) - {""}
        reviewed = {path.relative_to(root).as_posix() for path in paths}
        yield from compare_inventory(reviewed, tracked)

    for path in paths:
        try:
            text = path.read_text(encoding="utf-8-sig")
        except UnicodeDecodeError:
            continue
        if any(pattern.search(text) for pattern in PATTERNS):
            yield f"{path.relative_to(root)}: local path or credential pattern"

    for folder in ("desktop", "checks"):
        package = json.loads((root / folder / "package.json").read_text(encoding="utf-8"))
        for group in ("dependencies", "devDependencies"):
            for name, version in package.get(group, {}).items():
                if not re.fullmatch(r"\d+\.\d+\.\d+", version):
                    yield f"Unpinned dependency in {folder}: {name}"


def check_release(root=ROOT):
    paths = list(source_files(root))
    failures = list(inspect_source(root, paths))
    if failures:
        raise SystemExit("\n".join(failures))
    mode = "Git index and manifest agree" if (root / ".git").exists() else "source export without Git"
    print(f"Checked {len(paths)} files ({mode}). Path, credential pattern and dependency checks passed.")
    return paths


if __name__ == "__main__":
    check_release()
