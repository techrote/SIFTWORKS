#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Native CLI black-box test of advisory plans versus actual virtual history.

No real equipment or physical-process settings. The CLI shares the card display
with the Windows application; this does not claim ordinary Win32 modal input.
"""
import pathlib
import re
import subprocess
import sys
import tempfile

checks = 0


def expect(condition, message):
    global checks
    checks += 1
    if not condition:
        raise AssertionError(message)


def main(exe, directory):
    def run(commands):
        result = subprocess.run([exe], input="\n".join(commands + ["quit"]) + "\n",
                                text=True, capture_output=True, cwd=directory,
                                timeout=60, check=True)
        pieces = result.stdout.split("> ")
        expect(len(pieces) == len(commands) + 2, "exact command response count")
        return dict(zip(commands, pieces[1:])), result.stderr

    def snap(name):
        return (directory / name).read_bytes()

    def label(card, plan, selected, history, varied=None):
        expect("PLAN (view only): " + plan in card, "plan label " + plan)
        expect("CURRENT mode selection: " + selected + " (not executed history)" in card,
               "current mode label " + selected)
        match = re.search(r"ACTUAL retained history: removal turns (\d+); film turns (\d+); zero-change turns (\d+)", card)
        expect(match and tuple(map(int, match.groups())) == history, "actual history counts")
        expect("not proof of the card's named modes" in card, "no named-mode provenance claim")
        if varied:
            expect("Profiles varied in removal/film history: " + varied in card, "profile variation")

    # View-only changes must not touch even the exact saved bytes, including
    # custom windows. Invalid plans retain the last valid view selection.
    responses, err = run(["mesa", "regions 0 12 30 70", "save fresh",
                          "experiment plan 1 2", "save picked", "experiment plan 99 0",
                          "save invalid", "experiment list", "experiment clear", "save cleared"])
    expect("current plan retained" in err, "invalid selection explicitly refused")
    expect(snap("fresh") == snap("picked") == snap("invalid") == snap("cleared"),
           "plan change/refusal/clear preserve all saved state")
    label(responses["experiment list"], "Cobra ICP-RIE / ICPCVD", "Cobra ICP-RIE", (0, 0, 0), "no/no")
    label(responses["experiment clear"], "Reference etch / PECVD", "Cobra ICP-RIE", (0, 0, 0), "no/no")

    # A real two-stage virtual experiment with mixed removal and film profiles.
    # The displayed plan is deliberately different from the last selected mode.
    responses, err = run(["load fresh", "etch", "run 3", "icp", "step",
                          "checkpoint", "deposit", "run 2", "icpcvd", "step",
                          "experiment plan 2 1", "save mixed", "report mixed.csv"])
    expect(not err, "ordinary mixed history commands accepted")
    label(responses["experiment plan 2 1"], "Capacitive RIE / PECVD", "ICPCVD", (4, 3, 0), "yes/yes")
    expect("Frozen checkpoint: step 4" in responses["experiment plan 2 1"], "checkpoint evidence")
    expect("Review existing history" in responses["experiment plan 2 1"], "mixed history advisory")
    match = re.search(r"Accepted cells: removed (\d+); film (\d+)", responses["experiment plan 2 1"])
    expect(match and all(int(x) > 0 for x in match.groups()), "real removal and film")

    # Save/load clears the ephemeral plan. Two different subsequent view plans
    # must yield exactly the same next simulation state and export.
    responses, err = run(["experiment plan 1 0", "load mixed", "experiment list",
                          "save reopened", "experiment plan 0 0", "step",
                          "save branch_a", "report a.csv"])
    expect(not err, "first resumed branch")
    label(responses["experiment list"], "Reference etch / PECVD", "ICPCVD", (4, 3, 0), "yes/yes")
    expect(snap("mixed") == snap("reopened"), "exact save/reopen bytes")
    responses2, err = run(["load mixed", "experiment plan 3 2", "step",
                           "save branch_b", "report b.csv", "experiment list"])
    expect(not err, "second resumed branch")
    expect(snap("branch_a") == snap("branch_b"), "different view plans, identical next native state")
    expect(snap("a.csv") == snap("b.csv"), "different plans, identical regional report")
    label(responses2["experiment list"], "Capacitive PE / ICPCVD", "ICPCVD", (4, 4, 0), "yes/yes")

    # A sealed, zero-source control can acquire history without any material
    # change; neither a bookmark nor a chosen profile means completion.
    responses, err = run(["sealed", "etch", "source 0", "step", "experiment list",
                          "checkpoint", "pecvd", "save control", "experiment plan 0 0",
                          "save control_plan"])
    expect(not err, "sealed control accepted")
    card = responses["experiment list"]
    label(card, "Reference etch / PECVD", "Reference etch", (1, 0, 1), "no/no")
    expect("removed 0; film 0; emitted removal/film 0/0" in card, "no accepted or emitted material")
    expect("bookmark is not proof of removal" in card and "Sealed comparison reference" in card,
           "zero control not presented as success")
    expect(snap("control") == snap("control_plan"), "view plan preserves zero checkpoint")
    print("Experiment card native CLI QA PASS", checks, "checks; mixed removal/film:", *match.groups())


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="sift-card-cli-") as temp:
        main(str(pathlib.Path(sys.argv[1]).resolve()), pathlib.Path(temp))
