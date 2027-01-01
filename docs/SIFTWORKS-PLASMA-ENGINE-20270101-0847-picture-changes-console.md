# Committed picture changes in the ordinary virtual console

The native GUI already exposed its committed Changes overlay, but the portable console
did not expose this read-only inspection: entering the command on the exact predecessor
`93ef50f1079d8a4b61bae218f8d2b6525201fa26` produced "unknown command".

`picture-changes [X Y]` now instantiates the same canonical `PictureChangeInspection`
used by the native GUI, reports removed/added/replaced colours, global connected groups
visible in the selected measurement windows, and each window's actual changed coordinate
and rectangle counts. The optional coordinate describes original -> live colour and,
when changed, the whole snapshot group. An in-picture coordinate outside selected windows
is labelled as such; malformed, incomplete, extra or out-of-bounds coordinates are refused.
Pending surface state is explicitly excluded. This is net endpoint-picture observation,
not physical process history, calibration, tool control, or a material-identity trajectory.

## Actual portable native qualification

67 Git source blobs retrieved and verified at the exact predecessor; GCC 14.2, C++20,
same 17 native model/process/example object files for the predecessor and candidate.
The ordinary native CLI was exercised through stdin/stdout, not a second model:
`python plasma/host/picture_changes_console_witness.py native/candidate`.

- Fresh picture: zero changes. Actual three etch turns: 47 removed, no additions/replacements.
- Freeze preparation then six ordinary virtual coating turns: 12 removed, 382 added,
  35 replaced, five connected groups; nine committed entries. Independent ordinary
  reference/current picture dumps verify all three net counts and the three windows
  (131/137/161 changed coordinates).
- Window [10,20): one removed, 31 added, five replaced; actual changed coordinate group
  lookup and outside-window case. Three malformed coordinate queries refused.
- Ordinary saved bytes are unchanged by inspection, reload, clipped inspection and errors.
- Actual pending staged coating: zero committed changes, explicitly excluded; following
  ordinary commit, 130 added coordinates. Pending inspection saves byte-identical.
- Candidate 27/27; predecessor fails the same witness at the missing inspection summary.
- CTest entry registered when Python 3.9+ exists; CMake executable unavailable in this
  isolated Cloud environment, so registration itself and native Win32 are not yet run.
  The exact test script ran directly using Python 3.12.16/native binary. No GPU claims.

No process-lane code, save schema, virtual law, physical hardware settings, GUI code,
or existing test witness modified.
