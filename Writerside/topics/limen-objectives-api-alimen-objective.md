# ALimenObjective

| | |
| :--- | :--- |
| **Module** | `LimenObjectives` |
| **Header** | `#include "Managers/LimenObjective.h"` |
| **Inherits** | `ALimenGameplayManager`, `ILimenSaveObjectInterface` |
| **Reflection** | `UCLASS(Abstract, Blueprintable)` |

## Purpose & Role

`ALimenObjective` is the abstract actor base for a player-bound objective. It owns the objective's configured identity and presentation defaults, runtime `FObjectiveData`, references to the associated controller and pawn, save-interface behavior, and lifecycle delegates. It provides a generic progress setter, while Blueprint or C++ subclasses supply objective-specific gameplay and completion rules through the Blueprint-native hooks.

The manager creates configured actor instances, while gameplay code binds an instance to a player. A component can then track the actor and forward its update and completion notifications. See [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md) and [Objective Tracking](limen-objectives-system-objective-tracking.md).

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `OnObjectiveUpdated` | `FObjectiveDataDelegate` | Unbound | `BlueprintCallable, BlueprintAssignable, Category="Limen\|Objectives"` | Broadcast by `SetObjectiveProgress` after the progress data-change hook. |
| `OnObjectiveAdded` | `FObjectiveDataDelegate` | Unbound | `BlueprintCallable, BlueprintAssignable, Category="Limen\|Objectives"` | Broadcast by `BindToPlayer` after the actor's bound references and state have been set. The manager listens to this event to add the objective to the bound pawn's component. |
| `OnObjectiveCompleted` | `FObjectiveDataDelegate` | Unbound | `BlueprintCallable, BlueprintAssignable, Category="Limen\|Objectives"` | Broadcast by `CompleteObjective` after the completion hook runs and state is set to `Completed`. |
| `OnObjectiveLoaded` | `FObjectiveDataDelegate` | Unbound | `BlueprintCallable, BlueprintAssignable, Category="Limen\|Objectives"` | Broadcast by `LoadObjectiveForPlayer` after the passed player references and data are assigned. |
| `OnObjectiveReset` | `FObjectiveDataDelegate` | Unbound | `BlueprintCallable, BlueprintAssignable, Category="Limen\|Objectives"` | Broadcast by `ResetObjective` after data and bound-player references are reset. |
| `UniqueName` | `FName` | `"DefaultObjectiveName"` | `EditDefaultsOnly, Category="Limen"` | Protected authored identity used by `GetUniqueDeterministicId` and copied into the runtime data by `Start()` and `ResetObjective()`. |
| `Title` | `FText` | `"DefaultObjectiveTitle"` | `EditDefaultsOnly, Category="Limen"` | Protected default title copied into objective data by `Start()` and `ResetObjective()`. |
| `Description` | `FText` | `FText::FromName("DefaultObjectiveDescription")` | `EditDefaultsOnly, Category="Limen"` | Protected default description copied into objective data by `Start()` and `ResetObjective()`. |
| `BoundPlayerController` | `TObjectPtr<APlayerController>` | Null | `UPROPERTY()` (private) | Controller currently associated with the objective. Set by binding/loading and cleared by `ResetObjective()`. |
| `BoundPawn` | `TObjectPtr<APawn>` | Null | `UPROPERTY()` (private) | Pawn currently associated with the objective. Binding permits a null pawn; the manager warns and does not track the objective when this is null. |
| `ObjectiveData` | `FObjectiveData` | Default struct value | `UPROPERTY(SaveGame)` (private) | Runtime and save-game state returned by the getters and supplied to delegate broadcasts. |

## Functions

### `ALimenObjective`
```cpp
ALimenObjective();
```
* **Specifiers:** C++ constructor
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the default identity, title, and description members. It does not initialize `ObjectiveData`; `Start()` populates its presentation and identity fields.

### `BindToPlayer`
```cpp
void BindToPlayer(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Limen|Objectives")`
* **Parameters:**
  * `PlayerController` — Required; a null pointer causes an immediate return.
  * `Pawn` — Stored as the bound pawn and passed to `ObjectiveStarted`; the method itself permits null.
* **Returns:** Nothing. A null controller or any state other than `NotStarted` leaves the objective unchanged.
* **Behavior:** Stores the player references and changes the state to `InProgress`. It broadcasts `OnObjectiveAdded` first, then calls `ObjectiveStarted`; this ordering lets listeners track the objective before the start hook can complete it. It does not broadcast `OnObjectiveUpdated`.

