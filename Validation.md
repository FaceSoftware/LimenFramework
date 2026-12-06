### Category and workload validation — 2026-12-05

Built `HollowMileEditor Win64 DebugGame` successfully with installed Unreal
Engine 5.8.4. Tests ran on Windows 11, i9-13900KF, 64 GB RAM and RX 7800 XT.
Rendering tests used offscreen D3D12/SM6; ordinary local suites used NullRHI.
Audio suites used the normal FMOD runtime and existing compiled banks.

All completed runs below have zero automation failures, warning-bearing tests,
not-run tests and in-process tests. This is not a claim that engine startup logs
contain no unrelated diagnostics. Reports are local generated artifacts, not
committed source. Paths below are relative to project `Saved\Automation`; each
listed suite directory contains `index.json`.

| Suite | Passed | Run directory / suite directories |
| --- | ---: | --- |
| Smoke | 4 | `Limen-d8503e18f8b643db9fea81ea06fdc4e4\Smoke` |
| Fast, final compiled changes | 231 | `Limen-7bb5c315ce324cde8ed9c9b6cb4c804b\Fast` |
| Local Performance | 13 | `Limen-0d7c7efb7d4747b6adad68227b1f3762\Performance` |
| Local Stress | 8 | `Limen-ef9a20f6c5a341919787f76f2da1740e\Stress` |
| Rendered loading screen and minimap pixels | 2 | `Limen-9b4d4ad70a854515b6e07eeb6e76fcd6\Rendered` |
| Minimap GPU baseline | 1 | `Limen-02e8d7bcf39747f08720c8de94edfd5e\RenderPerformance` |
| Real travel and 32 world transitions | 2 | `Limen-d96b0a032be8488baa4a1ed55dc65056\Travel` |
| Runtime culture, frame limit, screen percentage | 3 | `Limen-c10d86b139aa49fab0025c25a5179877\Settings` |
| Audio acceptance and runtime audio settings | 7 | `Limen-2f102a99003b42cb872a26acd794f872\Audio` |
| Audio emitter-count baselines | 4 | `Limen-33320c0a42ac47bab8149f3035faceda\AudioPerformance` |
| Audio stress, 32 cycles per scenario | 2 | `Limen-974820773a69495a869cd64cfb828512\AudioStress` |
| Explicit unavailable-audio scenario | 1 | `Limen-efe68d98993a482da2ab27b9be6d6314\NoAudio` |
| Record persistence, three processes | 3 | `Limen-06d114c4afe746cc814e429b647a02a8\Persistence-{Write,Read,Delete}` |
| Transient world restoration, three processes | 3 | `Limen-84de8e706f3743b8b7403bb6d7823f23\WorldPersistence-{Write,Read,Delete}` |
| Dedicated inventory correctness | 3 | `Limen-5b40e46020bb47bca1550a778797a6b2\Network-{Server,Client,LateClient}` |
| Dedicated inventory performance | 3 | `Limen-cf4826f61dfd43899b8ace52a7e02b63\Network-Performance-{Server,Client,LateClient}` |
| Dedicated inventory 64-round stress | 3 | `Limen-7cb1d95445924d9fa28124b87527e05e\Network-Stress-{Server,Client,LateClient}` |
| Disconnect/replacement recovery | 3 | `Limen-6089a3b822ea41fdb871439c9b876053\Network-{Server,Client}` and `Limen-7e80cad212f847d792773c34532bfdf0\Network-Client` |

Smoke measured 0.029–0.058 seconds per test, below Unreal's one-second target
on this machine. Fast includes these four; the rows are not counts of unique
tests to add together. The standalone runner checks passed **46 assertions**,
including category/prefix isolation, network role selection, rejected failed,
warning-bearing, incomplete, empty, missing and stale reports, and the isolated
three-process world-persistence profile.

### Reproductions and corrections

- The first Smoke launch selected the entire local namespace because separate
  `Automation` commands reset the controller's category filter. The runner now
  sends `SetFilter ...;RunTests ...` in one Automation command. The four-test
  Smoke report above confirms actual selection, not just generated arguments.
- `Limen-55b16ac7260d4d3eb43e45382096b5ab\Audio\index.json` reproduced early
  playback stop when one trigger left a volume while another remained inside.
  The minimal production correction tracks distinct weak triggering actors and
  stops only after the last tracked trigger exits. The unchanged native playback
  reproduction, priority behavior and resource cleanup pass in the Audio report.
- New world fixtures now pair BeginPlay with EndPlay; travel fixtures select
  Engine GameModeBase rather than requiring game-specific data. Minimap output
  checks use initialized, playing transient scenes, not uninitialized geometry.
- Intentional missing-bank/event diagnostics are matched narrowly to generated
  filenames/GUIDs. Only the 128-emitter baseline recognizes the exact known FMOD
  cold DSP-job-list growth diagnostic. The graphics fixture recognizes seven
  named project-priority override messages. Assertions remain enabled and other
  diagnostics still fail the strict runner.

### Interpretation and exclusions

- Performance records baselines, as requested; no uncalibrated pass/fail timing
  budgets were invented. Seeds/workloads are explicit. Global allocation/CPU
  snapshots, observed polling latency, API blocking and transport-inclusive delay
  are labeled in plugin guides; they are not operation-local peak allocations,
  hardware audio latency or complete frame-hitch profiling.
- Fixtures use transient content and stock engine geometry/maps. FMOD still
  needs its real compiled bank content; transient event objects reference native
  event GUIDs rather than manufacture audio. No dedicated level was added.
- Recovery intentionally removes one acknowledged late peer. Its departed
  process (`Limen-d1222c61d04d44e3ad38807d28834c4f`) was stopped after confirmed
  connection removal and is **not** counted as a passing full client test. The
  server, original and replacement reports above are clean; all live gate
  markers are preserved in the server log/report. Earlier canceled attempts
  remain artifacts, not accepted results.
- External endpoint/Steam-service validation was explicitly excluded by the
  user. No credentials or service contracts were guessed. These runs validate
  the development editor target, not packaged or Shipping builds, subjective
  audio quality, project-authored loading-screen art or automatic inventory
  persistence beyond the explicitly composed scenario.