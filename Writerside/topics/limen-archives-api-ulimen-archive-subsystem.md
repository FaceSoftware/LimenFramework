# ULimenArchiveSubsystem

| |
| :--- | :--- |
| **Module** | `LimenArchives` |
| **Header** | `#include "Subsystems/LimenArchiveSubsystem.h"` |
| **Inherits** | `ULimenGameInstanceStorageSubsystem` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenArchiveSubsystem` is the game-instance storage entry point for collected archives. Gameplay code can register an archive directly with `AddArchive()`; registration routes through the storage superclass, requests a save, and broadcasts `OnArchiveAdded` so pickups and other listeners can react.

The subsystem configures its storage name as `ArchivesData` and its storage type as `Dynamic`. It also subscribes to each added archive's read notification and calls `Save()` when that archive is marked read. This centralizes collection and save notifications; it does not provide a reader UI.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnArchiveAdded` | `FArchiveEvent` | No listeners | `UPROPERTY(BlueprintAssignable)` | Dynamic multicast event broadcast after a valid new archive is added, `Save()` is called, and registration completes. Its parameter is the registered archive. |

## Functions

### `ULimenArchiveSubsystem`
```cpp
ULimenArchiveSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited save-data name to `"ArchivesData"` and storage type to `EStorageType::Dynamic`.

### `ShouldCreateSubsystem`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ override
* **Parameters:** `Outer` — outer object passed to the subsystem creation check.
* **Returns:** `false` when the parent subsystem rejects creation; otherwise `true`.
* **Behavior:** Delegates the initial eligibility check to `Super::ShouldCreateSubsystem(Outer)` and permits creation when that check succeeds.

### `AddArchive`
```cpp
void AddArchive(ULimenArchive* NewArchive);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives")`
* **Parameters:** `NewArchive` — archive object to register. Invalid objects are ignored.
* **Returns:** None.
* **Behavior:** Returns without action if `NewArchive` is invalid or if the same object is already in the typed archive collection. Otherwise calls `AddItem(NewArchive)`, invokes `Save()`, and then broadcasts `OnArchiveAdded` with the new archive. The duplicate check is by object instance, not by archive class.

### `AddItem`
```cpp
virtual void AddItem(ULimenStorageItem* NewItem) override;
```
* **Specifiers:** C++ protected override
* **Parameters:** `NewItem` — storage item to add; the implementation expects an archive.
* **Returns:** None.
* **Behavior:** Calls `Super::AddItem(NewItem)`, casts the item to `ULimenArchive` with `CastChecked`, enforces that the cast succeeded with `checkf`, removes any existing bindings from this subsystem to the archive's `OnArchiveRead`, and binds that event to the subsystem's `Save()` method.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FArchiveEvent` / `OnArchiveAdded` | `void(ULimenArchive* Archive)` | `AddArchive()` broadcasts after adding a valid nonduplicate object and invoking `Save()`. |

## Lifecycle & Usage Notes

- Obtain this subsystem from the appropriate `UGameInstance` with `GetSubsystem<ULimenArchiveSubsystem>()`; it is designed for game-instance storage rather than per-world collection state.
- `AddArchive()` ignores an invalid object and duplicate object pointer. It does not reject another archive object merely because it has the same class.
- `AddItem()` binds the archive's `OnArchiveRead` event to `Save()`. `ULimenArchive::SetHasBeenRead()` therefore triggers a save through this binding.
- `OnArchiveAdded` is broadcast after the `Save()` call. Listeners should not assume the event fires for a rejected or duplicate registration.

## Related

* [Archive Collection System](limen-archives-system-archive-collection.md)
* [Archive Collection Quick Start](limen-archives-quickstart-archive-collection.md)
* [Module Overview](limen-archives-overview.md)