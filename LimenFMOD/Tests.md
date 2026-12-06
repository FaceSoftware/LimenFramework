### FMOD automation categories

Run the `Limen.FMOD` automation prefix in the parent's combined headless test run.
No audio banks or audible playback validation are required by these tests.
Gameplay/feature acceptance (volumes, stepping, activation, world/collision
lifecycle) uses exactly one `ProductFilter`; the small material-lookup helper
retains `EngineFilter`. Audio integrations use `ProductFilter`; audio benchmarks
use only `PerfFilter` and stress uses only `StressFilter`. No smoke labels were
added. Existing names/signatures are preserved.

### Volume regressions

- `Limen.FMOD.Volumes.ActorFilter`: unrestricted valid actors, explicit class allow list, rejection of unlisted classes and null actors. Before the fix, the empty allow list accepts null, so the null assertion is expected to fail.
- `Limen.FMOD.Volumes.OverlapTracking`: lower/equal/higher priority filtering, repeated notifications, removal, unknown removal, and re-entry. Before the fix, repeated begin overlap appends a duplicate; the duplicate-count assertion and subsequent preservation assertion are expected to fail.
- Both new tests avoid playback calls. Overlap tests explicitly exclude volume actors from the playback trigger allow list.

Additional regressions in `LimenFMODVolumeTests.cpp` are preserved:

- `Limen.FMOD.Volumes.TriggerFilter`: exact-class allow-list semantics, additional classes, null and destroyed-actor rejection. Null and destroyed-actor assertions are expected to fail before fixes.
- `Limen.FMOD.Volumes.OverlapBookkeeping`: priority filtering, duplicate overlap notifications, removal after a priority change, and repeated removal. Duplicate tracking and priority-change removal are expected to fail before fixes.
- `Limen.FMOD.Volumes.InvalidOverlap`: invalid weak-reference pruning on entry and exit. Pre-fix entry code dereferences the invalid weak reference and may terminate the process before an assertion is reported; exit also fails to prune invalid references. Both paths now prune invalid entries before playback control flow.

Both volume test files share `Private/Tests/LimenFMODVolumeTestAccess.h` so unity and separate translation-unit builds use one consistent friend accessor definition. All existing assertions remain unchanged.

Existing tests also cover step distance accumulation/overshoot/airborne handling, activation, material lookup, actor lifecycle, and deferred volume collision cancellation after EndPlay.

The parent's pre-fix run in `Saved/Automation/LimenPhase2Repro/index.json` confirmed the predicted `ActorFilter` and `OverlapTracking` failures. `InvalidOverlap` was not run pre-fix because the dereference hazard is clear in source. Production now rejects null/destroyed actors, tracks overlaps uniquely, removes exiting volumes regardless of changed priority, and prunes invalid weak references on entry and exit. Post-fix compilation and execution remain delegated to the parent's combined run; no local builds or editor launches were performed. These tests do not validate audible playback.

### Real audio integration (separate run)

Run the distinct `LimenIntegration.Audio.` prefix in an audio-enabled game client (`-game`) or PIE runtime, **not** a dedicated server, editor-only session, or `-nosound` run. These are client-context tests. The parent owns launch commands/builds; do not fold them into the no-sound `Limen.` suite. Every missing dependency produces an explicit test error, not a successful skip. Normal FMOD initialization and bank loading are used unchanged; the tests never create a substitute Studio system or change Content/configuration.

Asset evidence from read-only inspection of `Content/FMOD/Desktop`:

| Bank | Bytes |
| --- | ---: |
| `Master.bank` | 3,564 |
| `Master.strings.bank` | 2,754 |
| `BA_GameCore.bank` | 10,524,736 |
| `BA_Level_AcousticSync_01.bank` | 9,708,576 |
| `BA_Level_PowerRestore_01.bank` | 38,821,344 |
| `BA_Level_SafetyLocks_01.bank` | 18,327,552 |
| `BA_PlayerCharacter.bank` | 1,544,928 |

All seven files have FMOD `RIFF`/`FEV` bank headers, not source-control pointer text. Generated assets exist under `Content/FMOD/Events`, including ambience, footsteps, doors, UI, and level-specific events. The fixture is `/Game/FMOD/Events/Ambience/EV_Amb_AcousticSync.EV_Amb_AcousticSync`; its asset metadata identifies GUID `{ACFEE1AB-3096-452F-A91B-1C17504E4BBB}` and `Oneshot=False`. The AcousticSync bank contains authored parameter name `PA_Danger`. Tests inspect actual runtime parameter metadata rather than infer its range or global/local status from binary bytes.

