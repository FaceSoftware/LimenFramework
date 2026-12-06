### Framework plugin tests

The six plugins' fast development automation tests use the `Limen.` prefix.
Process-level and bank-backed tests use `LimenIntegration.` and must be run in
their required runtime, not included in an unconfigured headless fast run.
Current category/workload results are recorded in [Validation.md](Validation.md);
the historical verification sections below describe earlier test work.

### Coverage

| Plugin | Focused regression coverage |
| --- | --- |
| `Limen` | Game-instance context/type isolation; save serialization, disk/restart round trips, async failure/overlap/teardown, handler corruption/recovery; culture/resolution/monitor and key mapping validation; no-FMOD audio settings; AI exposure/BT invalid-context lifecycles |
| `LimenCore` | Math/geometry, world queries, decimal/string/grid utilities, concurrent arrays/type IDs, abilities, timers, async input, polymorphic data, save errors; objectives, puzzles, upgrades, spawns, settings/storage, cinematics/transitions, minimap/mirrors, notifications/hints/subtitles/triggers, native widgets/modals, random streams and real worker teardown |
| `LimenFMOD` | Footsteps, component/deferred-volume teardown, invalid/duplicate/prioritized overlaps; real native event playback/timeline, parameter round-trip, stop/restart and owned-instance release |
| `LimenInteraction` | Inventory identity/conservation/capacity/replication; slot/grid lifecycle; real line/proximity/physics detection and grab/release; door locks/keys, archives/notes, flashlight/battery lifecycle, weapon ammo/reload/damage/projectile/trace paths |
| `LimenOnline` | Real ephemeral-port loopback HTTP verbs, UTF-8/headers, errors/timeouts/teardown; offline Steam-manager/callback lifecycle; local chat, formatting, binary-safe versioned encryption, legacy reads and malformed input |
| `LimenProceduralGeneration` | Builder state/failure/overlap/stale completion, manager cleanup; actual worker execution, cooperative cancellation/join, delegate/parameter/result ownership and seeded sync/threaded equivalence; geometry/regeneration |

Tests are under each module's `Private/Tests` directory, guarded by
`WITH_DEV_AUTOMATION_TESTS`. They create transient objects/worlds and isolated,
GUID-named save slots that they clean up. Fast tests do not need external
accounts, services, FMOD banks, or project maps. The local HTTP test binds only
loopback on an ephemeral port. Audio integration requires the documented project
banks/events; it fails explicitly when its dependencies are unavailable.

### Running

Build `HollowMileEditor Win64 DebugGame`, then run the matching DebugGame command
editor with `-unattended -NullRHI -nosound`,
`-ExecCmds="Automation RunTests Limen."`,
`-TestExit="Automation Test Queue Empty"`, and a `-ReportExportPath`.
`LimenCore/Tests.md` has complete PowerShell commands for this checkout.

Check the exported `index.json` counters, not just the process exit code: Unreal
returned zero even on the failing reproduction runs.

`Scripts\Run-LimenTests.ps1` provides repeatable entry points and rejects missing
reports, failures, warning-bearing passes, incomplete runs and empty selections:

```powershell
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Fast
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Persistence
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Audio
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Fast -Render
```

Persistence runs Write, Read and Delete in **three separate processes**, with a
GUID-restricted slot namespace. Read validates nested handler and generic object
records. The runner attempts cleanup even if Read fails. Audio runs `-game`
without `-nosound`; native playback state/timeline is automated, subjective
listening is not.

### Categories and opt-in workloads

Each test has exactly one Unreal category flag. Low-level reusable utilities,
serialization and concurrency contracts remain **Engine**. Delivered gameplay
features and end-to-end integrations use **Product**. A small dependency-light
subset uses **Smoke**; smoke tests must remain below one second each.
Passing invalid-input/rejection regressions remain Engine or Product, not
**Negative**. **Standard** is Unreal's combined Smoke/Engine/Product/Performance
selection, not a flag to assign to tests.