### `BindToCurrentPlayer`
```cpp
void BindToCurrentPlayer();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Gets the world's first player controller, asserts that it is non-null, gets its current pawn (which can be null), and delegates to `BindToPlayer`. It requires a valid world and a first player controller.

### `GetObjectiveData`
```cpp
const FObjectiveData& GetObjectiveData() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")`
* **Parameters:** None.
* **Returns:** A const reference to the actor's `ObjectiveData` member.
* **Behavior:** Read-only access to the current objective data.

### `GetBoundPlayerController`
```cpp
APlayerController* GetBoundPlayerController() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")`
* **Parameters:** None.
* **Returns:** The bound controller, or null when none is set.
* **Behavior:** Returns the raw pointer held by `BoundPlayerController`.

### `GetBoundPawn`
```cpp
APawn* GetBoundPawn() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")`
* **Parameters:** None.
* **Returns:** The bound pawn, or null when none is set.
* **Behavior:** Returns the raw pointer held by `BoundPawn`.

### `LoadObjectiveForPlayer`
```cpp
void LoadObjectiveForPlayer(APlayerController* PlayerController, APawn* Pawn, const FObjectiveData& NewData);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `PlayerController` — Controller reference to associate with the loaded objective; not validated.
  * `Pawn` — Pawn reference to associate with the loaded objective; not validated.
  * `NewData` — Data value copied into the actor.
* **Returns:** Nothing.
* **Behavior:** Assigns both player references and the provided data, then broadcasts `OnObjectiveLoaded` with the assigned data. It does not validate state, call the Blueprint hooks, or broadcast the added/updated delegates.

### `IsCompleted`
```cpp
bool IsCompleted() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")`
* **Parameters:** None.
* **Returns:** `true` only when `ObjectiveData.State == EObjectiveState::Completed`.
* **Behavior:** Performs an exact state comparison; `Impossible` is not treated as completed.

### `GetData`
```cpp
const FObjectiveData& GetData() const;
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")`
* **Parameters:** None.
* **Returns:** A const reference to `ObjectiveData`.
* **Behavior:** Returns the same runtime value as `GetObjectiveData()`.

### `ResetObjective`
```cpp
void ResetObjective();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Replaces data with a default `FObjectiveData`, copies the configured identity/title/description into it, clears both bound player references, and broadcasts `OnObjectiveReset` with the reset data.

### `ShouldSaveData`
```cpp
virtual bool ShouldSaveData() const override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Indicates that this objective is eligible for saving.

### `ShouldLoadData`
```cpp
virtual bool ShouldLoadData() const override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Indicates that saved data is eligible to load into this objective.

### `PreDataSaved`
```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; performs no pre-save work.

### `PostDataSaved`
```cpp
virtual void PostDataSaved() override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; performs no post-save work.

### `PreDataLoaded`
```cpp
virtual void PreDataLoaded() override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; performs no pre-load work.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Empty implementation; performs no post-load work.

### `GetUniqueDeterministicId`
```cpp
virtual FName GetUniqueDeterministicId() const override;
```
* **Specifiers:** C++ override of `ILimenSaveObjectInterface`
* **Parameters:** None.
* **Returns:** The configured `UniqueName` member.
* **Behavior:** Supplies the actor's authored identity for deterministic save matching; it does not read `ObjectiveData.UniqueName`.

### `CompleteObjective`
```cpp
void CompleteObjective();
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")` (protected)
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Does nothing if the current state is already `Completed`. Otherwise sets the state to `Completed`, invokes the `ObjectiveCompleted` Blueprint-native hook with the bound references, then broadcasts `OnObjectiveCompleted`. It does not check `MaxProgress` or reject `NotStarted`/`Impossible` states.

### `SetObjectiveProgress`
```cpp
void SetObjectiveProgress(float NewCurrentProgress, float NewMaxProgress);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen|Objectives")` (protected)
* **Parameters:**
  * `NewCurrentProgress` — Requested current progress; negative values are clamped to zero.
  * `NewMaxProgress` — Requested maximum progress; negative values are clamped to zero.
* **Returns:** Nothing. Calls after the objective is completed and calls that do not change either clamped value have no effect.
* **Behavior:** Clamps both inputs to nonnegative values, updates the corresponding fields in `ObjectiveData`, calls `ObjectiveDataChanged`, and broadcasts `OnObjectiveUpdated`. Reaching or exceeding the maximum does not complete the objective automatically.

### `ObjectiveDataChanged`
```cpp
void ObjectiveDataChanged(const FObjectiveData& NewData);
```
* **Specifiers:** `UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")` (protected)
* **Parameters:** `NewData` — Data value associated with a change.
* **Returns:** Nothing.
* **Behavior:** Extension hook whose native `_Implementation` is empty. `SetObjectiveProgress` invokes it after changing the progress fields and before broadcasting `OnObjectiveUpdated`.

