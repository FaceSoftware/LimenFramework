# ULimenListenForKeyInput

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintAsyncActions/LimenListenForKeyInput.h"` |
| **Inherits** | `UBlueprintAsyncActionBase` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

This async Blueprint action waits for a requested key on a specified player controller. It polls at world-tick start and completes through one of three dynamic delegates: requested key, another key, or timeout. The action binds to one world only and marks itself ready for destruction after completion; use it for temporary key prompts rather than continuous input mapping.

## Properties

Internal controller and world references are weak. Activation/completion flags, timeout state, key, delegate handles, and callbacks are private and are initialized by `ListenForKeyInput`; there are no public/protected properties.

## Functions

### `ListenForKeyInput`
```cpp
UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContext"))
static ULimenListenForKeyInput* ListenForKeyInput(UObject* WorldContext, APlayerController* InPlayerController,
    const FKey& InKey, float InTimeout, FListenForKeyInputDelegate OnKeyPressed,
    FListenForKeyInputDelegate OnWrongKeyPressed, FListenForKeyInputDelegate OnTimeout);
```
* **Specifiers:** `BlueprintCallable`, with world context.
* **Parameters:** `WorldContext` resolves the listening world; `InPlayerController` must be valid and belong to that same world; `InKey` is the desired key; `InTimeout` is in seconds (only positive values enable timeout); the three delegates run for requested key, other key, or timeout respectively.
* **Returns:** New action instance, or `nullptr` if context/world/controller validation fails.
* **Behavior:** Creates the action under `WorldContext`, stores weak controller/world and callbacks, and registers with the game instance when present. Blueprint async node activation begins polling.

### `Activate`
```cpp
virtual void Activate() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Guards against duplicate activation/completion, calls the base action, enables timeout only for `Timeout > 0`, and binds to world tick-start and world-cleanup delegates.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** C++ override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Removes both global world-delegate bindings before calling the superclass.

### `WorldTick`
```cpp
virtual void WorldTick(UWorld* World, ELevelTick LevelTick, float DeltaTime);
```
* **Specifiers:** Private C++ delegate handler.
* **Parameters:** Tick world, level tick type, and elapsed seconds.
* **Returns:** None.
* **Behavior:** Ignores other worlds or completed actions. An invalid controller completes silently; otherwise a positive timeout is decremented and timeout fires before key checks. The requested key is tested first; any other `EKeys::AnyKey` state completes the wrong-key path.

### `Complete`
```cpp
void Complete(const FListenForKeyInputDelegate& Callback);
```
* **Specifiers:** Private C++ helper.
* **Parameters:** Callback to execute; unbound callback is allowed.
* **Returns:** None.
* **Behavior:** Is idempotent, marks completion, removes world delegates, executes the callback if bound, and calls `SetReadyToDestroy`.

### `WorldCleanup`
```cpp
void WorldCleanup(UWorld* World, bool bSessionEnded, bool bCleanupResources);
```
* **Specifiers:** Private C++ delegate handler.
* **Parameters:** World being cleaned and cleanup flags.
* **Returns:** None.
* **Behavior:** If the listening world is being cleaned up, completes with an empty callback, aborting without success/wrong-key/timeout notification.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `FListenForKeyInputDelegate` | `void()` | Passed by caller; `OnKeyPressed`, `OnWrongKeyPressed`, or `OnTimeout` is executed on its corresponding poll condition. World cleanup and invalid controller complete without executing one of these delegates. |

## Lifecycle & Usage Notes

The async action must be activated to poll and is automatically self-marked for destruction after completion. The world-tick callback runs on the game thread. The API tests whether the desired key is down, not a discrete key-down event; holding it before a poll can complete the action. Nonpositive timeout disables timeout. World cleanup aborts silently.

## Related
* [Input System](limen-core-system-input.md)
* [Quick Start](limen-core-quickstart-input.md)