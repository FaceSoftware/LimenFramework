### Categories and selection

Each registration has exactly one filter. Existing test symbols, display names and signatures are unchanged.

| Suite | Filter | Coverage |
| --- | --- | --- |
| `Limen.ProceduralGeneration.Maps.*` | `ProductFilter` | Delivered collection/lifecycle behavior, notifications, failed operations/retries, stale results, teardown, transient-content acceptance |
| `Limen.ProceduralGeneration.Mesh.Regeneration` | `ProductFilter` | Delivered replacement/regeneration behavior |
| `Limen.ProceduralGeneration.Algorithm.*` | `EngineFilter` | Low-level worker/delegate ownership, cancellation, GC, request validation, synthetic seeded payload consistency |
| `Limen.ProceduralGeneration.Mesh.BoundaryGrid`, `InvalidGeometry` | `EngineFilter` | Geometry calculations and invalid-input guards |
| `LimenPerformance.ProceduralGeneration.*` | `PerfFilter` | Baseline-only generation/build/blocking-time and allocation measurements |
| `LimenStress.ProceduralGeneration.*` | `StressFilter` | Repeated lifecycle/resource recovery |

The performance and stress names deliberately do **not** start with `Limen.` and must not be added to the parent Core runner's Fast selection. No runner files outside this plugin were changed. Keep Fast restricted to its existing `Limen.` selection; select the two expensive prefixes explicitly in separate runs. Filters are not combined with `ProductFilter` or `EngineFilter` on expensive tests.

Dependency-requiring project-authored-map acceptance would belong under `LimenIntegration.*` with only `ProductFilter`. No such dependency is required or claimed here: the user selected transient fixtures, not a dedicated test level. Real external endpoint validation is excluded.

### Transient full-path acceptance

`Limen.ProceduralGeneration.Maps.TransientContentGenerateBuildUnload` creates a transient game world, settings data asset and concrete builder. Its collection contains a soft reference to the in-memory settings. The public `LoadMap` resolves those settings, instantiates their configured generator and runs it on an actual worker. Public `BuildMap` creates the real map manager and invokes the concrete builder, which spawns room actors with registered procedural mesh components. Those components run `ULimenMeshInstanceBuilder::StartSpawningInstances`; completion is not injected and no private map-instance state is seeded.

The fixture authors four seeded room placements with three-cell cubic shells using the same stock `/Engine/BasicShapes/Cube.Cube` dependency as the existing mesh tests. Settings, generated map data, room actors and components are transient; the engine mesh is shared read-only content. No project asset, saved fixture, user-selected map or network endpoint is needed. A concrete fixture subclass is necessary because the framework provides abstract generation/build/destroy hooks, not a production room-layout implementation. This tests that extension contract and the actual framework/mesh path, not game-specific layout rules.

Assertions cover actor ownership and seeded world locations, selected mesh identity, registered components, every shell instance's world-space location, exact actor/instance counts, manager creation, ordered notifications, destroy-before-unload semantics, empty public registries, and GC reclamation of generated maps, algorithms, managers, actors and components. `TransientContentMissingMeshAndRetry` covers a real missing-content build failure, manager cleanup, restoring content and rebuilding successfully.

### Performance baselines

New tests:

- `LimenPerformance.ProceduralGeneration.Maps.TransientContentScaling`: seeds `12345`, `54321`, `104729`; `(rooms, shell side)` grows through `(1,3)`, `(8,6)`, `(32,12)`. Exercises real generation, registered content build, destroy and unload; validates the resulting content at each size.
- `LimenPerformance.ProceduralGeneration.Mesh.FixedSeedScaling`: the same seeds author reproducible origins; shell sides `4`, `16`, `32`. Measures point generation, registered component build submission and clearing, with exact content checks. Random-offset mode is intentionally disabled: it depends on a global subsystem rather than the fixture's local seed.
- `LimenPerformance.ProceduralGeneration.Algorithm.FixedSeedScaling`: the same seeds with `256`, `4096`, `65536` samples, comparing synchronous and threaded payloads. This is explicitly a synthetic framework baseline, not a substitute for the full-content test.

