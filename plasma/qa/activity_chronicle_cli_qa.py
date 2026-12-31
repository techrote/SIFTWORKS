#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent virtual chronology acceptance through the native console.

Only fictional grid events and dimensionless toy state are exercised.
The oracle decodes actual saves, not the production chronology/view API.
"""
import argparse
import itertools
import pathlib
import re
import subprocess
import tempfile

from workflow_cli_qa import model

checks = 0
PHASES = {1: "Purge A", 2: "Dose B", 3: "Purge B"}
ROW = re.compile(
    r"\[(\d+),(\d+)\) ([^\n]+) \| ([^\n]+)\n"
    r" issued/removed/added: (\d+)/(\d+)/(\d+) \| escaped/blocked/rejected: (\d+)/(\d+)/(\d+)\n"
    r" separate A issued/activated: (\d+)/(\d+) \| emitting entries: (\d+)")


def require(ok, desc):
    global checks
    checks += 1
    if not ok:
        raise AssertionError(desc)


def history(path, bookmark=None):
    tick, _, _, ledger = model(path)
    lines = path.read_text().splitlines()
    model_start = next(i for i, line in enumerate(lines)
                       if re.fullmatch(r"SIFT_PLASMA [1-5]", line))
    ver = int(lines[model_start].split()[1])
    require(lines[-1] == "END", "terminal native save")
    entries = []
    tail = (6, 6, 9, 10, 11)[ver - 1]
    for line in (lines[-tick-1:-1] if tick else []):
        values = [int(v) for v in line.split()]
        op, raw = values[0], values[-tail:]
        emitted, removed, added, escaped, blocked, rejected = raw[:6]
        require(emitted == sum(raw[1:6]), "independent packet balance")
        require(removed == 0 if op == 1 else added == 0, "operation direction")
        a, active = raw[7:9] if ver >= 3 else (0, 0)
        # Stored tags take precedence over ordinary, possibly zero-delta rows.
        if ver >= 5 and raw[10]:
            kind = "tagged exchange addition" if op else "tagged exchange removal"
        elif ver >= 4 and raw[9]:
            kind = "tagged patterned growth"
        elif ver >= 3 and raw[6]:
            kind = "completed surface commit"
        elif emitted == 0:
            kind = "no emission"
        else:
            kind = "addition" if op else "removal"
        entries.append((kind, (emitted, removed, added, escaped, blocked, rejected,
                               a, active, int(bool(emitted or a)))))
    sums = tuple(sum(e[1][j] for e in entries) for j in range(6))
    require(sums == (ledger[0] + ledger[1], *ledger[2:]), "actual history-ledger identity")
    require(len(entries) == tick, "actual committed count")
    if bookmark is not None:
        prior_tick, prior_entries, _ = history(bookmark)
        require(entries[:prior_tick] == prior_entries, "immutable historical prefix")
    else:
        prior_tick = None
    return tick, entries, prior_tick


def oracle(path, bookmark=None):
    tick, entries, captured = history(path, bookmark)
    keyed = []
    for i, (kind, totals) in enumerate(entries):
        side = ("no bookmark" if captured is None else
                "captured prefix" if i < captured else "after capture")
        keyed.append(((kind, side), totals))
    rows = []
    start = 0
    for (kind, side), group in itertools.groupby(keyed, key=lambda row: row[0]):
        chunk = tuple(row[1] for row in group)
        end = start + len(chunk)
        rows.append((start, end, kind, side,
                     *(sum(row[j] for row in chunk) for j in range(9))))
        start = end
    require(start == tick, "every committed row belongs to exactly one span")
    return tick, captured, rows


def view(text):
    start = text.find("VIRTUAL ACTIVITY CHRONICLE")
    if start < 0:
        return None
    end = text.index("Ordinary entries carry no inferred historical named-mode identity.", start)
    return text[start:end+len("Ordinary entries carry no inferred historical named-mode identity.")]


def compare(text, expected, page, selection, pending=None):
    tick, captured, rows = expected
    pages = max(1, (len(rows)+2)//3)
    require(text is not None, "actual view emitted")
    require(f"CURRENT selection: {selection} (not executed history)" in text, "current selection is not history")
    require(f"ACTUAL committed entries: {tick} | grouped spans: {len(rows)}" in text, "actual history header")
    mark = ("No after-etch bookmark." if captured is None else
            f"After-etch bookmark: first {captured} committed entries.")
    require(mark in text, "actual immutable bookmark")
    phase = ("No pending surface phase." if pending is None else
             f"Pending next surface phase: {pending} (not credited as committed)")
    require(phase in text, "pending classification")
    require(f"Page {page}/{pages} | zero-based, half-open committed indices" in text, "page boundary")
    actual = [tuple(int(v) if i not in (2, 3) else v for i, v in enumerate(row))
              for row in ROW.findall(text)]
    require(actual == rows[(page-1)*3:page*3], "exact independently grouped page rows/totals")
    require(("No committed spans." in text) == (not rows), "empty-state distinction")
    return pages


def test(exe, root):
    def run(commands, error=None):
        p = subprocess.run([exe], input="\n".join(commands+["quit"])+"\n", cwd=root,
                           text=True, capture_output=True, check=True, timeout=60)
        require((error in p.stderr) if error else not p.stderr, "CLI diagnostics")
        replies = p.stdout.split("> ")[1:-1]
        # There is one response per command, followed by the quit prompt.
        require(len(replies) == len(commands), "response count")
        return [view(reply) for cmd, reply in zip(commands, replies)
                if cmd.startswith("activity-chronicle")]

    def same(a, b):
        require((root/a).read_bytes() == (root/b).read_bytes(), "byte-identical " + a + " / " + b)

    def all_pages(stem, selection, checkpoint=None, pending=None):
        expected = oracle(root/stem, root/checkpoint if checkpoint else None)
        pages = max(1, (len(expected[2])+2)//3)
        cmds = ["load "+stem] + [f"activity-chronicle {p}" for p in range(1,pages+1)]
        observed = run(cmds+["activity-chronicle latest", "activity-chronicle", "save "+stem+"_reopen"])
        for page, text in enumerate(observed[:-2], 1):
            compare(text, expected, page, selection, pending)
        require(observed[-2] == observed[-3] == observed[-1], "latest/omitted agree with last explicit page")
        same(stem, stem+"_reopen")
        return expected

    # An ordinary zero-source row on either side of a real bookmark is the
    # SAME activity kind, but must split into two spans. History also crosses
    # the three-row page boundary. Frozen removal cannot produce another row.
    run(["mesa", "regions 0 12 25 40 55 80", "etch", "run 2",
         "source 0", "run 2", "save prefix", "checkpoint", "save frozen",
         "step", "save frozen_step", "deposit", "source 0", "step",
         "source 1", "step", "source 0", "step", "save mixed"])
    same("frozen", "frozen_step")
    expected = all_pages("mixed", "Reference film", "prefix")
    require(expected[0] == 7 and expected[1] == 4 and len(expected[2]) == 5, "mixed bookmark and pagination")
    require(expected[2][1][:4] == (2, 4, "no emission", "captured prefix") and
            expected[2][2][:4] == (4, 5, "no emission", "after capture"),
            "identical evidence family cannot merge across capture boundary")
    for i, (command, diagnostic) in enumerate([
            ("activity-chronicle 0", "positive page number"),
            ("activity-chronicle -1", "positive page number"),
            ("activity-chronicle 99999999999999999999999999", "positive page number"),
            ("activity-chronicle 3", "out of range"),
            ("activity-chronicle latest extra", "activity-chronicle [latest|PAGE]")]):
        response = run(["load mixed", command, "save bad"+str(i)], diagnostic)
        require(response == [None], "refusal produces no invented history")
        same("mixed", "bad"+str(i))
    run(["load mixed", "checkpoint", "save bad_checkpoint"], "checkpoint needs etch-only")
    same("mixed", "bad_checkpoint")
    run(["load mixed", "activity-chronicle 1", "activity-chronicle 2", "step", "save resumed_view"])
    run(["load mixed", "step", "save resumed_control"])
    same("resumed_view", "resumed_control")

    # Actual uncommitted phases, including observation/reopen of the same
    # canonical model tick and a subsequent committed tagged entry.
    run(["coating", "regions 0 12 25 40", "ald", "save cycle0",
         "step", "save cycle1", "step", "save cycle2", "step", "save cycle3",
         "step", "save cycle4"])
    for stage in range(5):
        expected = all_pages("cycle"+str(stage), "Cyclic ALD",
                             pending=PHASES.get(stage))
        require(expected[0] == (stage == 4), "pending never increases committed tick")
        if stage == 4:
            require(expected[2][0][2] == "completed surface commit", "actual atomic committed tag")
    run(["load cycle2", "activity-chronicle", "step", "step", "save cycled_resume"])
    same("cycle4", "cycled_resume")

    # Independent black-box native serialization tags v4/v5 and read-only
    # latest view. These are simulator state identities, not equipment modes
    # qualified beyond the displayed fictional history.
    for stem, commands, name, kind in [
        ("growth", ["nano-seeded", "run 2"], "NanoCVD patterned growth", "tagged patterned growth"),
        ("beam_remove", ["beam", "step"], "IBE virtual removal", "tagged exchange removal"),
        ("beam_add", ["beam", "ibd", "step"], "IBD virtual transfer", "tagged exchange addition")]:
        run(commands+["save "+stem])
        expected = all_pages(stem, name)
        require(expected[2] and expected[2][0][2] == kind, "retained explicit native tag")

    print(f"Virtual activity chronicle independent CLI PASS: {checks} assertions")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("console", type=pathlib.Path)
    args = ap.parse_args()
    with tempfile.TemporaryDirectory(prefix="siftwork-activity-qa-") as temp:
        test(str(args.console.resolve()), pathlib.Path(temp))

