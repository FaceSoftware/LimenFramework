### Categories and workload additions

The combined DebugGame build and runtime correctness, performance and 64-round stress baselines passed on server and both clients. Recovery also passed with clean server, original-client and replacement-client reports; the intentionally departed participant is not counted as a passing run. Exact reports are in `../Validation.md`. All new worlds, actors, components and save bytes are transient; no dedicated level, content asset, or on-disk save was added. Existing test names remain stable.

#### Categories and selection

Each registration has exactly one category. Delivered gameplay (`Limen.Tools.*`, `Limen.Weapons.*`, doors, notes, archives, and the new cross-module gameplay scenario) is `ProductFilter`, including self-contained inventory/grid/slot/detection/physics interaction regression tests. `EngineFilter` is reserved for reusable infrastructure rather than these delivered gameplay behaviors. Real multi-process inventory integration is `ProductFilter`; performance and stress registrations use only their respective categories, never an additional Engine/Product category.

| Test/prefix | Category | Scenario |
| --- | --- | --- |
| `Limen.Interaction.Gameplay.InteractInventoryEquipUseSaveRestore` | Product | A possessed pawn targets a native tool through the real interaction component; the gameplay delegate adds it to inventory; slot equip and activation; real `ULimenSaveData`/`FActorSaveData` serialization through `SaveGameToMemory`/`LoadGameFromMemory`; remove/destroy original, reconstruct inventory, restore saved state and deterministic identity, re-equip and use. |
| `LimenPerformance.Interaction.Detection.NearbyActors` | Perf | Real line trace and proximity tick cost with 1/32/128 nearby actors, 256 ticks per detector, with nearest-target and membership assertions. |
| `LimenPerformance.Interaction.Inventory.OperationsByItemCount` | Perf | 16/128/512 items: add, identity lookup, inventory enumeration, drain, exact callback counts and conservation. Spawn cost is outside operation timing. |
| `LimenPerformance.Interaction.Grid.OperationsByItemCount` | Perf | 16/64/256 one-cell items: placement search/add and coordinate extraction, full/empty state and unique identities. |
| `LimenIntegration.Network.Inventory.Server` / `.Client` | Product | Existing real replicated inventories and slots: transfer, remove/re-add, late join, equipment and exact callbacks; optional real disconnect/reconnect gate below. |
| `LimenIntegration.Network.Performance.Inventory.Server` / `.Client` | Perf | Real server + two clients; 16/64/256 item batches; add, transfer/equip, drain/unequip, destroy; both clients acknowledge each settled state. Logs operation-to-two-client-ack time and aggregate connection byte deltas. |
| `LimenIntegration.Network.Stress.Inventory.Server` / `.Client` | Stress | 64 rounds of 8 distinct items; sustained add/transfer/equip/drain/destroy on both clients; duplicate requests rejected, unique identities conserved, exact per-operation callbacks and destroyed replicas checked each round. |

Run local baselines with `LimenPerformance.Interaction.` and the gameplay test with its full name. **Parent orchestration must explicitly select** `LimenIntegration.Network.Performance.Inventory` and `LimenIntegration.Network.Stress.Inventory`; their names intentionally do not fall under the single-process `LimenPerformance.` / `LimenStress.` prefixes or Fast selection. Existing inventory transport names are unchanged.

#### Network prerequisites and arguments

**Running `LimenIntegration.Network.Inventory.Server` or `.Client` alone in
Session Frontend will time out** (`Inventory transport timed out`). Selecting
both in one editor session is also insufficient: these tests require one server
and two separate client processes running together, not just test-name selection.
For the normal scenario, follow the [three-terminal commands and timeout
troubleshooting](../Tests.md). Start the server first, wait for its listening log,
then launch `Client` followed immediately by `LateClient`; do not wait for the
first client to finish. The runner delays the late connection automatically.
The normal correctness scenario has a 100-second watchdog; the longer load and
recovery watchdogs described below do not apply to that default run.

Reuse the parent's existing game network world/launch fixture: one real listen/dedicated server, two real client processes, matching test `.Server`/`.Client` suffixes, IP connection, local sockets permitted, native test types available in the development editor target. No custom level is required or supplied. Load tests wait for two connected player controllers before creating their initial empty handshake snapshot; start both clients normally (not late-join mode). Select just one network scenario per process/world. Allow the 300-second transport watchdog plus process startup time; watchdogs are hang protection, not latency acceptance budgets.

For disconnect/reconnect, select **only** `LimenIntegration.Network.Inventory.Server` or `.Client` in each process, using this sequence:

