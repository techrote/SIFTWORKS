# Fresh fictional picture bucket editor — 2027-01-01 01:47 UTC lane

Base `6630b5a66476e68a307c650ee18a88c6f21a94ec`, #3 draft. This changes only the existing synthetic palette drawing path, not physical process settings, laws, fabrication recipes or calibrations. The process-lane bucket helper is unchanged (exact blob 3b794d02f4439e00449c62df335f0e434033b545).

The shared draft replays an ordered bounded sequence of stencil and bucket edits. Bucket selection examines the current draft, refuses a component touching the selection boundary by default and requires a per-edit explicit override to stage it. The Win32 control shows refusal and coordinate count, resets the override after every bucket attempt, and reuses the existing preview, undo/redo, cancel and confirmation workflow. CLI supports the same operation and requires separate FRESH acceptance. Failed additions retain redo. Mixed operations are replayed rather than committed as an uncontrolled replacement picture. A canonical snapshot and fresh-reference guards remain in force. Nothing changes the committed picture until acceptance.

## Native qualification on DevRig (no foreground or GPU)
- Compiled exact Console, Win32 and host witness against retained compatible native model/process object files using MSVC x64 C++20 /O2 /MT. Exact base blob identities verified for every changed existing path and the bucket dependency. No full clone or model-law changes.
- Host witness 120 checks passed: legacy stencil controls, mixed order, enclosed synthetic component, boundary refusal, explicit override, undo/redo, same-colour refused addition preserves redo, stale Session, explicit confirmation, save/reopen, zero committed simulated history.
- Actual hidden Win32 controls: executable `--picture-bucket-witness` exited 0. All 17 tested control bounds within dialog; refusal, per-edit override reset, undo/redo, preservation of source and canonical acceptance. This is a hidden modeless native witness, not manual modal interaction or GPU qualification.
- Native CLI: default selected single cell refused; explicit override stages one coordinate; undo/redo and cancellation; original/refused/staged/cancelled saves byte-identical SHA256 `966ec7df64717722115f534767c16c430b8d85b94559b64d7426da2bafdb326f`; accepted/reopened SHA256 `a6e0620cc393ac7d948a63bcaeb6b53d357a3076181d2f400fcfd5917a230a3e` (different from original).
- Exact executables: Console 758f411ef3acfa82092309386843e752edaa695bb6ee76b6c999838df84e8523; Win32 d3e066c089eb94022986705f413d6c63c99b24a466e8c0702bc2d2b9230f5aa4; host witness 2d6d1286c89ebba1ee428c3fe62f0d6a8c126aa82f6e4e3184ad808d46e5c338.
- Actual hidden control witness receipt: Hidden Win32 native bucket controls, boundary refusal, per-edit override reset, mixed history undo/redo, unchanged source and canonical accept passed.

Remaining: independent modal owner interaction, wider hosted CI; no release or merge.
