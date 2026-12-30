"""Educational comparison of the fixed, owned teaching fixture only."""

import argparse
import json
from pathlib import Path
import re

RANGES = ("LabCodeProbe", "LabCodeSecondary", "LabCodeTertiary")
SAMPLES = 5
SHA256 = re.compile("[0-9a-f]{64}")


def read_static(lines):
    """Keep the Ghidra readout independent of Surge's baseline registry."""
    result = {}
    modules = set()
    for line in lines:
        if "SURGE_LAB " not in line:
            continue
        module, name, rva, size, digest = line.split("SURGE_LAB ", 1)[1].split()[:5]
        if name in result or name not in RANGES or not SHA256.fullmatch(module):
            raise ValueError("Duplicate or unexpected fixture identity")
        if not SHA256.fullmatch(digest) or not 0 < int(size) <= 64 or int(rva) < 0:
            raise ValueError("Invalid static range")
        modules.add(module)
        result[name] = (int(rva), int(size), digest)
    if len(modules) != 1 or set(result) != set(RANGES):
        raise ValueError("Expected the three named ranges from one DLL")
    return modules.pop(), result


def compare(lines, observations):
    module, ranges = read_static(lines)
    seen = set()
    counts = {name: 0 for name in RANGES}
    for row in observations:
        name, sequence = row["range_name"], row["stream_sequence"]
        if row["module_sha256"] != module:
            raise ValueError("Different DLL builds")
        if name not in RANGES[:2] or type(sequence) is not int or not 1 <= sequence <= SAMPLES:
            raise ValueError("Unexpected range or sample number")
        if (sequence, name) in seen:
            raise ValueError("Duplicate observation")
        seen.add((sequence, name))
        if row["memory_status"] != "complete" or row["baseline_approved"] is not True:
            raise ValueError("No complete, approved observation")
        if (row["range_rva"], row["range_size"], row["observed_sha256"]) != ranges[name]:
            raise ValueError(f"Disagreement at {name} in sample {sequence}")
        counts[name] += 1
    if len(seen) != SAMPLES * 2:
        raise ValueError("Incomplete sample pairs")
    return {"module_sha256": module, "ranges": [
        {"range": name, "rva": ranges[name][0], "size": ranges[name][1],
         "sha256": ranges[name][2], "matching_samples": counts[name],
         "coverage": "compared" if counts[name] else "not sampled"}
        for name in RANGES
    ]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("static_log", type=Path)
    parser.add_argument("observations", type=Path)
    args = parser.parse_args()
    lines = args.static_log.read_text(encoding="utf-8-sig").splitlines()
    print(json.dumps(compare(lines, json.loads(args.observations.read_bytes())), indent=2))
