### Scope and interpretation

This ledger maps all **47 runtime modules** in the six requested plugins. It
records implemented test areas and explicit gaps, not exhaustive public-method
coverage. Sources live in each module's `Private/Tests` (thread-pool specs use
`Private/AutomationTests`). Exact registered names and results are in the JSON
reports linked from [Tests.md](Tests.md).

The latest headless editor run passes **227 fast tests**, including three added
encryption regressions (run 45 in [Tests.md](Tests.md)). The preceding rendered
editor/cooked Development baseline contains 224 fast tests plus 7 integration
definitions. Those packaged/rendered binaries predate the encryption fix.
Shipping compiles but does not run development automation.
Native fixtures, actual network connections and actual FMOD playback are
distinguished below; a native widget fixture is not a rendered UI acceptance test.

### Limen

| Module | Automated focus | Not established |
| --- | --- | --- |
| `Limen` | Game-instance world/type/identity lookup and absent-context safety | Full project instance shutdown/travel journey |
| `LimenAI` | Exposure validity/lifetime, actor-location service, BT missing controller/pawn/blackboard/target/navigation | Successful navigation, latent aborts, ray-traced stimulus delivery |
| `LimenAudioSettings` | Missing runtime, volume/defaults/mute/SoundClass, dynamic range | Subjective dynamic-range/volume correctness |
| `LimenGameSaves` | Handler/object records, corrupt data, failed writes/recovery, async overlap/teardown, disk and cross-process persistence | Crash-atomic disk replacement and complete gameplay rollback |
| `LimenGameSettings` | Culture defaults and invalid choices | Localization of all authored content |
| `LimenGraphicSettings` | Resolution parsing/confirmation and missing/stale monitor/default lifecycle; rendered startup | Every hardware-dependent graphics setting and physical multi-monitor movement |
| `LimenKeyBindSettings` | Key serialization, context lookup/specificity, replacement identity/rejection | Live keyboard/gamepad rebinding UX and multiple local players |

### LimenCore

| Module | Automated focus | Not established |
| --- | --- | --- |
| `LimenAbilitySystem` | Attributes and active ability activation, cooldown, cancellation, teardown/reinitialization | Network authority and full behavior-tree integration |
| `LimenCinematics` | Input/view restoration and cancellation, missing sequences, queued stop/teardown | Rendered blending, authored sequence and Blueprint behaviors |
| `LimenCore` | Math/geometry, strings/decimal/grids, world traces, serialization, timers, async input, concurrent arrays/type IDs, commands, grid-spawner and anchors | Portable polymorphic format, full viewport routing and GPU/PSO workload acceptance |
| `LimenCredits` | Configuration-only credit definitions; compiled/cooked/reflected with the module | No dedicated test for trivial config-data access; authored credit presentation unvalidated |
| `LimenGameFramework` | Player registry/cache, duplicate/null/removal, pawn delegate lifecycle | Real lobby/player travel and disconnect ownership |
| `LimenGameMap` | Minimap capture configuration, attachment, projection, target, cleanup/reinitialization | Material parameter pixel output and coordinate presentation |
| `LimenGlobalRandomStream` | Seeded reference/range/replay, empty and filtered batches, bounded unsatisfiable predicates | Cross-version RNG compatibility guarantee |
| `LimenHints` | Show/hide/enable/dismissal counts, widget lifetime, missing context | Authored hint animations/layout |
| `LimenLevelTransitions` | Zero/multiple/late actor/component initializers, single completion, repeated selection, backend/movie cleanup | Actual travel/movie playback/PSO progress and loading animation |
| `LimenLevels` | Full-path identity, same-name maps, index boundaries | Actual streaming/load failure and PIE normalization |
| `LimenLocomotion` | Unordered speed interpolation, tick interval, missing perception/movement | Complete locomotion/movement-mode replication and audible steps |
| `LimenManagedSpawns` | Deterministic batches/tags, zero requests, caps, failed spawn and floor-snap safety | Spawn-failure injection beyond abstract classes and real floor/navigation placement |
| `LimenMirrors` | Headless/camera lifecycle, clip plane, reflection transform, FOV, capture teardown | Reflected pixels and representative visual quality |
| `LimenModals` | Native parameters/results and invalid-context async lifecycle | Successful viewport-backed async flow, focus/controller navigation |
| `LimenModularPuzzles` | Graph progress, multiple same-actor elements, unused inputs and teardown | Timer gates/cycles and real multiplayer puzzle state |
| `LimenModularSettings` | Selection/value pending/applied state, ranges/precision/defaults, registration/reset | Every concrete setting's real engine/device side effects |
| `LimenNotifications` | FIFO, duplicate/timing/custom duration, zero-duration recovery, teardown ownership | Authored widget queue presentation/animations |
| `LimenObjectives` | Initialization, idempotent completion, reset/reload metadata | Full objective-manager/save/prerequisite journey |
| `LimenSaveSystem` | State/failure propagation, async overlap/teardown, malformed archives; integrated persistence | Filesystem crash/power-loss and portable version migrations |
| `LimenSocialLinkIntegration` | Match/missing-ID/output preservation and enumeration | OS/browser launch and platform restrictions; tests do not open external URLs |
| `LimenStorage` | Registration/filtering, absent/corrupt/dynamic records, default slot/dependency lifecycle and real disk reload | Arbitrary nonempty corrupt payload fuzzing and transactional gameplay restoration |
| `LimenSubtitles` | Player finish/stop, delayed cancellation, concurrent/synchronous completion, missing rows, speakers | Rendered/localized dialogue and audible playback |
| `LimenThreadPool` | Real concurrent workers/reslicing, game-thread completion/release, cooperative teardown, recreation and prime workload | Noncooperative job cancellation, thread-creation fault injection and race sanitizers |
| `LimenTriggers` | Bound collision delegates, teardown and absent HUD | Physical overlap/hit simulation for every authored trigger |
| `LimenUpgrades` | Credits transactions, multiplier history, purchases/limits, shop generation/reroll | Full persisted multiplayer economy and authored shop UI |
| `LimenWidgets` | Native child visibility callbacks, unconstructed removal, HUD possession cleanup, unbuilt keypad safety | Built keypad input, drag/drop, animations, keyboard/gamepad focus/navigation |

