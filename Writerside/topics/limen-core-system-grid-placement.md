# Grid & Placement

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenGridSpawner`, `ULimenSnapAnchorComponent` |
 **Dependencies** | `LimenCore`, `Engine` |

## Overview & Problem Solved

Three building blocks for placing things:

* `TGridArray` converts between 2D cell coordinates and row-major indices.
* `ULimenGridSpawner` lays out a rectangle of child actors, for boards and tile-based levels.
* `ULimenSnapAnchorComponent` and `ULimenAnchorPointComponent` move an actor so that a chosen point on it lines up with a point on another actor, and optionally attach it. Use them for sockets defined by components rather than mesh sockets.

The spawner does not use `TGridArray`, and the anchor components do not depend on the spawner.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `TGridArray` | Header-only template for coordinate and index conversion over a flat array. |
 `ULimenGridSpawner` | Scene component that creates one `UChildActorComponent` per cell. |
 `ULimenSnapAnchorComponent` | Arrow component on the actor being placed. Holds at most one current anchor. |
 `ULimenAnchorPointComponent` | Arrow component on the host actor. Tracks any number of anchored snap components. Declared in the same header. |
 `FActorAchored` | Dynamic multicast delegate without parameters (`OnAnchored`). |
 `FActorAchoredWithActorPtr` | Dynamic multicast delegate carrying the `ULimenSnapAnchorComponent*` (`OnNewAnchoredActor`, `OnActorAnchorRemoved`). |

### Grid array

`Reserve(FIntVector2)` asserts that both sizes are non-negative and that their product fits in `int32`, then resizes the storage. `CoordinateToIndex` returns `Y * Size.X + X` and asserts on out-of-range coordinates. `IndexToCoordinate` asserts on an invalid index.

<warning>
<p><code>TGridArray</code> has no public or protected way to read or write elements, or to query its size. In its current form it is only an index converter.</p>
</warning>

## Lifecycle & Data Flow

1. **Initialization:**
   * Grid spawner defaults: `GridX = 3`, `GridY = 3`, `GridNodeOffset = (10, 10)`, no node class, no ticking. `BeginPlay` always calls `CreateGrid`.
   * Snap component defaults: `TargetAnchorId = NAME_None`, `bAttach = true`, movable. Anchor point default: `AnchorId = NAME_None`, movable.
2. **Runtime Execution:**
   * `CreateGrid` returns if `CanCreateGrid` fails: it needs a non-abstract `GridNodeActorClass`, `GridX` and `GridY` of at least 3, a product within `int32`, an owner, a world and a non-CDO component. It then destroys old nodes and creates new ones, Y in the outer loop. Each node is a transient instance component attached to the spawner at `(X * GridNodeOffset.X, Y * GridNodeOffset.Y, 0)`. `GridCreated` is called last.
   * `GetNodeByCoordinate` returns `nullptr` out of range. `GetNodeActorByCoordinate` creates the child actor if the node has none.
   * `AnchorTo` ignores invalid targets, targets on the same owner or in another world, and the current anchor. Otherwise it removes the current anchor (detaching), calls `Anchor` on the target and, on success, broadcasts `OnAnchored`.
   * `Anchor` computes the snap component's transform relative to its actor, sets the actor transform so the two arrow components coincide, optionally attaches the actor to the anchor point with `KeepWorldTransform`, records both sides, broadcasts `OnNewAnchoredActor` and logs to `LogLimen`.
   * `AnchorToActor` calls `AnchorTo` for every anchor point on the target whose id matches. With duplicate ids, the last one wins. With no match, nothing happens.
   * `RemoveAnchor` removes the record, clears the snap component's current anchor, detaches its actor if requested and broadcasts `OnActorAnchorRemoved`.
3. **Teardown:**
   * `OnComponentDestroyed` on the spawner destroys all nodes.
   * Destroying a snap component removes its anchor without detaching the actor. Destroying an anchor point removes every anchored component, detaching them unless the whole hierarchy is being destroyed.

## Decoupling & Extension Points

* Spawner: `CanCreateGrid` and `GridCreated` are virtual. `GridCreated` is C++ only, despite the header describing it as a Blueprint event. `GetNodes`, `GetNodeAt`, `GetNodeByCoordinate` and `GetNodeActorByCoordinate` are **protected**, so you must subclass to read the grid. `CreateGrid` is Blueprint callable and callable in the editor.
* Anchors: `AnchorTo`, `AnchorToActor`, `RemoveCurrentAnchor`, `GetTargetAnchorId`, `Anchor` and `RemoveAnchor` are virtual, so a subclass can add rules such as occupancy limits. `GetAnchorByTargetId` finds a snap component on an actor by its `TargetAnchorId`.

## Limitations & Edge Cases

* **Snapping overwrites actor scale.** The final transform is built from the anchor point's world transform and the inverse of the snap component's relative transform. The actor's original scale is not kept, and a scaled host changes the snapped actor's size.
* The actor is teleported without a sweep. A non-movable root cannot be moved, yet the anchor is still recorded.
* Detaching uses `DetachFromActor`, which removes any current parent, even if anchoring did not attach the actor (`bAttachToAnchor = false`).
* Anchor points have no capacity limit.
* Several snap components on one actor share its transform. Anchoring one can leave another recorded but misaligned.
* Calling `Anchor` directly skips `OnAnchored`.
* Removing the anchor inside an `OnNewAnchoredActor` handler leaves `AnchorTo` to set the current anchor again, so the two sides disagree until `RemoveCurrentAnchor` is called.
* `GridNodeOffset` is the cell spacing. The 10 cm default makes most actors overlap.
* `ClampMin="3"` applies to the editor UI; `CanCreateGrid` enforces the minimum at runtime.
* `OnComponentCreated` only calls `Super`, although the header says it rebuilds the grid.
* Node references are weak, and `GetNodes` can contain `nullptr`. Node names get a uniqueness suffix, so do not look them up by name.
* Nothing replicates. `CreateGrid` runs wherever `BeginPlay` runs. <!-- TODO: verify child actor spawning for replicated node classes on clients. -->
* `TGridArray` is not reflected, so `UObject` pointers stored in it would not be tracked by the garbage collector. Resizing keeps flat order, not 2D positions. It is declared as a `LIMENCORE_API` template; the only usage found is inside `LimenCore` tests. <!-- TODO: verify that TGridArray links from another module in modular builds. -->
* All components must be used on the game thread.

## Related

* [Quick Start: Grid & Placement](limen-core-quickstart-grid-placement.md)
* [Module Overview](limen-core-module-overview.md)
