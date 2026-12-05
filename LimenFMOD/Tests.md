# FMOD automation coverage

Run the `Limen.FMOD` automation prefix in the parent's combined headless test run.
No audio banks or audible playback validation are required by these tests.

## Volume regressions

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

## Real audio integration (separate run)

Run the distinct `LimenIntegration.Audio` prefix in an audio-enabled game client (`-game`) or PIE runtime, **not** a dedicated server, editor-only session, or `-nosound` run. These are client-context tests. The parent owns launch commands/builds; do not fold them into the no-sound `Limen.` suite. Every missing dependency produces an explicit test error, not a successful skip. Normal FMOD initialization and bank loading are used unchanged; the tests never create a substitute Studio system or change Content/configuration.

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

- `LimenIntegration.Audio.FMOD.ComponentLifecycle`: loads that real asset, resolves its runtime bank description, requires a non-one-shot event and a writable authored game-controlled parameter, plays through `ULimenFMODAudioComponent`, polls native `PLAYING` state **and advancing timeline**, writes both parameter range endpoints, and verifies native FMOD values (not merely the component cache). A global parameter, if selected by metadata, is restored on cleanup; local parameters go through the component setter. It then verifies explicit stop, successful restart, and native handle release after owner EndPlay.
- `LimenIntegration.Audio.FMOD.VolumeLifecycle`: plays the same real event through a volume's overlap handlers, verifies native playback/timeline progress, requires duplicate triggering overlap to preserve instance identity, verifies overlap-exit stop, then restarts and checks EndPlay stops/releases the event. Overlap callbacks are deliberately injected; this tests playback ownership, not physics overlap detection. It does not claim full multi-actor/priority arbitration coverage.
- Both commands use isolated transient game worlds and bounded 20-second waits per stage. Cleanup destroys their worlds, stops only their own retained handles (including overwritten ones on regression failure), and restores any changed global parameter. They do not unload shared banks or stop unrelated events.

The new source-reviewed lifecycle bug was unconditional event creation on every triggering begin overlap: replacing `EventInstance` orphaned the previous released-but-still-playing loop, so EndPlay could only stop the newest one. Start now preserves a valid instance unless it is stopping, including a queued start that can still report stopped before FMOD processes it; an invalid/released instance can be replaced. The volume test checks both same-tick and playing-state duplicate notifications. The regression test was authored before this fix, but neither a pre-fix nor post-fix audio run/build was performed locally. All real runtime behavior remains to be verified by the parent; no subjective audibility or successful runtime result is claimed.

Parent validation checklist:

1. Build the combined changes after all agents join.
2. Launch an audio-enabled game client with the normal FMOD device/runtime and staged banks; select `LimenIntegration.Audio` explicitly.
3. Require both tests to pass, including native timeline advancement, parameter endpoint round-trips, restart, and teardown. Archive the automation report and FMOD initialization/bank logs.
4. As a negative dependency check, run the same prefix with `-nosound`; both tests must fail explicitly for unavailable audio/runtime, not pass or skip.
5. Continue running existing `Limen.FMOD` tests separately in the ordinary headless suite. No audible-quality, hardware-output, or subjective listening assertions are made by either suite.