The runner limits category selections to Limen names; it does not run unrelated
engine/project tests. Existing `Limen.*` names are preserved. New local
benchmarks use `LimenPerformance.*` and sustained workloads use `LimenStress.*`,
so neither enters Fast through a name-prefix match. Fast explicitly selects
Standard categories within `Limen.*`; it is not the global Standard selection.
Runtime-dependent workloads remain under `LimenIntegration.*` and require their
own launch path even when their category is Product or Performance.

### Forgejo category selection

Custom and reusable builds expose `run_smoke_tests`, `run_engine_tests`,
`run_product_tests`, `run_performance_tests`, `run_stress_tests` and
`run_negative_tests`. Only Smoke defaults to enabled. Disable all six to skip
the test-editor build and automation gate. Release explicitly enables Smoke
and disables every other category, independently of reusable-workflow defaults.
These replace the previous `run_tests` input; update any additional callers.

Product includes local regressions, record/world persistence, settings, no-audio,
audio, rendered acceptance, Product-only travel and multiplayer correctness.
Performance includes local, audio, rendered and multiplayer benchmarks. Stress
includes local, audio, Stress-only travel and multiplayer workloads. The optional
categories require the documented runtime prerequisites on the Windows runner;
missing FMOD banks, graphics or GPU timestamps are failures, not silent skips.
The multiplayer runs use the dedicated-server topology; optional recovery,
listen-host and impairment variants remain manual.

There are currently no Limen Negative tests. Its opt-in switch selects
`NegativeFilter` and deliberately fails on an empty report rather than treating
zero executed tests as coverage. Standard has no separate switch: enable its
constituent Smoke, Engine, Product and Performance categories instead.
For mixed integration suites, `-TestCategory Product` or `-TestCategory Stress`
restricts category selection and gives each run a distinct report directory.
The direct runner's existing Fast default is unchanged.

Workflow dispatch/default checks (including all 64 category combinations) run
without Unreal from the repository root:

```powershell
.\.forgejo\tests\Test-WorkflowTestSelection.ps1
```

### Manual category and workload selection

From the Unreal project directory:

```powershell
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Smoke
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Engine
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Product
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Performance
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Stress
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Rendered -Render
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite RenderPerformance -Render
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite AudioPerformance
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite AudioStress
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite NoAudio
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Settings
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite WorldPersistence
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Travel
```

Performance workloads initially **record baselines**, as agreed, rather than
enforce uncalibrated hardware-specific timing limits. Correctness assertions
still fail normally. Logs and exported test entries contain workload sizes and
measurements; compare like-for-like builds, hardware and runtime settings.
The minimap render benchmark records GPU timestamp duration separately from
synchronized CPU wall time and requires GPU timestamp support. Its scene actors
and render targets are transient, with engine basic-shape geometry.
No dedicated project test level or external-service credentials are required;
real external-endpoint validation is explicitly excluded. Audio workloads retain
the existing documented FMOD bank/event prerequisites.

WorldPersistence uses three separate processes and a fresh GUID-named disposable
user profile. It refuses existing profiles and reparse-point ancestry before
launching because the game-instance facade uses a fixed slot name. Do not copy
these test flags into a launch using your normal user profile. The tests also
verify the resolved saved directory and save ownership before slot access.
NoAudio separately verifies the unavailable-audio path with `-nosound`.

Use `-AdditionalArguments @('-SomeTestOption=value')` to forward test-specific
options. Editor output is retained in the suite log; add `-Verbose` to mirror it
to the console. Runner selection/report-validation checks can run without Unreal:

```powershell
.\Plugins\LimenFramework\Scripts\Tests\Test-RunLimenTests.ps1
```

Those checks substitute only the child editor process and exercise suite
selection plus report rejection. They do not substitute for actual plugin test
execution.

