# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the actual console, not a second implementation of the GUI."""
import pathlib
import re
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
checks = 0

def check(condition, label):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(label)

def run(commands, cwd):
    p = subprocess.run([str(exe)], input="\n".join(commands + ["quit", ""]),
                       text=True, capture_output=True, cwd=cwd, timeout=30)
    check(p.returncode == 0, "native CLI exit")
    return p.stdout, p.stderr

def grids(output, width, height):
    rows = [line.removeprefix("> ") for line in output.splitlines()]
    rows = [r for r in rows if len(r) == width and re.fullmatch(r"[.#MFSgAS]+", r)]
    check(len(rows) == 2 * height, "two ordinary console picture dumps")
    return rows[:height], rows[height:]

def census(ref, now, lo, hi):
    counts = [0, 0, 0]
    for a, b in zip(ref, now):
        for x in range(lo, hi):
            if a[x] != b[x]:
                counts[0 if b[x] == "." else 1 if a[x] == "." else 2] += 1
    return tuple(counts)

def read_summaries(out):
    return [tuple(map(int, r)) for r in re.findall(
        r"Committed: red removed (\d+) \| cyan added (\d+) \| gold replaced (\d+)"
        r" \| groups in windows (\d+)", out)]

with tempfile.TemporaryDirectory(prefix="sift-picture-changes-") as td:
    root = pathlib.Path(td)
    out, err = run(["picture-changes 0 0", "run 3", "picture-changes",
                    "checkpoint", "deposit", "run 6", "reference", "section",
                    "save original.sift", "picture-changes", "save inspected.sift"], root)
    check(not err, "ordinary etch and coating entered without error")
    ref, now = grids(out, 96, 58)
    expected = census(ref, now, 0, 96)
    sums = read_summaries(out)
    check(len(sums) == 3, "three committed inspection summaries")
    check(sums[0] == (0, 0, 0, 0), "fresh blank comparison")
    check(sums[1][:3] == (47, 0, 0), "actual native etch-only comparison")
    check(sums[2][:3] == expected and all(expected), "all three net change classes in real coating workflow")
    check(sums[2][3] > 0, "actual connected groups")
    check("Committed picture entries: 9" in out, "committed stage history exposed")
    check("Original -> live (0,0): Empty -> Empty" in out, "coordinate detail on fresh picture")
    for lo, hi in [(0, 32), (32, 64), (64, 96)]:
        check(f"Picture window [{lo},{hi}) | changed {sum(census(ref, now, lo, hi))}" in out,
              "ordinary regional count from actual picture")
    check((root / "original.sift").read_bytes() == (root / "inspected.sift").read_bytes(),
          "inspection is byte-exact read-only")
    x, y = next((x, y) for y in range(58) for x in range(10, 20)
                if ref[y][x] != now[y][x] and ref[y][x] != "." and now[y][x] != ".")
    out, err = run(["load original.sift", "picture-changes", "save reopened.sift",
                    "regions 10 20", "save clipped-before.sift", "picture-changes 1 0",
                    f"picture-changes {x} {y}", "picture-changes 96 0", "picture-changes 15",
                    "picture-changes 15 0 extra", "save clipped-after.sift"], root)
    sums2 = read_summaries(out)
    check(len(sums2) == 3 and sums2[0] == sums[2], "ordinary save/reopen restores exact inspection")
    clipped = census(ref, now, 10, 20)
    check(sums2[1][:3] == clipped and sums2[2] == sums2[1], "clipped regional counts")
    check("Live (1,0) | outside measurement windows" in out, "valid outside-window coordinate")
    check(f"Original -> live ({x},{y}):" in out and "snapshot group #" in out,
          "actual changed coordinate reveals whole snapshot group")
    check(err.count("coordinates must be inside the picture") == 3,
          "out-of-bounds, incomplete and trailing coordinate input refused")
    check((root / "original.sift").read_bytes() == (root / "reopened.sift").read_bytes(),
          "ordinary reopen remains byte-exact")
    check((root / "clipped-before.sift").read_bytes() == (root / "clipped-after.sift").read_bytes(),
          "clipped and invalid queries leave serialized state untouched")
    out, err = run(["coating", "ald", "step", "save pending-before.sift",
                    "picture-changes", "save pending-after.sift",
                    "run 3", "picture-changes"], root)
    check(not err, "ordinary pending and committed staged coating")
    pending, committed = read_summaries(out)
    check(pending == (0, 0, 0, 0) and "pending excluded" in out,
          "pending surface is not a committed picture change")
    check(committed[:3] == (0, 130, 0) and committed[3] > 0,
          "only actual committed coating changes counted")
    check((root / "pending-before.sift").read_bytes() == (root / "pending-after.sift").read_bytes(),
          "pending inspection does not consume or commit a staged preview")
print(f"Native console committed picture changes: {checks}/{checks} checks; actual workflow {expected} and clipped {clipped}.")
