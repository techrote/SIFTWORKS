# 2026-12-31 00:34 — independent canonical dose and sequential seed QA

Base: `35bd9380db15bde8f3c32b209fe142af1e5ed148`. All 42 existing plasma source blobs matched before edits; only independent test registration, a new QA source and a separate standalone CPU CI definition are changed. Existing granular workflow and production app/model/process files unchanged.

## New focused checks

`plasma/qa/surface_nano_competition.cpp` (26 assertions) tests:

- Canonical surface transaction with finite B stock of two cells: incomplete proposal cannot commit; saturating request consumes exactly two B packets and deposits exactly two film cells; separate A stock consumes 400; underlying severity remains unchanged. Double commit rejected with identical saved bytes. Reload preserves both inventories and exact history.
- A recorded pending cycle receives 100 A, pauses at Dose B with zero source, survives exact save/reopen and move assignment, then receives 20 B. Both arms commit identical bytes with zero source during the final purge; no stock or material is synthesized. Counts here are normalized model units, not equipment times or recipes.
- A sequential competing-seed fixture: two sites in a chamber with a sole open neck. A neck-adjacent seed deposits into its access cell first and physically closes access; the interior site subsequently gains zero cells. Reversing the seed order gives the interior exactly one before closure. An open-neck interior-only control gains three. All three arms retain initial severity, uphold ownership and exact material/stock census. Splitting and copying after one packet reproduces the reverse-order state and ledger. This is qualitatively useful for integration: canonical Nano should track local ownership and ordered growth cursor; cached reachability must update after accepted growth. Seed order is an explicit illustrative arbitration rule, not a real material law.
- Independent scratch diagnostic (not a permanent passing test): copy-constructing an active ALD Session after Dose A and stepping through purge A/Dose B/purge B throws `stale surface transaction`. The original completes one cycle. `Lab` copy intentionally generates a fresh runtime revision; implicitly copied `Session::surface_` retains the original token. The ordinary GUI uses move/load and the new matched move path passes, so this is a latent API problem rather than a demonstrated GUI failure. If Session copies are to be supported, rebind pending transaction to the copy's exact state, or make Session explicitly move-only and document snapshot cloning. Exact repro: `Session s; s.sample(Sample::Coating); s.select(Mode::ALD); s.knob(0,25); s.step(); auto copy=s; copy.step(); copy.step(); copy.step();`.

## Actual local qualification and CI

Windows DevRig MSVC 19.44.35228.0, CMake standalone project, Release; fresh complete build, no CUDA or GPU. `cmake -S plasma -B plasma-build -DCMAKE_BUILD_TYPE=Release`, `cmake --build plasma-build --config Release --parallel 2`, `ctest --test-dir plasma-build -C Release --output-on-failure --no-tests=error`.

- All 15/15 CTest suites passed in 4.58 seconds.
- New witness output: `Canonical scarce-dose and sequential seeded growth QA PASS 26 checks; B=2, cavity sites=0/1/3 (neck-first/reversed/open).`
- Separate Linux/Windows CI workflow uses only the standalone C++ project; path triggers scoped to `plasma/**` and the new workflow on PR and main push plus manual dispatch. Existing Split Hopper host check stays separate. Hosted result is not yet known; no Linux actual build claimed. Windows UI compiled, but no foreground/manual play, GPU, actual plasma physics calibration or process hardware validation claimed.