All measurements are emitted through `AddInfo`. Reported timings distinguish game-thread dispatch, intentional worker-join blocking, completion draining, synchronous generation, worker generation, build submission, destroy, unload and clear as applicable. They measure observed blocking in these calls; **they do not measure natural frame hitches or completed GPU work**. Task-graph draining can include unrelated work. Worker generation excludes the cancellation gate and is read only after joining.

Allocation metrics include actual retained array allocation bytes, component exclusive resource-size estimates, allocator-provided named counters before/after, and process physical-memory snapshots. Map/algorithm samples collect prior garbage outside measurement windows; the mesh baseline deliberately reuses its component across sizes. Global counters can include unrelated engine activity and caching; net deltas are not total allocation counts, operation-local peaks, or a leak oracle. An allocator without counters is reported as unavailable. Baselines include first-use effects; retain the engine/build configuration, allocator, hardware, RHI and full logs when comparing runs. Use Unreal Insights memory/frame tracing separately if operation-scoped allocation counts/peaks or frame-hitch attribution are needed.

**Budget unconfigured.** No approved latency, memory, allocation or hitch thresholds exist. Metrics do not fail tests against invented limits; functional correctness still fails normally. Workload sizes and seeds are reproducible inputs, not performance budgets.

### Stress and resource recovery

- `LimenStress.ProceduralGeneration.Maps.TransientContentLifecycle`: `64` seeds (`1009 + cycle * 7919`), each with full generate/build/content validation/destroy/unload, then another built map alongside a pending generation terminated by destroying the builder. Alternates an active cooperative worker and a completed worker whose completion is still queued. Asserts actual `EndPlay` joins/releases workers, destroys remaining built content, suppresses stale load notifications/state, and releases settings, data, managers, actors, components and shared worker state after GC.
- `LimenStress.ProceduralGeneration.Algorithm.RepeatedGenerateCancelDestroy`: the same `64` seeds and `256` workers total. Reuses each algorithm across queued supersession, successful replacement, active public cancellation, and active destruction. Checks seeded payloads, exactly-once replacement, no stale callbacks, cancellation observation, released handles and GC/state recovery.
- `LimenStress.ProceduralGeneration.Mesh.RepeatedBuildDestroy`: the same `64` seeds select sides `2..12`; registered components repeatedly replace content, regenerate empty, recover to a usable build, unregister and destroy. GC must reclaim component and actor slots.

GC checks use thread-safe weak-object validity to check slot reclamation rather than merely observing pending-destroy flags. Shared-state expiry also verifies the fixture releases its pooled-event owners. Allocator/process recovery snapshots are informational: engine pools and rendering caches need not return pages to the OS. GPU resource reclamation is not asserted. Five-second event waits/gates are deadlock watchdogs, **not latency budgets**; hitting a watchdog fails the relevant functional check. Test-owned workers are always cancelled/joined during fixture teardown.

### Parent runner handoff and prerequisites

- Build the project's normal development automation target with `WITH_DEV_AUTOMATION_TESTS`, then run through the parent Core runner. The modules require the framework dependencies already in their build rules; `ProceduralMaps` now privately depends on `ProceduralMesh` for the real content fixture.
- A running engine/game thread and stock engine cube content are required. No editor-only map loading or external endpoints are used. Registered meshes require a supported engine world/render environment; GPU timing is not claimed (a headless/null-RHI run validates CPU behavior only).
- First run `Limen.ProceduralGeneration.` for functional coverage. Separately run `LimenPerformance.ProceduralGeneration.` and `LimenStress.ProceduralGeneration.` outside Fast, retaining `AddInfo` output. Do not build/run Unreal concurrently with another runner.
- Combined DebugGame compilation and Fast, Performance and Stress execution passed; see `../Validation.md` for reports. Baseline measurements are in each report's test entries and are not calibrated performance limits.