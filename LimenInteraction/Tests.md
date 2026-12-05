# LimenInteraction focused automation

## Scope

The plugin declares six runtime modules: `LimenInteraction` (interaction, inventories and widgets), `LimenTools` (tools and batteries), `LimenWeapons` (weapons and damage), `LimenDoors` (doors, locks and keys), `LimenNotes` (note items), and `LimenArchives` (archive storage and display).

Coverage targets inventory retrieval, authority replication bookkeeping, and grid-cell metadata rather than exhaustive gameplay integration. The DebugGame run in `Saved/Automation/LimenReviewBaseline/index.json` confirms failures in `SpecificItemRemoval`, `CountedRemovalBookkeeping`, and `ChildDefinition`; `MembershipWithoutRegistry` passes with the prior null-registry guard.

The next combined run passed 45/48 tests: the remaining Interaction failure counted a successful re-add's inventory update as a removal update. The test now independently asserts that addition update, retains the four-removal update assertion, and checks the total of five. Final verification builds successfully and passes all 53 framework tests without test warnings or failures; see `Saved/Automation/LimenReviewFinalClean/index.json` and `../Tests.md`.

## Tests and baseline evidence

All tests use `WITH_DEV_AUTOMATION_TESTS` and `EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter`.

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

The authority test checks server-side fast-array contents, not network transport. Multiplayer fast-array synchronization, prediction, quantity-driven spawning, capacity limits, inheritance-sensitive registry lookup, inventory persistence, slot/grid placement, UI, traces/physics, doors, archives, notes, tools' activation lifecycle, and weapons/damage are not covered by this focused suite.