- `LimenIntegration.Audio.FMOD.ComponentLifecycle`: now creates a **transient** `UFMODEvent` carrying that GUID (no persistent Unreal asset is loaded), resolves its real runtime bank description, requires a non-one-shot event and a writable authored game-controlled parameter, plays through `ULimenFMODAudioComponent`, polls native `PLAYING` state **and advancing timeline**, writes both parameter range endpoints, and verifies native FMOD values (not merely the component cache). A global parameter, if selected by metadata, is restored on cleanup; local parameters go through the component setter. It then verifies explicit stop, successful restart, and native handle release after owner EndPlay.
- `LimenIntegration.Audio.FMOD.VolumeLifecycle`: plays the same real event through a volume's overlap handlers, verifies native playback/timeline progress, requires duplicate triggering overlap to preserve instance identity, verifies overlap-exit stop, then restarts and checks EndPlay stops/releases the event. Overlap callbacks are deliberately injected; this tests playback ownership, not physics overlap detection. It does not claim full multi-actor/priority arbitration coverage.
- Both commands use isolated transient game worlds and bounded 20-second waits per stage. Cleanup destroys their worlds, stops only their own retained handles (including overwritten ones on regression failure), and restores any changed global parameter. They do not unload shared banks or stop unrelated events.

The new source-reviewed lifecycle bug was unconditional event creation on every triggering begin overlap: replacing `EventInstance` orphaned the previous released-but-still-playing loop, so EndPlay could only stop the newest one. Start now preserves a valid instance unless it is stopping, including a queued start that can still report stopped before FMOD processes it; an invalid/released instance can be replaced. The volume test checks both same-tick and playing-state duplicate notifications. The regression test was authored before this fix, but neither a pre-fix nor post-fix audio run/build was performed locally. All real runtime behavior remains to be verified by the parent; no subjective audibility or successful runtime result is claimed.

Parent validation checklist:

1. Build the combined changes after all agents join.
2. Launch an audio-enabled game client with the normal FMOD device/runtime and staged banks; select `LimenIntegration.Audio.` explicitly.
3. Validate native timeline advancement, parameter endpoint round-trips, restart, teardown, and new overlap assertions, including the multi-trigger fix below. Archive the automation report and FMOD initialization/bank logs.
4. As a negative dependency check, run the audio-enabled prefix with `-nosound`; these tests must fail explicitly for unavailable audio/runtime, not pass or skip. Run the separate `LimenIntegration.NoAudio.` scenario to validate intended runtime absence.
5. Continue running existing `Limen.FMOD` tests separately in the ordinary headless suite. No audible-quality, hardware-output, or subjective listening assertions are made by either suite.

### New transient runtime scenarios

All new fixtures use transient worlds, actors, components and event objects; no
dedicated level or test asset is saved. Successful playback still requires
**compiled FMOD bank content**: transient `UFMODEvent` is only a GUID reference,
not an authored FMOD event. No substitute Studio system or fake event is created.

- `LimenIntegration.Audio.FMOD.Failures.MissingEventAndBank`: requires a valid
  audio-enabled runtime, but not the positive fixture event. Generates a GUID
  proven absent from the real runtime; uses a GUID-named nonexistent `.bank`
  path and verifies native `FMOD_ERR_FILE_NOTFOUND`/null bank. Eight component and
  volume attempts must not produce event instances. Never unloads shared banks.
  Expects exactly one file-open diagnostic matching that generated bank filename;
  other bank errors are not covered by the expectation.
- `LimenIntegration.NoAudio.FMOD.RuntimeUnavailable`: **separate** initialized
  engine + loaded FMOD module but no Runtime Studio system, normally
  `-game -nosound`; eight real component/volume attempts with a transient valid
  event GUID must remain handle-free and must not initialize a substitute system.
  Do not include this test in audio-enabled suites. Wrong prerequisites fail.
- `LimenIntegration.Audio.FMOD.Volumes.PriorityPlayback`: real low/high-priority
  volume events; duplicate bookkeeping, low playback, high suppresses low, exit
  restarts low, re-entry restarts high, active-owner destruction, all retained
  native instances released and resource count back to baseline.