For network performance or stress, add the same `-NetworkWorkload Performance`
or `-NetworkWorkload Stress` to **all three** Server/Client/LateClient commands
below. These are coordinated multi-process suites, not part of local
Performance/Stress. Disconnect/reconnect recovery uses explicit milestones and
replacement clients; see `LimenInteraction\Tests.md` for that sequence.
Give its deliberately departed client a separate fresh `RunId`, and give the
replacement another fresh `RunId` (or an unused participant report path).
`RunId` isolates reports/profiles, not network connections; all peers connect
through the same `Port`. Use distinct ports for concurrent independent runs.
The departed client's missing/failed report is intentional, never a pass or a
substitute for the three required clean final reports.

**Do not run the inventory network `.Server` or `.Client` tests alone in Session
Frontend.** They are coordinated multi-process integration tests, not standalone
editor tests. Without one server and two separate clients in a running network
world, they will time out (`Inventory transport timed out`); selecting both test
names in a single editor session does not create those processes.

For the normal inventory network scenario, use three PowerShell terminals at the
project root with the same fresh 32-digit GUID. Build the matching development
editor first; the runner does not build. Allow local loopback networking and use
an available port (default `17877`, overridden with the same `-Port` on all peers).
The runner supplies the engine Entry map and base game mode; no dedicated test
level, Steam accounts, FMOD banks or rendering are required.

```powershell
# Terminal 1
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Server -RunId '<guid>'
# Terminal 2, once the server is listening
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite Client -RunId '<guid>'
# Terminal 3, started alongside Terminal 2; delays its connection by 15 seconds
.\Plugins\LimenFramework\Scripts\Run-LimenTests.ps1 -Suite LateClient -RunId '<guid>'
```

Use `-HostMode Listen -NetworkImpairment` on Server to exercise a listen host with
75 ms lag and 5% packet loss; those commands are logged when applied. All three
reports must pass. Separate ports/run IDs permit isolated runs. The test has a
100-second deadline; do not start LateClient before the ordinary Client. A late
client must first observe the already-transferred/re-added stage, not initial
state. The server requires acknowledgements from two actual remote connections.
Inventory and equipment assertions cover identity, conservation, callback counts,
dynamic slots, removal/re-addition, occupied late-join snapshots and actor cleanup.

If the normal scenario times out:

- Confirm the server log contains `GameNetDriver ... listening on port 17877`
  (or your chosen port) before launching the clients.
- Keep all three processes running together. Launch `LateClient` immediately
  after `Client`, not after it finishes; the runner supplies the 15-second delay
  and required late-join flag. Do not replace it with a second ordinary `Client`.
- Check that both clients connect to the same server port and that local
  networking is not blocked. Increasing the timeout does not fix a missing peer.
- Inspect `Saved\Logs\Limen-<guid>-Network-{Server,Client,LateClient}.log` and
  `Saved\Automation\Limen-<guid>\Network-{Server,Client,LateClient}\index.json`
  for connection errors and failed assertions. All three reports must pass;
  choose a fresh GUID before retrying.