### `ObjectiveDataChanged_Implementation`
```cpp
virtual void ObjectiveDataChanged_Implementation(const FObjectiveData& NewData);
```
* **Specifiers:** C++ virtual implementation of the Blueprint-native event (protected)
* **Parameters:** `NewData` — Data value associated with a change.
* **Returns:** Nothing.
* **Behavior:** Empty base implementation for subclasses to override.

### `ObjectiveStarted`
```cpp
void ObjectiveStarted(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** `UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")` (protected)
* **Parameters:** `PlayerController` and `Pawn` — References passed from `BindToPlayer`.
* **Returns:** Nothing.
* **Behavior:** Called by `BindToPlayer` after references and state are updated and after `OnObjectiveAdded` broadcasts. The native `_Implementation` is empty.

### `ObjectiveStarted_Implementation`
```cpp
virtual void ObjectiveStarted_Implementation(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** C++ virtual implementation of the Blueprint-native event (protected)
* **Parameters:** `PlayerController` and `Pawn` — References passed from the binding operation.
* **Returns:** Nothing.
* **Behavior:** Empty base implementation for subclasses to override.

### `ObjectiveCompleted`
```cpp
void ObjectiveCompleted(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** `UFUNCTION(BlueprintNativeEvent, Category="Limen|Objectives")` (protected)
* **Parameters:** `PlayerController` and `Pawn` — Current bound references passed by `CompleteObjective`.
* **Returns:** Nothing.
* **Behavior:** Called after the state changes to `Completed` and before `OnObjectiveCompleted` broadcasts. The native `_Implementation` is empty.

### `ObjectiveCompleted_Implementation`
```cpp
virtual void ObjectiveCompleted_Implementation(APlayerController* PlayerController, APawn* Pawn);
```
* **Specifiers:** C++ virtual implementation of the Blueprint-native event (protected)
* **Parameters:** `PlayerController` and `Pawn` — References passed from completion.
* **Returns:** Nothing.
* **Behavior:** Empty base implementation for subclasses to override.

### `Start`
```cpp
virtual void Start() override;
```
* **Specifiers:** C++ override (protected)
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls `Super::Start()`, then copies the configured `UniqueName`, `Title`, and `Description` into `ObjectiveData`. It does not change the state or progress values.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnObjectiveUpdated` | `FObjectiveDataDelegate(ALimenObjective* Objective, const FObjectiveData& NewData)` | After `SetObjectiveProgress` changes the clamped progress values and calls `ObjectiveDataChanged`. |
| `OnObjectiveAdded` | `FObjectiveDataDelegate(ALimenObjective* Objective, const FObjectiveData& NewData)` | After a successful `BindToPlayer` changes the state to `InProgress`, before the `ObjectiveStarted` hook runs. |
| `OnObjectiveCompleted` | `FObjectiveDataDelegate(ALimenObjective* Objective, const FObjectiveData& NewData)` | After `CompleteObjective` changes state and invokes the completion hook. |
| `OnObjectiveLoaded` | `FObjectiveDataDelegate(ALimenObjective* Objective, const FObjectiveData& NewData)` | After `LoadObjectiveForPlayer` assigns data and player references. |
| `OnObjectiveReset` | `FObjectiveDataDelegate(ALimenObjective* Objective, const FObjectiveData& NewData)` | After `ResetObjective` replaces data and clears player references. |

## Lifecycle & Usage Notes

The actor's save-interface eligibility methods both return `true`; its save/load hooks are empty, and `ObjectiveData` is marked `SaveGame`. `Start()` copies class defaults into runtime data. `BindToPlayer` requires a controller and only starts a `NotStarted` objective; passing a null pawn is permitted, and the manager logs a warning and leaves it untracked in that case. `LoadObjectiveForPlayer` accepts null references without checks. `SetObjectiveProgress` clamps both values to nonnegative numbers, notifies through `ObjectiveDataChanged` and `OnObjectiveUpdated`, and does not complete the objective automatically.

```cpp
void BindObjectiveToPlayer(ALimenObjective* Objective, APlayerController* PlayerController)
{
    if (!IsValid(Objective) || !IsValid(PlayerController))
    {
        return;
    }

    Objective->BindToPlayer(PlayerController, PlayerController->GetPawn());
}
```

## Related
* [Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [Quick Start: Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md)
* [Module Overview](limen-objectives-overview.md)
* [`FObjectiveData` API Reference](limen-objectives-api-f-objective-data.md)
* [`EObjectiveState` API Reference](limen-objectives-api-e-objective-state.md)