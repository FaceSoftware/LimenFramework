### Gameplay regression tranche

Seven automation tests added under `Source`, without changing existing tests:

| Test | Coverage and expected pre-fix failure |
| --- | --- |
| `Limen.Objectives.Lifecycle` | Null-controller rejection, controller-only binding, repeated bind, completion, restart rejection. Repeated completion previously invoked its callback twice. |
| `Limen.Objectives.ResetAndReload` | Loaded state/progress, reset, released player references, restart. Reset previously erased authored identity/title/description. |
| `Limen.Puzzles.GraphProgress` | Nested OR/AND graph, normalized progress, solve/unsolve transitions, unchanged-state notification suppression. Cached graph nodes previously inflated progress above one. |
| `Limen.Puzzles.MultipleElementsAndUnusedInputs` | Two elements on one actor, elements outside the output graph, destroyed elements, teardown. Binding previously selected only the first component; progress depended on graph traversal. |
| `Limen.ManagedSpawns.BatchesAndTags` | Default positive minimum, tagged/untagged and inactive spawners, final remainder, unique valid actors, repeated passes, per-request per-spawner caps, disabled maximum. Default positive minimum previously failed validation; disabled maximum could hit an unrelated maximum/minimum assertion. |
| `Limen.ManagedSpawns.EmptyRequests` | Empty/zero requests, null-class and inactive spawner no-ops. Zero requests previously required a spawner. |
| `Limen.Levels.Settings.PathLookup` | Same map asset name in different folders, unknown full path, index boundaries, no asset loading. Lookup previously compared only asset names. |

Tests were authored before the production fixes, with additional spawn-cap assertions added during implementation. **No pre-fix reproduction, compilation, editor launch, or automation execution was performed for this tranche.** Parent owns combined validation. Expected failures above are based on source inspection, not observed test results. Spawn validation failures log errors in editor builds; a pre-fix non-editor run can instead hit existing assertions.

Spawn tests seed the global stream and restore its complete previous state. The level-settings test temporarily replaces the in-memory level list and restores it without saving configuration. Test worlds disable physics/audio/navigation and are destroyed at scope exit.

### Fixes

- Objective completion is idempotent; reset reconstructs authored metadata while clearing saved runtime progress and player references.
- Puzzle binding includes every matching component. Progress counts live active elements, not cached graph-node values. Teardown unbinds element callbacks and clears transient state; recomputation tolerates a missing definition.
- Managed spawns accept positive minima and zero-total no-ops, respect the optional maximum, enforce per-spawner caps across passes, and stop if a full pass makes no progress. Null-class validation messages no longer dereference the class.
- Level lookup compares full soft-object paths rather than asset names.

### Remaining gaps

- No timer-gate ticking/latch/cooldown tests or fixes; the controller currently recomputes only on element changes. Cyclic graphs remain unvalidated and can recurse indefinitely.
- No multiplayer puzzle/objective replication, objective manager/inventory integration, or save-system round-trip tests.
- No actual map travel, packaged-map availability, PIE path normalization, or travel-failure recovery tests.
- Spawn-failure/no-progress handling is source-reviewed only, not fault-injected. Floor snapping and failed spawn with snapping remain untested; `SpawnItem` still calls `SnapToFloor` after a failed spawn and can dereference null. Invalid/abstract classes and negative/zero batch configuration are not covered by the new tests.
- Earlier attribute, ability, and upgrade tests/fixes are preserved and outside this tranche's changes. Reserved `LimenCore` and `LimenSaveSystem` modules are untouched.