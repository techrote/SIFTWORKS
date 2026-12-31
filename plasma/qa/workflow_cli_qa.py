#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent, black-box conformance for the educational virtual console.

Reads exact native saved grids (not the canonical workflow code), computes
the expected spatial report, and compares every CSV row and display line.
No real process recipes or equipment controls are involved.
"""
import argparse
import collections
import csv
import pathlib
import re
import subprocess
import tempfile

MATERIALS = ("Empty", "InP", "Protected mask", "Film", "SiC", "GaN", "AlGaN", "Si")
DIRECTIONS = ("up", "side", "down")
BINS = ("0", "1-85", "86-170", "171-255")
HEADER = ("checkpoint_tick", "live_tick", "region_begin", "region_end",
          "scope", "id", "label", "metric", "direction", "value")
checks = 0


def require(value, message):
    global checks
    checks += 1
    if not value:
        raise AssertionError(message)


def model(path):
    # Terminal (current) Lab block is unquoted; the earlier checkpoint is
    # embedded within a quoted field. The test obtains the independent
    # checkpoint snapshot directly from the actual earlier save command.
    lines = path.read_text().splitlines()
    start = [i for i, line in enumerate(lines) if re.fullmatch(r"SIFT_PLASMA [1-5]", line)]
    require(len(start) == 1, f"unique live model in {path.name}")
    pos = start[0]
    version = int(lines[pos].split()[1])
    tick = int(lines[pos + 1].split()[4])
    pos += 3

    def section():
        nonlocal pos
        match = re.fullmatch(r'(\d+) (\d+) ".*"', lines[pos])
        require(bool(match), "section header")
        width, height = map(int, match.groups())
        pos += 1
        cell = [list(map(int, row)) for row in lines[pos:pos + height]]
        pos += height
        require(len(cell) == height and all(len(row) == width for row in cell), "grid shape")
        damage = None
        if version >= 2:
            measured = int(lines[pos])
            pos += 1
            if measured:
                damage = [list(bytes.fromhex(row)) for row in lines[pos:pos + height]]
                pos += height
                require(all(len(row) == width for row in damage), "severity shape")
        return width, height, cell, damage

    reference = section()
    live = section()
    ledger = tuple(map(int, lines[pos].split()))
    require(len(ledger) == 7, "inventory ledger shape")
    require(ledger[0] + ledger[1] == sum(ledger[2:]), "inventory identity")
    require(reference[:2] == live[:2], "aligned grids")
    return tick, reference, live, ledger


def open_air(grid, w, h):
    # Deliberately independent from canonical queue BFS. Expand the frontier
    # by whole set operations rather than borrow any model helper.
    empty = {(x, y) for y in range(h) for x in range(w) if grid[y][x] == 0}
    frontier = {(x, 0) for x in range(w)} & empty
    connected = set(frontier)
    while frontier:
        surrounding = {(x + dx, y + dy) for x, y in frontier
                       for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0))}
        frontier = (surrounding & empty) - connected
        connected |= frontier
    return connected


def observations(early, late, windows):
    checkpoint, reference, etched, _ = early
    live_tick, after_reference, live, _ = late
    require(reference == after_reference, "reference persists")
    w, h, before, severity = reference
    _, _, etch, etched_severity = etched
    _, _, coat, coated_severity = live
    require((severity is None) == (etched_severity is None) == (coated_severity is None),
            "availability persists")
    accessible = open_air(etch, w, h)
    original_access = open_air(before, w, h)
    rows = {}
    display = []

    for a, b in windows:
        prefix = checkpoint, live_tick, a, b
        def emit(scope, ident, label, metric, direction, value):
            key = (*prefix, scope, ident, label, metric, direction)
            require(key not in rows, "unique oracle row")
            rows[key] = value

        def region(metric, value):
            emit("region", 0, "region", metric, "none", value)

        def substrate(m): return m not in (0, 2, 3)
        positions = [(x, y) for x in range(a, b) for y in range(h)]
        removed = collections.Counter(before[y][x] for x, y in positions if etch[y][x] != before[y][x])
        present = collections.Counter(coat[y][x] for x, y in positions)
        films = {(x, y) for x, y in positions if coat[y][x] != etch[y][x]}
        deepest = 0
        for x in range(a, b):
            ys = [y for y in range(h) if substrate(before[y][x])]
            if ys:
                deepest = max(deepest, max((y - ys[0] + 1 for y in ys if etch[y][x] != before[y][x]), default=0))
        region("new_film_cells", len(films))
        region("inaccessible_film_cells", len(films - accessible))
        removed_sites = {(x, y) for x, y in positions if before[y][x] != etch[y][x]}
        original_voids = {(x, y) for x, y in positions if before[y][x] == 0}
        original_enclosed = original_voids - original_access
        newly_opened = original_enclosed & accessible
        region("removed_sites_still_empty", len(removed_sites - films))
        region("removed_sites_refilled_by_film", len(removed_sites & films))
        region("film_original_open_void", len(films & original_access))
        region("film_original_enclosed_void", len(films & original_enclosed))
        region("original_enclosed_void_opened_by_removal", len(newly_opened))
        region("film_newly_opened_original_void", len(films & newly_opened))
        region("columns_with_substrate", sum(any(substrate(etch[y][x]) for y in range(h)) for x in range(a, b)))
        region("deepest_removed_cell", deepest)
        region("severity_measured", int(severity is not None))

        exposed = collections.Counter()
        covered = collections.Counter()
        exposed_bins = collections.Counter()
        covered_bins = collections.Counter()
        retained = collections.Counter()
        initial_damage, gone_damage, remaining_damage = [], [], []
        for x, y in positions:
            old, current, new = before[y][x], etch[y][x], coat[y][x]
            require(old == current or (current == 0 and old != 2), "etch monotonic grid")
            require(current == new or (current == 0 and new == 3), "coat monotonic grid")
            s = severity[y][x] if severity is not None else 0
            bin_id = 0 if not s else (s + 84) // 85
            if severity is not None:
                require(etched_severity[y][x] == (s if current else 0)
                        and coated_severity[y][x] == etched_severity[y][x], "severity not healed by coating")
                if substrate(old):
                    if s:
                        initial_damage.append(s)
                        (remaining_damage if old == current else gone_damage).append(s)
                    if old == current:
                        retained[bin_id] += 1
            if not substrate(current):
                continue
            for nx, ny, direction in ((x, y-1, "up"), (x-1, y, "side"),
                                      (x+1, y, "side"), (x, y+1, "down")):
                if (nx, ny) in accessible:
                    exposed[current, direction] += 1
                    exposed_bins[bin_id, direction] += 1
                    if coat[ny][nx] == 3:
                        covered[current, direction] += 1
                        covered_bins[bin_id, direction] += 1
        def coverage(ids, e, c):
            return " ".join(f"{sum(c[i,d] for i in ids)}/{sum(e[i,d] for i in ids)}" for d in DIRECTIONS)

        display.append(f"[{a},{b}) Removed sites | still empty {len(removed_sites - films)} | refilled by film {len(removed_sites & films)} cells")
        display.append(f"[{a},{b}) Original void | film open/enclosed {len(films & original_access)}/{len(films & original_enclosed)} | newly opened {len(newly_opened)} | film there {len(films & newly_opened)}")
        display.append(f"[{a},{b}) All materials | removed {sum(removed.values())} | film {len(films)} | inaccessible {len(films-accessible)} | deepest {deepest} | coated/exposed up/side/down " + coverage(range(8), exposed, covered))
        for i, label in enumerate(MATERIALS):
            emit("material", i, label, "removed_cells", "none", removed[i])
            emit("material", i, label, "live_cells", "none", present[i])
            for d in DIRECTIONS:
                emit("material", i, label, "exposed_faces", d, exposed[i,d])
                emit("material", i, label, "coated_faces", d, covered[i,d])
            if i:
                display.append(f"[{a},{b}) {label} | removed {removed[i]} | live cells {present[i]} | coated/exposed up/side/down " + coverage([i], exposed, covered))
        if severity is not None:
            for label, v in (("initial", initial_damage), ("removed", gone_damage), ("remaining", remaining_damage)):
                region(label + "_damaged_cells", len(v))
                region(label + "_severity_sum", sum(v))
            for i, label in enumerate(BINS):
                emit("severity_bin", i, label, "retained_substrate_cells", "none", retained[i])
                for d in DIRECTIONS:
                    emit("severity_bin", i, label, "exposed_faces", d, exposed_bins[i,d])
                    emit("severity_bin", i, label, "coated_faces", d, covered_bins[i,d])
            display.append(f"[{a},{b}) Stored severity | damaged cells {len(initial_damage)} -> {len(remaining_damage)} | severity {sum(initial_damage)} -> {sum(remaining_damage)} | damaged coated/exposed up/side/down " + coverage(range(1,4), exposed_bins, covered_bins) + " (coverage, not healing)")
        else:
            display.append(f"[{a},{b}) Stored severity | Severity unavailable: no aligned substrate plane")
    return rows, display


def read_csv(path):
    rows = {}
    with path.open(newline="") as f:
        reader = csv.reader(f)
        require(tuple(next(reader)) == HEADER, "CSV header")
        for row in reader:
            require(len(row) == 10, "CSV row width")
            key = (*map(int,row[:4]), row[4], int(row[5]), *row[6:9])
            require(key not in rows, "CSV unique key")
            rows[key] = int(row[9])
    return rows


def invoke(executable, directory, commands):
    proc = subprocess.run([str(executable)], cwd=directory, input="\n".join(commands + ["quit"])+"\n",
                          text=True, capture_output=True, timeout=45)
    require(proc.returncode == 0, "native console exited normally")
    return proc.stdout, proc.stderr


def field_projection(output, width):
    projections = re.findall(r"Projected columns L/N/R:([^\n]+)", output)
    require(len(projections) == 1, "one actual native wafer display")
    columns = [tuple(map(int, col.split("/"))) for col in projections[0].split()]
    require(len(columns) == width and all(len(c) == 3 for c in columns),
            "projected column geometry")
    diagnostic = re.findall(r"source/sink/retained (\d+)/(\d+)/(\d+) \| L/N/R (\d+)/(\d+)/(\d+)", output)
    require(bool(diagnostic), "virtual field source and sink diagnostics")
    sums = tuple(sum(c[i] for c in columns) for i in range(3))
    for line in diagnostic:
        source, sink, retained, *directions = map(int,line)
        require(source == sink + retained and retained == sum(directions),
                "displayed normalized field conservation")
        require(tuple(directions) == sums and retained > 0,
                "projected columns conserve displayed direction totals")
    return columns


def visible_runs(reference):
    """Find exposed vertical openings independently in the raw reference."""
    width, height, grid, _ = reference
    visible = []
    for x in range(width):
        first = next((grid[y][x] for y in range(height) if grid[y][x]), 0)
        if first not in (0,2,3):
            visible.append(x)
    return [(i, j) for i,j in zip([x for x in visible if x-1 not in visible],
                                 [x+1 for x in visible if x+1 not in visible])]


def test(executable, root, label, etch_commands, windows):
    root.mkdir()
    # All operations below use the program's existing illustrative defaults.
    # The windows are coordinates in the fictional simulation grid.
    def region_command(windows):
        return "regions " + " ".join(f"{a} {b}" for a,b in windows)
    out, err = invoke(executable, root, ["report premature.csv", *etch_commands,
                  "checkpoint", "save early.session", "pecvd", "run 8",
                  region_command(windows), "save late.session", "wafer", "workflow", "report result.csv",
                  "regions 0 4 3 6", "save invalid.session", "report after-invalid.csv"])
    require("Freeze after etch" in err and not (root/"premature.csv").exists(),
            "unfrozen report rejected without creating file")
    require("nonoverlapping" in err, "invalid overlap rejected")
    require(err.count("\n") == 2, "only expected errors: " + err)
    require((root/"late.session").read_bytes() == (root/"invalid.session").read_bytes(),
            "invalid region edit leaves complete session byte-exact")
    require((root/"result.csv").read_bytes() == (root/"after-invalid.csv").read_bytes(),
            "invalid region edit leaves report byte-exact")
    early, late = model(root/"early.session"), model(root/"late.session")
    if label in ("open", "sealed"):
        original_columns = field_projection(out, late[1][0])
        openings = visible_runs(late[1])
        if label == "open":
            require(len(openings) == 2 and windows == [(0,openings[0][1]),
                    (openings[0][1],openings[1][0]),(openings[1][0],late[1][0])],
                    "explicit CLI layout derived from actual immutable reference")
        else:
            require(not openings, "sealed raw reference has no exposed vertical openings")
    else:
        require("Field off; uniform legacy launch." in out, "non-field severity specimen explicitly field-off")
    rows, display = observations(early, late, windows)
    actual = read_csv(root/"result.csv")
    difference = set(rows.items()) ^ set(actual.items())
    require(not difference, f"all independent CSV values match; sample discrepancy={list(difference)[:3]}")
    for line in display:
        require(line in out, "native display mismatch: " + line)
    full = [(0, late[1][0])]
    out, err = invoke(executable, root, ["load late.session", "wafer", "workflow", "report reopened.csv",
                     region_command(full), "workflow", "report whole.csv", "save whole.session"])
    require(not err, "native reopen/whole layout: " + err)
    if label in ("open","sealed"):
        require(field_projection(out,late[1][0]) == original_columns, "reopened projected field exact")
    require((root/"result.csv").read_bytes() == (root/"reopened.csv").read_bytes(), "reopen CSV exact")
    for line in display:
        require(line in out, "reopen display mismatch")
    whole = model(root/"whole.session")
    require(whole == late, "changing measurement layout preserves native model and ledger")
    full_rows, full_display = observations(early, late, full)
    require(read_csv(root/"whole.csv") == full_rows, "whole reference oracle")
    for line in full_display:
        require(line in out, "whole native display mismatch")
    require(late[3][3] > 0, "actual accepted virtual film")
    if label == "sealed":
        require(late[3][2] == 0, "sealed control has no accepted removal")
    else:
        require(late[3][2] > 0, "open test has actual accepted removal")
    print(f"{label}: {len(rows)} region rows + {len(full_rows)} whole rows; "
          f"{late[3][2]} removed cells, {late[3][3]} film cells; exact reopen")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("console", type=pathlib.Path)
    args = p.parse_args()
    executable = args.console.resolve()
    with tempfile.TemporaryDirectory(prefix="sift-workflow-cli-") as d:
        root = pathlib.Path(d)
        # Domain-specific layout for the toy Mesa reference; the second
        # scenario deliberately leaves gaps to prevent accidental full totals.
        test(executable, root/"open", "open", ["mesa", "field dome", "run 3"],
             [(0,30),(30,55),(55,96)])
        test(executable, root/"sealed", "sealed", ["sealed", "field dome", "run 3"],
             [(0,20),(24,57),(61,96)])
        test(executable, root/"severity", "severity", ["sic", "ppde", "endpoint"],
             [(0,17),(21,43),(46,65)])
    print(f"Native console spatial CSV and display oracle PASS {checks} checks.")


if __name__ == "__main__":
    main()