1. Start the server with `-AdditionalArguments @('-LimenReconnectRecovery', '-LimenDepartForRecovery')`. `LimenDepartForRecovery` is an explicit **server-only** orderly-disconnect opt-in and requires recovery mode; passing it to `.Client` is an error. Start the initial/main `.Client` with `-AdditionalArguments @('-LimenReconnectRecovery')` and no `LimenLateJoin` flag.
2. Watch the live **server log**, not the deferred automation report. At `LIMEN_NETWORK_READY_FOR_LATE_JOIN`, start a second `.Client` with `-AdditionalArguments @('-LimenLateJoin', '-LimenReconnectRecovery')`. Do not launch it as a merely delayed early client: `LimenLateJoin` is mandatory so it asserts the persisted stage-4 snapshot rather than stage 1.
3. At `LIMEN_NETWORK_READY_FOR_DISCONNECT`, **do not force-kill any process**. This marker is emitted only after both real peers' stage-4 acknowledgement RPCs have arrived. The server selects the second/late peer's actual player-controller connection and calls `UNetConnection::Close(ENetCloseResult::Cleanup)`, which sends and flushes a control-channel close notification in the installed engine. `LIMEN_NETWORK_DEPARTING_PEER` records that exact connection. This is orderly server-initiated departure, not a graceful client-quit fixture, and does not rely on the optional `net.EnableGracefulClose` setting or a timed sleep.
4. Wait for live server marker `LIMEN_NETWORK_DISCONNECTED`: the selected connection is actually absent from `ClientConnections`, its peer is retired, and the original peer must still be the sole remaining peer. Only then launch a fresh replacement `.Client` with `-AdditionalArguments @('-LimenLateJoin', '-LimenReconnectRecovery')`. Never pass `LimenDepartForRecovery` to the replacement. Keep the main client running throughout. Once this marker is observed, the orchestrator may stop the **departed late process only** if it is still running; its connection has already been closed, so this is not a killed-live-peer timeout test.
5. Require clean completed reports from **server + main client + replacement client**, using distinct report directories, and preserve their logs plus all gate markers. The server waits for two live acknowledged peers again before mutating state. The replacement must validate persisted inventory/equipment identity and then the original exact callbacks, drain/unequip and destruction assertions through stage 6. No new `DepartingClient` suite or changed runner selection is needed.

The intentionally departed late process is **not** a successful full `.Client` run: it cannot finish stage 6, may log the expected remote-close/network-failure diagnostic, and may have an incomplete, failed or absent automation report. Preserve its log/report if produced, but label it intentional departure and never substitute it for any of the three clean final reports. This fixture does not export a successful partial result before disconnect or suppress warnings globally (or add timeout-warning expectations). Force-killing a connected peer instead tests the engine's roughly 60-second timeout path and is not the documented clean recovery procedure.

All three orchestration gate markers use `UE_LOG` at `Display` for live visibility **and retain `AddInfo`** for the eventual report. On entering stage 4, each recovery client resets its deadline once to 180 seconds; repeated stage-4 ticks cannot extend it. The server likewise resets its recovery gate deadline once to 180 seconds after both stage-4 acknowledgements. Allow the initial 300-second recovery watchdog plus process startup time in the outer runner; watchdogs remain bounded hang protection, not performance budgets.

#### Metrics and limitations

All new timing/traffic values are `AddInfo` baselines, with **no pass/fail performance budgets**. Connection traffic includes actor channels, protocol/ack/RPC overhead and any other activity in the isolated world; it is not an exact item-payload serialization count. Keep hardware, build configuration, tick rate and background network activity with recorded reports. The gameplay scenario explicitly composes the framework APIs: `SaveInventory` is a live-interface enumeration, not a persistence format; class manifest, actor records and saved slot choice are orchestrated by the scenario. Deterministic identity is restored from the actor record metadata because `UniqueName` is not a SaveGame property. No automatic inventory/slot persistence feature is claimed. No UI/render validation is claimed.

Changed code is limited to this plugin's test files: new `Source\LimenTools\Private\Tests\LimenGameplayAssessmentTests.cpp` / `LimenGameplayAssessmentTypes.h`; scaling extensions to detection/grid/inventory boundary tests; transport extensions to `LimenInventoryNetworkTests.cpp`; category-only changes to gameplay tests. Recovery acceptance includes the live-marker/orderly-departure changes.

### Historical focused automation notes

## Scope

The plugin declares six runtime modules: `LimenInteraction` (interaction, inventories and widgets), `LimenTools` (tools and batteries), `LimenWeapons` (weapons and damage), `LimenDoors` (doors, locks and keys), `LimenNotes` (note items), and `LimenArchives` (archive storage and display).

