### Categories and launch separation

Every registration has exactly one category. Gameplay/feature acceptance,
game-instance isolation, AI lifecycle/behavior, input replacement/class selection,
settings lifecycle, disk/async persistence, facade failure/rollback, and all
integrations use `ProductFilter`. Small serialization, formatting, validity,
lookup, deterministic-ID, and record-corruption checks retain `EngineFilter`.
No tests in this plugin claim `SmokeFilter`.

Existing names are unchanged. `Limen.` remains the headless fast prefix and
excludes all new performance/stress and opt-in integrations. Do not select bare
`LimenIntegration` in a single run: some children require audio, others explicitly
require no runtime or separate processes. See `../Tests.md` for runner commands
and `../Validation.md` for the combined build and runtime results.

### Persistence and asynchronous operations

- `Persistence.DiskRoundTrip`: missing slot, real write/read independent of the
  source object, overwrite, rejected null write preserving existing data,
  deletion, and rejection of an unrelated concrete save class.
- `Async.InvalidRequests`: null data, empty save name, `NAME_None` load name,
  no completion for rejected requests, and unchanged idle state.
- `Async.RoundTripAndOverlap`: actual asynchronous save/load, slot/user identity,
  restored payload, distinct rejected replacement payload, overlap rejection
  during both save and load, exactly two accepted callbacks, and an immediate
  chained load from the save completion callback.
- `Async.RejectedOverwritePreservesPrevious`: seed payload 7, dispatch a real
  load, reject overwrite payload 99 while busy, assert one accepted callback/no
  rejected callback, and verify payload 7 both in the callback and still on disk.
- `Async.MissingSlot`: a dispatched missing-file load completes exactly once
  with null data and cleared busy state.
- `Async.WriteFailure`: a GUID-named directory blocks creation of the target
  save file; the real asynchronous operation reports failure and becomes idle.
- `Async.DeinitializeWhilePending`: deinitialize before engine completion;
  suppress user completion, clear busy state, and reject further async work.
  A captured lifetime probe waits until the engine releases the completion
  delegate, rather than relying on a fixed sleep.

These `Limen.GameSaves.` tests use independent GUID-named slots, delete only their
own artifacts, and impose 15-second liveness deadlines (not latency budgets).
They never use `GameSaves/GameSlot01`. Disk coverage targets the generic desktop
backend; native console/cloud endpoints are out of scope.

### Handler and game-save failure regressions

- `Failures.HandlerRecord`: payload restoration, one success notification,
  truncated payload failure without success notification, and rejection of
  missing record classes, null targets, and non-save targets.
- `Failures.SaveResult`: successful and failed write completions report distinct
  states, including without a configured modal subsystem.
- `Failures.TruncatedHandler`: the game-save wrapper respects archive failure;
  empty handler collections are valid and missing handler classes fail safely.
- `Failures.PreservesPreviousData`: failed completion restores the previous
  in-memory save, success retains the candidate, and late completion after
  deinitialization does not change state.

These four tests use transient fixtures and narrowly scoped test-only access.
Full facade/world restoration is covered separately below, not by these helpers.

### Process restart and transient world restoration

- Existing `LimenIntegration.Persistence.Write`, `.Read`, `.Delete` retain their
  record-only checks and GUID-named slot. Run in separate processes with the same
  `-LimenPersistenceId=<32 digit GUID>`; these names alone do not restore a world.
- New `LimenIntegration.Persistence.World.Write`, `.World.Read`, `.World.Delete`
  exercise actual `UGameInstance::InitializeStandalone`/`Shutdown`, normal
  `ULimenGameSaveSubsystem` + `ULimenSaveSubsystem` initialization, real async
  facade save, disk persistence, and fresh-process restoration into a new
  transient world. The test handler actually captures/recreates a transient
  actor through `FActorSaveData`; it is not a success-only handler override.
  Reader verifies actor count, transform, payload, run GUID, actor load
  notification, facade loaded flag, and one facade load-completion broadcast.

**Required arguments for each process:**
`-UserDir="<absolute disposable parent>\LimenWorld_<GUID>"`
`-LimenAllowGameSlotAutomation -LimenPersistenceId=<GUID>`, where `<GUID>` is the
same 32-digit GUID in both arguments and all three launches. The runner must
create a fresh ordinary directory outside project `Saved` for the writer and
reuse it for the reader/deleter; do not use symlinks, junctions, or reparse-point
ancestors. Do not copy player settings/saves into it or reuse it concurrently.
Select exactly `LimenIntegration.Persistence.World.Write`, then
`LimenIntegration.Persistence.World.Read`, then
`LimenIntegration.Persistence.World.Delete`, each in a fresh process. For
headless automation, use `-game -unattended -nosound -NullRHI` and the runner's
normal exact-test selection/exit arguments. No dedicated level or saved asset is
needed; use an initialized engine application with Slate, not a pure commandlet.

Verified against UE 5.8 source: `FPaths::ProjectUserDir()` returns the absolute
`-UserDir` override directly (no project-name subdirectory);
`ProjectSavedDir()` appends `Saved`, and the generic desktop save backend writes
`<UserDir>\Saved\SaveGames\GameSaves\GameSlot01.sav`. `-SaveToUserDir` is not
needed when `-UserDir` is supplied. Do not supply `-saveddirsuffix`: the test
requires the resolved `ProjectSavedDir` to equal `<UserDir>\Saved` exactly and
checks the run-specific directory name before any slot read/write/delete or
test-owned game-instance initialization. Missing/relative/wrong overrides fail
closed. Startup occurs before test prerequisites, so correct launch arguments
and a fresh non-redirected directory remain runner responsibilities. This safety
determination applies to the default desktop file backend, not custom/native
save backends that ignore `ProjectSavedDir`.

