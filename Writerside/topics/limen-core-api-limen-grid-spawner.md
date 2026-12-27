# ULimenGridSpawner

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Components/LimenGridSpawner.h"` |
| **Inherits** | `USceneComponent` |
| **Reflection** | `UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))` |

## Purpose & Role

This scene component constructs a two-dimensional array of `UChildActorComponent` instances beneath its owner, with each child actor instantiated from a configured class. It provides protected grid lookup hooks for specialized grid components. It does not automatically rebuild after editor property changes: `OnComponentCreated` only calls the superclass.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `GridX` | `int32` | `3` | `EditAnywhere, BlueprintReadOnly, ClampMin=3` | Number of columns along X. |
| `GridY` | `int32` | `3` | `EditAnywhere, BlueprintReadOnly, ClampMin=3` | Number of rows along Y. |
| `GridNodeActorClass` | `TSubclassOf<AActor>` | Null | `EditAnywhere, BlueprintReadOnly` | Concrete child-actor class used for each cell. |
| `GridNodeOffset` | `FVector2D` | `(10,10)` | `EditAnywhere, BlueprintReadOnly` | Spacing multiplier in world units between X/Y nodes. |

Private `GridNodes` stores weak component references and is not exposed as a property.

## Functions

### `ULimenGridSpawner`
```cpp
ULimenGridSpawner();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Disables ticking and initializes a 3×3 grid with `(10,10)` spacing.

### `OnComponentCreated`
```cpp
virtual void OnComponentCreated() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the superclass only; it does not rebuild the grid despite the header comment.

### `OnComponentDestroyed`
```cpp
virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;
```
* **Specifiers:** C++ override.
* **Parameters:** Hierarchy destruction flag forwarded to superclass.
* **Returns:** None.
* **Behavior:** Cleans up generated child actor components before the base callback.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base then attempts `CreateGrid`.

### `CanCreateGrid`
```cpp
virtual bool CanCreateGrid() const;
```
* **Specifiers:** Public C++ virtual.
* **Parameters:** None.
* **Returns:** True only with concrete actor class, both dimensions at least 3, product fitting `int32`, valid owner/world, and non-CDO component.
* **Behavior:** Checks configuration/context without spawning.

### `CreateGrid`
```cpp
UFUNCTION(BlueprintCallable, CallInEditor)
void CreateGrid();
```
* **Specifiers:** `BlueprintCallable`, `CallInEditor`.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Returns if `CanCreateGrid` fails; otherwise removes existing nodes, iterates Y rows then X columns, creates/registers a child-actor component per cell, attaches it to this scene component, sets location to `(X*offset.X, Y*offset.Y, 0)`, and assigns the configured class. Calls `GridCreated` with the resulting node list.

### Grid accessors
```cpp
TArray<UChildActorComponent*> GetNodes() const;
UChildActorComponent* GetNodeAt(int32 Index) const;
UChildActorComponent* GetNodeByCoordinate(const FIntVector2& Coordinates) const;
AActor* GetNodeActorByCoordinate(const FIntVector2& Coordinates) const;
```
* **Specifiers:** Protected C++ methods.
* **Parameters:** Flat index or X/Y coordinate; coordinate Z is ignored.
* **Returns:** Raw component pointers or child actor, with `nullptr` for invalid coordinate/index/expired weak component.
* **Behavior:** `GetNodes` promotes weak references into a result array (including null results); `GetNodeAt` bounds-checks; coordinate lookup uses row-major `X + Y*GridX`; actor lookup explicitly creates a missing child actor before returning it.

### `GridCreated`
```cpp
virtual void GridCreated(const TArray<UChildActorComponent*>& InGridNode);
```
* **Specifiers:** Protected C++ virtual extension point.
* **Parameters:** Spawned node component list.
* **Returns:** None.
* **Behavior:** Base implementation is empty; override to configure grid nodes after creation.

### `CleanupGrid`
```cpp
void CleanupGrid();
```
* **Specifiers:** Private C++ helper.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Unregisters and destroys each still-valid node component, removes it from root, marks it garbage, resets weak references, and empties the array.

## Lifecycle & Usage Notes

Grid creation occurs in `BeginPlay` and may also be invoked from Blueprint/editor. Use a valid concrete child-actor class and dimensions of at least 3. `GetNodeActorByCoordinate` can lazily instantiate a child actor after the component grid exists. On destruction all generated nodes are explicitly cleaned up.

## Related
* [Grid Placement](limen-core-system-grid-placement.md)
* [Quick Start](limen-core-quickstart-grid-placement.md)