- `LimenIntegration.Audio.FMOD.Volumes.MultipleTriggers`: distinct A/B entries
  share one queued event; exiting A must preserve playback/timeline while B
  remains; exiting B stops, re-entry restarts, active owner destruction releases.
  Parent report `Limen-55b16ac7260d4d3eb43e45382096b5ab/Audio/index.json`
  confirmed premature stop before the fix. Production now tracks distinct weak
  triggering actors, removes expired/ineligible entries, ignores unmatched exits,
  and only stops/resumes the highest-priority intersecting volume on the last
  tracked trigger's exit. EndPlay clears occupancy and still stops playback.
  The native playback/timeline/resource reproduction remains unchanged; the
  existing `PriorityPlayback` test also remains intact. Parent rebuild and rerun
  confirmed both pass; see `../Validation.md` for the post-fix Audio report.

Overlaps are injected into the real handlers, not fabricated physics or native
playback. Collision geometry accuracy and audible quality are not asserted.

### Audio performance and stress — separate audio-enabled suites

Prefixes are deliberately **not** `LimenPerformance.*` / `LimenStress.*`, which
are reserved for self-contained no-sound/NullRHI workloads:

- `LimenIntegration.AudioPerformance.FMOD.Emitters.Count1`, `.Count16`,
  `.Count64`, `.Count128` (`PerfFilter`): create requested real Limen emitters,
  require native playing state **and advancing timelines** for every emitter,
  sample 60 batch component ticks, stop/restart, destroy all active owners, and
  check native event-resource count returns to baseline. `AddInfo` reports
  observed mean/max start latency, batch tick and flush-command time, native
  Studio update/Core DSP CPU usage, process FMOD allocation/peak bytes (including
  memory-query result), and event-instance count. Native usage/memory are global
  metrics, not falsely attributed per emitter. Polling startup time is not
  hardware audio-output latency.
  Only `Count128` optionally expects the literal FMOD diagnostic
  `fmod_dsp_joblist.cpp(158) - DSP JobList expanding job from 1024 entries to 2048 entries.`
  for cold-runtime internal bookkeeping growth. `AddExpectedMessage` uses
  warning verbosity, literal substring matching and count `-1`: UE 5.8 count
  `0` requires at least one occurrence, whereas negative counts allow absence
  on warmed reruns. Other growth sizes/diagnostics remain unexpected; all
  playback, resource-cleanup assertions and baseline measurements are unchanged.
- `LimenIntegration.AudioStress.FMOD.PlayStopRestartDestroy` (`StressFilter`):
  32 cycles × 16 emitters, actual play/stop/restart/active owner destruction,
  per-cycle payload-independent native playback and resource-baseline checks.
- `LimenIntegration.AudioStress.FMOD.VolumeOverlapCycles` (`StressFilter`):
  32 real priority-overlap/suppression/exit/restart/active-destruction cycles,
  requiring native resource counts to return to baseline every cycle.

Baseline-only performance is authorized; **no latency/CPU/memory pass-fail
budgets** are invented. Twenty-second stage waits are liveness safeguards.
No real external endpoints are used.

### Runner arguments and remaining prerequisites

Parent owns builds and execution; run `AudioPerformance` / `AudioStress` with
audio-enabled `-game`, no `-nosound`. Use precise prefixes (for acceptance,
`LimenIntegration.Audio.`), not broad `LimenIntegration.Audio`, which can also
match audio performance/stress by substring. `Limen.` excludes all of these.

Optional shared argument for existing lifecycle and new positive audio tests:
`-LimenAudioEventGuid=<GUID>`; default
`ACFEE1AB-3096-452F-A91B-1C17504E4BBB`. This requires normal runtime Master and
`BA_Level_AcousticSync_01` bank loading. A replacement must be sustained,
timeline-advancing, need no programmer-sound callback/external endpoint, allow
128 concurrent instances without stealing, and for `ComponentLifecycle` expose
a writable nonautomatic authored parameter. Virtualized events must retain
advancing timelines. Tests explicitly fail if content cannot meet correctness
assertions rather than reducing emitter counts or synthesizing success.
Run without other clients/tests changing this event's live instances or banks;
baseline resource counts assume the surrounding event workload stays stable.

Additional runtime settings tests in `../Limen/Tests.md` use
`-LimenAudioBus=<bus path>` (default `bus:/`) and
`-LimenDynamicRangeParameter=<writable global parameter>` (default
`PA_DynamicRangeCompression`, range must include 0/1).

Missing compiled banks, unsuitable event limits/timeline behavior, or missing
global parameter metadata need user-provided authored content; no persistent
assets or bank binaries were generated. No custom budget argument is required.
Combined validation passed the DebugGame build, Fast regressions, Audio (7),
AudioPerformance (4), AudioStress (2) and NoAudio (1). See `../Validation.md` for
the reports, pre-fix overlap reproduction and measurement limitations.