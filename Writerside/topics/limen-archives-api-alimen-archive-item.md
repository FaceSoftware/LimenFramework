# ALimenArchiveItem

| |
| :--- | :--- |
| **Module** | `LimenArchives` |
| **Header** | `#include "Items/LimenArchiveItem.h"` |
| **Inherits** | `ALimenInteractable` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ALimenArchiveItem` is a world pickup that associates an interactable actor with a concrete `ULimenArchive` class. When interaction succeeds, it creates and registers an archive instance in the game-instance archive subsystem, ends the interaction, disables its interactable components, and removes the pickup immediately or after an optional cosmetic animation.

The actor also handles already-collected entries: during `BeginPlay` it hides itself when the bound archive is already in storage, and it listens for a matching archive added later so another pickup of that entry is removed. It depends on a valid game instance and `ULimenArchiveSubsystem`; missing setup causes the relevant check or interaction to return without collecting an archive.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `BoundArchiveClass` | `TSoftClassPtr<ULimenArchive>` | Unset | `UPROPERTY(EditAnywhere)` | Archive class loaded when checking collection state or processing interaction. The loaded class must exist and must not be abstract to be collected. |
| `InteractAnimationTime` | `float` | `0.0f` | `UPROPERTY(EditDefaultsOnly)` | Duration in seconds for the optional pickup animation. A nearly-zero value removes the actor immediately; otherwise the actor is removed by a timer after this duration. |
| `ArchivePtr` | `TWeakObjectPtr<ULimenArchive>` | Invalid | Private C++ member | Weak reference to the archive instance created by this pickup. It prevents creating another instance on a subsequent interaction while the referenced object remains valid. |
| `InteractAnimationTimerHandle` | `FTimerHandle` | Unset | Private C++ member | Handle for the one-shot timer that removes the actor after the animation interval. |

## Functions

### `ALimenArchiveItem`
```cpp
explicit ALimenArchiveItem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
```
* **Specifiers:** C++ only
* **Parameters:** `ObjectInitializer` — Unreal object initializer passed to the parent actor constructor; defaults to `FObjectInitializer::Get()`.
* **Returns:** None.
* **Behavior:** Forwards the initializer to `ALimenInteractable` and initializes `InteractAnimationTime` to `0.0f`.

### `BeginPlay`
```cpp
virtual void BeginPlay() override;
```
* **Specifiers:** C++ override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the parent implementation, obtains `ULimenArchiveSubsystem` through the actor's game instance, and returns if it is unavailable. Otherwise it uniquely binds `NewArchiveAdded` to `OnArchiveAdded`, then removes this pickup from gameplay if `HasAlreadyBeenArchived()` is true.

### `HasAlreadyBeenArchived`
```cpp
bool HasAlreadyBeenArchived() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Archives", meta=(ExpandBoolAsExecs="ReturnValue"))`
* **Parameters:** None.
* **Returns:** `true` if the subsystem contains an archive whose runtime class exactly matches the synchronously loaded bound class; otherwise `false`.
* **Behavior:** Returns `false` if the soft class reference is unset, the game instance/subsystem is unavailable, or loading the class does not produce a class. Otherwise it scans `GetItems<ULimenArchive>()` and returns whether any valid stored archive has `GetClass() == ArchiveClass`. This is an exact class comparison, not a parent/child class match.

### `Interact`
```cpp
virtual void Interact(AController* InController, APawn* InPawn) override;
```
* **Specifiers:** C++ protected override; not a `UFUNCTION` in this class
* **Parameters:** `InController` and `InPawn` — controller and pawn provided by the interactable interaction flow.
* **Returns:** None.
* **Behavior:** Returns without side effects if the bound class is unset, the subsystem or loaded class is missing, or the class is abstract. For a valid class, it calls the parent interaction implementation, creates an archive object with the subsystem as its outer if `ArchivePtr` is not valid, removes its delegate binding before calling `AddArchive()`, then calls `InteractionStopped()` and deactivates each `ULimenInteractableComponent`. With a nearly-zero animation duration it removes itself immediately; otherwise it invokes `InteractAnimation()` and schedules `RemoveFromGameplay()` after `InteractAnimationTime` seconds.

### `InteractAnimation`
```cpp
void InteractAnimation(const float AnimationTime);
```
* **Specifiers:** `UFUNCTION(BlueprintImplementableEvent, BlueprintCosmetic)`
* **Parameters:** `AnimationTime` — configured animation duration in seconds.
* **Returns:** None.
* **Behavior:** Blueprint hook invoked only when the configured animation duration is not nearly zero. The base class provides no implementation; the actor separately schedules its removal for that duration.

### `NewArchiveAdded`
```cpp
virtual void NewArchiveAdded(ULimenArchive* NewArchive);
```
* **Specifiers:** `UFUNCTION()`; private C++ method
* **Parameters:** `NewArchive` — archive instance passed by the subsystem's `OnArchiveAdded` event.
* **Returns:** None.
* **Behavior:** Synchronously loads `BoundArchiveClass`; when that class equals `NewArchive->GetClass()`, removes this pickup from gameplay.

## Lifecycle & Usage Notes

- Assign a concrete archive class to `BoundArchiveClass` in the actor defaults or instance. An unset, unloadable, or abstract class makes interaction a no-op.
- `HasAlreadyBeenArchived()` checks for an exact class match among stored archives. A stored instance of a child class does not count as an instance of a bound parent class (or vice versa).
- The event binding is established in `BeginPlay`, after the actor's parent `BeginPlay`. If no archive subsystem exists then, the method returns without binding; interaction also requires the subsystem.
- The widget/animation event is cosmetic and optional. By default the duration is zero, so a successful pickup is removed immediately. For a nonzero duration, the actor is removed by a world timer after calling the Blueprint event.
- After a successful pickup, the actor removes its own delegate binding before adding the archive; this prevents its own registration from being handled as a later matching pickup notification.

## Related

* [Archive Pickup System](limen-archives-system-archive-pickup.md)
* [Archive Pickup Quick Start](limen-archives-quickstart-archive-pickup.md)
* [Module Overview](limen-archives-overview.md)