The disconnect/reconnect scenario has different timing and participant handling;
follow [the recovery sequence](LimenInteraction/Tests.md#network-prerequisites-and-arguments)
rather than applying the normal three-terminal timing to it.

A packaged **client** executable cannot become a dedicated server through
`-server`. Use the default editor executable for Dedicated, with packaged clients
if desired. A separately built Server-target executable requires the explicit
`-Packaged -DedicatedServerBinary` flags. The runner rejects the unsupported
client-as-dedicated combination rather than waiting for a transport timeout.
Report paths cannot already contain `index.json`: choose a fresh RunId on reruns.
Each process gets isolated user/config data, shared only by the three persistence
phases. The runner verifies leaf test states/counts as well as summary counters.

### Review evidence

- The existing binaries ran 45 tests: 38 passed and 7 failed. Failures covered
  inventory retrieval/definitions, procedural lifecycle/geometry/regeneration,
  and an incorrectly initialized FMOD test actor.
- After those fixes and expanded coverage, 45 of 48 tests passed. New core tests
  reproduced missing deserialization bytes and an invalid initial timer state;
  an inventory test also needed to count its successful re-add separately from
  removals. Further authority coverage found duplicate replication entries.
- Generated reports are under `Saved/Automation/LimenReviewBaseline` and
  `Saved/Automation/LimenReviewRegression`; logs are under `Saved/Logs`.
- Final verification with Unreal Engine 5.8.4: `HollowMileEditor Win64 DebugGame`
  builds successfully, and all **53 tests pass with 0 warnings, 0 failures, and
  0 not run**. Counters were checked in
  `Saved/Automation/LimenReviewFinalClean/index.json`. `git diff --check` passes.
  Intentional invalid-input warnings are matched with exact expected counts;
  transient-world fixtures register and release their engine world contexts.

### Implementation phase 1: persistence and lifecycle failures

- Added **20 tests**, taking the suite from 53 to **73**. The first reproduction
  report, `Saved/Automation/LimenPhase1Repro/index.json`, captures the async
  validation/overlap/state failures and all five initial procedural regressions.
- `LimenPhase1Regression/index.json` confirms the procedural and asynchronous
  fixes, and reproduces the remaining handler-record and save-result defects.
  It also exposed an abstract-class test fixture, subsequently corrected.
- Final build: `HollowMileEditor Win64 DebugGame`, Unreal Engine 5.8.4, succeeded.
  `Saved/Automation/LimenPhase1Final/index.json` records **73 succeeded, 0 with
  warnings, 0 failed, 0 not run**. Tracked changes pass `git diff --check`.
- Save fixes reject overlapping asynchronous work, clear busy state before user
  completion callbacks, suppress completions after deinitialization, detach the
  save widget listener, propagate archive failures, and distinguish failure from
  success. The game-save wrapper retains the previous in-memory save on failed
  writes and no longer automatically overwrites an existing unreadable save.
  See `Limen/Tests.md` for precise coverage and the callback contract.
- Procedural fixes release failed/retired managers, reject invalid transitions,
  ignore duplicate/stale completions and notifications, reject null results,
  preserve state for retries, and clean up managers during `EndPlay`. Deferred
  test completions are deterministic; they are not actual worker-thread tests.

### Continuing implementation evidence

- `LimenPhase2Repro` reproduced base-inventory identities, stack multiplication,
  capacity and callback defects, active ability lifecycle failures, async input
  world/repeated activation, and FMOD actor filtering/duplicate overlaps.
- `LimenPhase3OtherRepro` reproduced slot initialization/occupied-snapshot,
  settings dirty-state, and storage duplicate/class-filter defects.
- `LimenWeaponsRepro` reproduced discarded processed damage, semi-auto repeat
  firing and projectile expiry/teardown failures. Ammo boundary failures were
  also observed before the weapon fixes. Notification/AI/damage fixtures exposed
  invalid lifecycle/abstract-object setup; those are not production regressions.
- Dedicated and impaired-listen three-process inventory runs passed before the
  subsequent equipment/callback expansion. Expanded checks require a fresh run;
  do not infer them from earlier binaries.
- The expanded equipment/dynamic-slot/callback scenario subsequently passed all
  three impaired-listen reports under
  `Saved/Automation/Limen-26120500000000000000000000000010`.
- `LimenAudioRuntime/index.json` records both bank-backed FMOD integration tests
  passing. Restart persistence passed with separate Write/Read/Delete processes
  under `Saved/Automation/Limen-26120500000000000000000000000004`.
- This section records intermediate evidence, not a final clean-suite claim.
  Consult the latest reports and the module-specific notes for precise coverage.

### Current verified results

The prior full validation grew from **73** to **224** registered tests. Seven
additional integration test definitions cover persistence (3), audio (2), and
network roles (2); the Client definition runs independently on both clients.
These are coverage counts, not a claim that every behavior is tested.

All report paths below are relative to `Saved/Automation/`; the numbered run IDs
are the final two digits of `Limen-261205000000000000000000000000NN`.

| Run | Evidence | Result |
| --- | --- | --- |
| 45 | `Fast/index.json`, DebugGame editor, NullRHI, binary-safe encryption follow-up | 227 clean passes |
| 44 | `Fast/index.json`, DebugGame editor, NullRHI | 224 clean passes |
| 36 | `Fast/index.json`, DebugGame editor, offscreen DX12 | 224 clean passes |
| 37 | `Fast/index.json`, cooked Development package, offscreen DX12 | 224 clean passes |
| 39 | `Audio/index.json`, audio-enabled Development package | Both bank-backed tests pass |
| 40 | `Persistence-{Write,Read,Delete}/index.json` | Three fresh processes pass |
| 41 | `Network-{Server,Client,LateClient}/index.json` | Packaged listen host/two packaged clients pass with 75 ms lag and 5% loss |
| 43 | `Network-{Server,Client,LateClient}/index.json` | Editor dedicated server/two packaged clients pass |

Every listed report has zero automation warnings, failures, not-run or in-process
tests. Before the encryption follow-up, editor and package inventories matched
exactly (224 leaf names), checked by
`Scripts/Compare-LimenReports.ps1`. Win64 Development build/cook/stage/archive and
the final Win64 Shipping build succeed. Four runner-negative checks reject bad
IDs, invalid ports, unsupported dedicated topology, and stale reports.

Packaged/rendered execution exposed and led to fixes for an uninitialized storage
slot, missing FMOD runtime during settings application, and unavailable monitor
selection. Rendered fixtures drain render work and collect transient objects
between tests, preventing accumulated GPU-scene test resources from overflowing.
This cleanup is not a production performance benchmark.

Startup logs are not universally warning-free: optional profiler binaries,
legacy project asset references, and the packaged engine's missing HTML report
template still produce diagnostics outside test execution. Exported JSON is the
canonical report. No claim of warning-free authored assets or HTML export is made.
The failed client-as-dedicated attempt is retained as run 42; it is not counted as
passing evidence. See [Coverage.md](Coverage.md) for all 47 module mappings.

The runner also accepts `-Packaged -Editor '<path-to-HollowMile.exe>'`; it omits
the editor-only project argument and selects the cooked entry map. This supports
the same Fast/Persistence/Audio/Server/Client/LateClient selections. It waits for
GUI-subsystem executables before checking exit codes and exported reports.
`-Render` selects a real offscreen renderer instead of NullRHI; passing this run
does not establish pixel correctness or authored UI navigation.

### Remaining requirements and limits

This remains targeted regression/integration coverage, not proof of an
exhaustive audit. Real online authentication, rendered UI/controller input,
subjective audio correctness, and packaged/cooked cross-plugin journeys are
distinct requirements; a headless pass does not stand in for them.
The subsequent byte-preservation fix writes versioned PKCS#7 utility ciphertext
and retains unmarked legacy reads. Trailing zeros now round-trip in new data;
old data's original trailing-zero counts remain ambiguous. Old readers must be
updated before new writers deploy. Encryption remains unauthenticated and must
not be treated as secure transport. See `LimenOnline/Tests.md` for the format and
the targeted 15-test passing report. Run 45 validates all 227 fast tests after
the fix; the packaged/rendered results above predate it and were not rerun here.
Polymorphic serialization retains process-local type IDs rather than defining a
portable save format.

The proposed full suite is **not yet complete**. Disk-write crash atomicity,
portable save compatibility, transactional rollback of partially restored
gameplay, full navigation/latent behavior trees, competitive multiplayer
interactions, representative visual checks,
and long-running stress/performance budgets are not established by these tests.
Live Steam tests requiring accounts are excluded by user instruction. The backend
remains generic: real local-server tests are its integration coverage; downstream
users own any deployed authentication/business-rule acceptance. No credentials or
secrets have been invented. Authenticated encryption remains a separate security
upgrade; existing ciphertext is not silently rewritten.