Coverage targets inventory retrieval, authority replication bookkeeping, and grid-cell metadata rather than exhaustive gameplay integration. The DebugGame run in `Saved/Automation/LimenReviewBaseline/index.json` confirms failures in `SpecificItemRemoval`, `CountedRemovalBookkeeping`, and `ChildDefinition`; `MembershipWithoutRegistry` passes with the prior null-registry guard.

The next combined run passed 45/48 tests: the remaining Interaction failure counted a successful re-add's inventory update as a removal update. The test now independently asserts that addition update, retains the four-removal update assertion, and checks the total of five. Final verification builds successfully and passes all 53 framework tests without test warnings or failures; see `Saved/Automation/LimenReviewFinalClean/index.json` and `../Tests.md`.

## Tests and baseline evidence

The focused tests below use `WITH_DEV_AUTOMATION_TESTS` and `EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter`, including self-contained inventory and grid cases, in line with the current assessment policy above.

| Automation name | Coverage and regression evidence |
| --- | --- |
| `Limen.Interaction.Inventory.SpecificItemRemoval` | Two instances of the same class, absent instance, duplicate add, repeated removal, and final empty state. Baseline `ULimenInventoryComponent::GetItem(const FItemScriptInterface&)` delegates to class-based retrieval, which pops a different instance; even an absent instance returns success and removes an existing item. The absent-instance and retained-instance assertions expose this. |
| `Limen.Interaction.Inventory.MembershipWithoutRegistry` | Null item, item whose registry does not exist, and membership after insertion. Original `ContainsItem` dereferences the null result of `FindItemRegistry`; the prior null-registry guard prevents that crash. This test passes in the saved DebugGame baseline, which already includes that guard. |
| `Limen.Interaction.Inventory.CountedRemovalBookkeeping` | Zero/negative counts, partial/exact/oversized requests, multiple concrete class registries, item-event identity, event counts, re-add after draining, and load/empty state. Baseline counted `GetItems` mutates registries but never calls `ItemRemovedInternal`; item/update events stay at zero and `IsEmpty()` remains false after draining. Other retrieval overloads already call the shared bookkeeping path. |
| `Limen.Interaction.Inventory.CountedRemovalBoundaries` | Minimum/maximum signed counts, negative/zero counts, partial requests, exact requests at one registry's size and across all registries, missing/empty registries, per-item event identity, notification counts, and load state. Each count starts from a fresh three-item inventory. |
| `Limen.Interaction.Inventory.AuthorityReplicationLifecycle` | Registers and initializes an actor-owned component with a reflected starting-item configuration, then inspects the reflected fast-array registry. Checks one entry per starting/runtime item, duplicate rejection, exact-instance removal identity, repeated-removal silence, counted drain, re-add, and class-based removal. Inspection found both `ItemAddedInternal` and the base `ItemAdded` hook calling `ReplicateAddItem`, producing two entries per insertion and stale entries after removal. Replication now stays in the internal bookkeeping path, matching removal; the base hook is empty. This regression passes after the fix; no executed pre-fix failure is claimed for it. |
| `Limen.Interaction.GridInventory.ChildDefinition` | Parent/child relationships, shared definition identity, stack policy/limit, rotated size, class, rotation, children, and occupancy. Baseline `FGridInventoryCell::GetDefinition()` always returns its local definition, unlike the other metadata accessors. Child definition identity, stack policy and stack-limit assertions fail (default limit 2 instead of 7). Widgets and stacking checks consume this accessor. |

Inventory tests live in `Source/LimenTools/Private/Tests/LimenInventoryTests.cpp` so they can use the existing concrete `ALimenTool` and `ALimenBattery` actors without new reflected test classes or module dependencies. They spawn an isolated, non-playing world; retrieval tests keep the inventory component ownerless, while the authority test registers an actor-owned component and initializes it exactly once before exercising starting items and runtime mutations. Grid tests live in `Source/LimenInteraction/Private/Tests/LimenGridInventoryCellTests.cpp` alongside the non-exported cell implementation.

The saved baseline records child-definition identity/policy/limit failures, absent-instance removal and retained-instance failures, and missing counted-removal notifications/load updates. Run the fixed suite with the automation prefix `Limen.Interaction.` after the parent's editor build. The latest instance-removal test additionally checks null/absent/repeated no-op notification behavior and the identity of the emitted removal event; counted removal checks exact-count notifications and empty-request silence.

## Limitations

These are historical limitations of the original focused suite, not a description of the current full plugin suite. The authority bookkeeping test itself is not network proof; the dedicated transport tests and new assessment scenarios above provide separate coverage. UI/rendered validation and automatic inventory/slot persistence remain outside the new scenarios.