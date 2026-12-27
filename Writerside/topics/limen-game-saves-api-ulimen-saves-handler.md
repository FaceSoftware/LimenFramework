# ULimenSavesHandler

 | |
 :--- | :--- |
 **Module** | `LimenGameSaves` |
 **Header** | `#include "SavesHandlers/LimenSavesHandler.h"` |
 **Inherits** | `UObject`, `ILimenSaveObjectInterface` |
 **Reflection** | `UCLASS(Abstract)` |

## Purpose & Role

`ULimenSavesHandler` is the abstract UObject base class for project-defined contributors to the game-save payload. The subsystem creates an instance of each configured concrete handler, assigns a world context, wraps the object in an `FObjectSaveData` record when saving, and reconstructs an object from a saved record when loading. Derive a handler to provide the `SaveGame` properties or other behavior your project needs; handler instances are temporary and should not be treated as persistent gameplay objects.

The base class implements the save-object interface's eligibility and lifecycle callbacks with permissive/no-op defaults. Its implementation does not itself search the world for interface-bearing actors or collect actor records; the duplicate-ID helper operates only on the `FActorSaveData` array supplied to it. `GetWorld()` exposes the context set by `SaveDataFrom` or `LoadDataTo` for UObject world access.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `WorldContext` | `TWeakObjectPtr<UWorld>` | Unset/invalid | Private C++ member | Non-owning reference to the world most recently passed to `SaveDataFrom` or `LoadDataTo`. It is not a `UPROPERTY`; the handler does not keep the world alive. |

## Functions

### `DoesListContainDuplicatedDeterministicIds`
```cpp
bool DoesListContainDuplicatedDeterministicIds(TArray<FActorSaveData>& InData) const;
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `InData` — Actor save records whose deterministic IDs are checked. The array is not modified.
* **Returns:** `true` as soon as a non-`NAME_None` ID repeats; otherwise `false`.
* **Behavior:** Tracks seen IDs in a set. Records with `NAME_None` produce a warning containing the actor name and are skipped, so missing IDs are not treated as duplicates. The first repeated non-empty ID is logged as an error and terminates the scan.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Allows the handler to participate in save processing by default.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `true`.
* **Behavior:** Allows the handler to participate in load processing by default.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty base hook invoked before data is saved; subclasses may override it.

### `PostDataSaved`
```cpp
virtual void PostDataSaved() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty base hook invoked after data is saved; subclasses may override it.

### `PreDataLoaded`
```cpp
virtual void PreDataLoaded() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty base hook invoked before data is loaded; subclasses may override it.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty base hook invoked after data is loaded; subclasses may override it.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** `C++ only`
* **Parameters:** None.
* **Returns:** `NAME_None` in the base implementation.
* **Behavior:** Provides the save-object interface's identifier. The base value is empty; override it when a stable non-empty identifier is required.

### `SaveDataFrom`
```cpp
virtual bool SaveDataFrom(UWorld* World);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `World` — World to assign as this handler's save context; may be null, in which case the stored weak pointer is invalid.
* **Returns:** Whether the stored world context is valid after assignment.
* **Behavior:** Replaces `WorldContext` with the supplied world. It does not collect data in the base implementation.

### `LoadDataTo`
```cpp
virtual bool LoadDataTo(UWorld* World);
```
* **Specifiers:** `C++ only`
* **Parameters:**
  * `World` — World to assign as this handler's load context; may be null, in which case the stored weak pointer is invalid.
* **Returns:** Whether the stored world context is valid after assignment.
* **Behavior:** Replaces `WorldContext` with the supplied world. It does not apply data in the base implementation.

### `GetWorld`
```cpp
virtual UWorld* GetWorld() const override final;
```
* **Specifiers:** `C++ only`; `final` prevents a derived override.
* **Parameters:** None.
* **Returns:** The currently assigned world, or `nullptr` if the weak pointer is invalid.
* **Behavior:** Calls `ensureMsgf` if context was not initialized by `SaveDataFrom` or `LoadDataTo`, then returns the weak pointer's object.

## Lifecycle & Usage Notes

The subsystem instantiates the configured class with itself as the UObject outer. On save, it calls `SaveDataFrom(World.Get())`, creates an `FObjectSaveData` from the handler, and then calls `ConditionalBeginDestroy()` on the temporary instance. On load, it creates a handler from the class stored in the save record, applies record data, calls `LoadDataTo(World.Get())`, and destroys the temporary instance. `World` is the world selected by the request: the explicit world when non-null, otherwise the subsystem's world.

Override the interface hooks or implement additional `UPROPERTY(SaveGame)` state in a concrete subclass. Do not rely on the base class to enumerate actors: its only data-management implementation is world-context assignment and the explicit duplicate-ID utility.

## Related
* [Save Handlers](limen-game-saves-system-save-handlers.md)
* [Quick Start: Save Handlers](limen-game-saves-quickstart-save-handlers.md)
* [`ULimenGameSaveSubsystem`](limen-game-saves-api-ulimen-game-save-subsystem.md)