The production facade hardcodes `GameSaves/GameSlot01`; an arbitrary test slot
cannot be injected without production changes. Writer refuses any preexisting
slot. Reader/deleter deserialize and verify this run's actor GUID and handler
class before touching it. The handler list/autoload developer settings are
changed only in memory and restored; no Content or developer-settings files are
written. The writer/reader fixture also enables one real Limen thread-pool worker
with manual thread count, asserts subsystem creation, and restores all three
overridden thread-pool settings after game-instance shutdown. This avoids the
disabled-subsystem warning without suppressing logs or changing production code.
At least two logical cores are required; a single-core host fails explicitly
before game-instance initialization. Other configured dependencies initialize normally.
Do not run against a player's profile or concurrently with the live game.

### Runtime settings with transient fixtures

- `LimenIntegration.Settings.Culture.RuntimeApply`: applies every available
  culture through the real internationalization/localization system, reads back
  culture/language, restores the full original culture snapshot. Translation
  quality is not asserted and no translation assets are fabricated.
- `LimenIntegration.Settings.Graphics.FrameLimit`: transient duplicate of the
  actual `UGameUserSettings`, applies 75/120/unlimited through the real setting,
  reads back GameUserSettings and engine `t.MaxFPS`, restores original settings.
  Production `ApplySettings` persists engine user settings: **disposable profile**
  required. This is not a hardware frame-pacing benchmark. The fixture explicitly
  recognizes only the seven named temporal-AA/TSR scalability-priority diagnostics
  caused by project `SetByGameOverride` settings; unexpected warnings still fail.
- `LimenIntegration.Settings.Graphics.ScreenPercentage`: transient setting,
  applies 50/75/100 and checks real renderer cvar `r.ScreenPercentage`; restores
  original value/priority. Works without claiming GPU resolution under NullRHI.
  Do not force the tested cvars with higher-priority command-line/console values.
- `LimenIntegration.Audio.Settings.VolumeBus`: audio-enabled `-game`/PIE,
  real FMOD bus (default `bus:/`), transient setting + Unreal `USoundClass`,
  checks native bus volume and sound class at 0.25/0/1 and restores shared bus.
  Optional `-LimenAudioBus=<authored bus path>`.
- `LimenIntegration.Audio.Settings.DynamicRange`: audio-enabled `-game`/PIE,
  writable authored **global** FMOD parameter covering 0 and 1, default
  `PA_DynamicRangeCompression`; optional
  `-LimenDynamicRangeParameter=<authored global parameter>`. Checks real native
  requested values for 1/0/1/0 and restores the original value. Missing metadata
  is an explicit content blocker, never a successful skip or invented parameter.

Audio settings require normal runtime bank loading (including Master), not
`-nosound`. Existing `Limen.Settings.Audio.NoRuntime.*` deliberately require the
opposite, typically a separate `-game -nosound` run; wrong prerequisites now fail
explicitly rather than passing unexercised. No external endpoints are tested.

### Baseline performance and stress

- `LimenPerformance.GameSaves.HandlerPayloadScaling` (`PerfFilter`): 1/16/64
  handlers × 0/1,024/65,536 payload bytes each; deterministic byte payloads;
  real record capture, full serialized byte count, three disk save/load samples
  per workload, and byte-for-byte restoration of every handler. `AddInfo` reports
  capture time and mean disk save/load latency separately. This is a desktop,
  warm-cache baseline, not a platform-independent throughput guarantee.
- `LimenStress.GameSaves.AsyncCyclesAndDeinitialize` (`StressFilter`): 32 real
  async save/load round trips plus 16 pending saves and 16 pending loads
  deinitialized. Checks accepted callback count, payload per cycle, cleared busy
  state, rejected late requests, suppressed teardown callbacks, and waits for all
  96 engine completion delegates to be released. If platform I/O outlives its
  timeout, reports the isolated slot and leaves it rather than racing deletion.

Both workloads are self-contained `-nosound -NullRHI` candidates and excluded
from `Limen.`. No custom arguments or latency/size pass-fail budgets are required:
baseline-only measurements are authorized. Fifteen-second waits are liveness
guards, not performance acceptance thresholds.

### Contracts and remaining work

- `SaveDataAsync` / `LoadDataAsync` return false for invalid, overlapping, or
  post-deinitialization requests; those rejected requests do not call completion.
  Only one asynchronous operation is supported per subsystem; there is no queue.
- Accepted operations complete with busy state already cleared, so a user
  callback can dispatch the next operation. Empty completion functions are
  allowed. Deinitialization suppresses user completion; it does not cancel
  already-dispatched platform disk I/O.
- `ESaveState::SavingFailed` and `LoadingFailed` are appended to preserve existing
  enum values. Failure is no longer reported as a successful completion.
- An unreadable existing game save is not treated as a missing slot and
  automatically replaced. Failed saves retain the last known in-memory data.
- Top-level corrupt/incompatible save formats, world-handler partial rollback,
  power-loss/atomic disk replacement, and modal rendering are not established
  by these tests. No real external endpoints or subjective audio output checks.

Combined validation passed: Fast, local Performance/Stress, Settings, Audio,
NoAudio and three-process record/world persistence. Exact reports and limitations
are in `../Validation.md`. Earlier reports under `Saved/Automation/LimenPhase1Final`
describe historical coverage, not the new tests.