### LimenInteraction

| Module | Automated focus | Not established |
| --- | --- | --- |
| `LimenArchives` | Idempotent registration/subscriptions, read save records, text/missing context | Successful archive actor pickup plus restart/UI journey |
| `LimenDoors` | Open/close/lock keywords/events and missing/wrong/matching keys | Animated obstruction and competing network players |
| `LimenInteraction` | Inventory identities/inheritance/stack conservation/restore/capacity, grid/slot lifecycle; real line/proximity/physics detection and grab/session teardown | Proxy-clone allocation failure, sustained solver stress and all controller targeting modes |
| `LimenNotes` | Missing class/default text and actor isolation | Authored note collection/presentation and persistence |
| `LimenTools` | Flashlight startup/activation/idempotence/teardown and battery drain/recharge boundaries | Rendered lighting, collision delivery and network activation |
| `LimenWeapons` | Processed/persistent/reentrant damage, weak receivers, ammo bounds, finite reload/cancellation, semi-auto, projectile timers and real trace damage without AI | Real weapon RPC transport, recoil/VFX pixels, sustained fire and adversarial requests |

The separate-process inventory/equipment scenario validates exact identities,
conservation and callback counts, dynamic slots, removal/re-add, occupied late-join
snapshots and actor cleanup. It runs with two actual clients, not fabricated roles.
Other multiplayer behaviors in this ledger are **not** implied by that result.

### LimenOnline

| Module | Automated focus | Not established |
| --- | --- | --- |
| `LimenBackend` | Actual ephemeral loopback HTTP verbs, UTF-8/body/headers, status/errors/timeouts and callback teardown | Authenticated deployed-service contract and TLS/service outages |
| `LimenOnlineChat` | Local message/delegate behavior | Real chat transport, authorization and abuse policy |
| `LimenOnlineManager` | Offline lifecycle/conversions, invalid avatar inputs, stale/duplicate/unrelated callbacks and receiver GC | Real Steam authentication/lobbies/invites/ownership/avatars/travel |
| `LimenOnline` | Formatting; versioned PKCS#7 binary/all-zero round trips, padding validation, legacy reads and re-encryption | Authenticated encryption; original trailing-zero counts cannot be recovered from legacy ciphertext |

### LimenProceduralGeneration and LimenFMOD

| Module | Automated focus | Not established |
| --- | --- | --- |
| `LimenProceduralGeneration` | Empty umbrella startup/shutdown through build/module load | No standalone behavior beyond the two functional modules below |
| `ProceduralMaps` | State/failure/overlap/stale completion, notifications/managers; real workers, cancellation/join, delegate/parameter/result lifetime and seeded sync/threaded equivalence | Concrete game-algorithm topology/navigation, noncooperative workers and extensive multiseed stress |
| `ProceduralMesh` | Boundary origin/placement and shrinking/growing/empty regeneration/indices | All rotated/scaled/asymmetric geometry and cooked navigation/collision journeys |
| `LimenFMOD` | Headless lifecycle/footsteps/volumes plus real native bank-backed event playback/timeline, parameter round-trip, stop/restart and instance cleanup | Subjective audibility, spatial mix and high-emitter performance budgets |

### Acceptance work still required

- Live Steam tests requiring actual accounts are excluded by user instruction.
  Generic backend coverage uses the real local HTTP server; deployed-service
  acceptance belongs to downstream implementations if needed.
- New utility ciphertext uses versioned PKCS#7 padding and preserves trailing
  zeros; unmarked legacy reads retain zero trimming. Old readers need updating
  before new writers deploy. Legacy original lengths remain unrecoverable, and
  the unauthenticated utility is not secure transport.
- Pixel/UX assertions, physical multi-monitor movement, navigation/travel through
  authored levels, complete save/restart gameplay restoration, competitive
  multiplayer, crash recovery and long-running performance budgets remain open.
- Only Win64 was built/run. Rendered smoke tests do not replace target-platform
  acceptance. Dedicated transport used an editor server, not a cooked Server target.

Therefore this is a substantial implemented and validated suite, **not completion
of every acceptance item in the original full-suite proposal**.