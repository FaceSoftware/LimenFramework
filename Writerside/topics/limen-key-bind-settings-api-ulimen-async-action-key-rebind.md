# ULimenAsyncActionKeyRebind

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "AsyncActions/LimenAsyncActionKeyRebind.h"` |
 **Inherits** | `UBlueprintAsyncActionBase`, `FTickableGameObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This Blueprint async action temporarily switches a player controller to game input, displays a timed prompt, and listens for the next pressed key. On capture it replaces the key in the supplied `FEnhancedActionKeyMapping`, restores controller state, and broadcasts the complete mapping. If the countdown reaches its timeout first, it restores state and broadcasts a timeout event instead.

Create the action with `RebindKey` and bind to its assignable events before activation. It owns neither the mapping context nor the persistent key-bind setting: consumers decide how to apply the emitted mapping. The companion [`ALimenInputListener`](limen-key-bind-settings-api-alimen-input-listener.md) actor captures `AnyKey` input.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnKeyPressed` | `FOnKeyPressed` | Empty multicast delegate | `BlueprintAssignable` | Broadcasts the mapping with its `Key` replaced by the captured key. |
 `OnTimeout` | `FTimeoutDelegate` | Empty multicast delegate | `BlueprintAssignable` | Broadcasts when accumulated tick time reaches `TimeoutTime`. |

## Functions

### `ULimenAsyncActionKeyRebind`
```cpp
ULimenAsyncActionKeyRebind();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes the timeout to zero, input mode to `Undefined`, ticking to disabled, elapsed counters to zero, and modal parameters from the localized rebind title and prompt.

### `BeginDestroy`
```cpp
virtual void BeginDestroy() override;
```
* **Specifiers:** `UObject` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** If the listener is still valid, restores controller and modal state using the destruction cleanup path. Clears `OnKeyPressed`, then calls the parent implementation.

### `Activate`
```cpp
virtual void Activate() override;
```
* **Specifiers:** `UBlueprintAsyncActionBase` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Resolves the world from the stored context using the assert-on-error mode. If the controller is null, returns. Otherwise it saves the input mode, switches to game input, disables controller input, displays and updates a timed modal, spawns an `ALimenInputListener`, and binds its capture callback. A captured key disables ticking, cleans up, updates the mapping copy, broadcasts `OnKeyPressed`, and marks the action ready to destroy. Finally, it resets elapsed counters and enables ticking. The implementation assumes the world, modal subsystem, and spawned listener are available.

### `RebindKey`
```cpp
static ULimenAsyncActionKeyRebind* RebindKey(
    UObject* InWorldContext,
    ALimenPlayerControllerBase* PlayerController,
    FEnhancedActionKeyMapping KeyMapping,
    const float InTimeoutTime);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category = "Key binds", meta=(WorldContext="InWorldContext"))`
* **Parameters:**
  * `InWorldContext` — Object used later to resolve the world; must be valid when activated.
  * `PlayerController` — Controller whose input is temporarily changed.
  * `KeyMapping` — Mapping copy whose key will be replaced on capture.
  * `InTimeoutTime` — Maximum wait in seconds; zero or a negative value times out on the first tick.
* **Returns:** A newly allocated, not-yet-activated action object.
* **Behavior:** Allocates the action and stores the context, controller, mapping, and timeout. It does not show the modal or start listening until activation.

### `IsTickableWhenPaused`
```cpp
virtual bool IsTickableWhenPaused() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** The base `FTickableGameObject` paused-ticking policy.
* **Behavior:** Forwards directly to the base implementation; the async action does not independently opt in to ticking while paused.

### `IsTickableInEditor`
```cpp
virtual bool IsTickableInEditor() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** The base class editor-ticking policy.
* **Behavior:** Forwards directly to `FTickableGameObject`.

### `GetTickableGameObjectWorld`
```cpp
virtual UWorld* GetTickableGameObjectWorld() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** The value returned by the base `FTickableGameObject` implementation.
* **Behavior:** Does not resolve `WorldContext` itself; it delegates to the base implementation.

### `Tick`
```cpp
virtual void Tick(const float DeltaTime) override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** `DeltaTime` — Time elapsed in this tick.
* **Returns:** Nothing.
* **Behavior:** Adds the delta to total elapsed time and the prompt-refresh counter. Once the counter reaches one second, refreshes the modal and resets that counter to zero. At or beyond the timeout it disables ticking and calls `TimedOut`.

### `GetTickableTickType`
```cpp
virtual ETickableTickType GetTickableTickType() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** `ETickableTickType::Conditional`.
* **Behavior:** Lets the tickable system use `IsTickable` to determine whether this action currently ticks.

### `IsTickable`
```cpp
virtual bool IsTickable() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** The current `bShouldTick` state.
* **Behavior:** Ticking is enabled after activation starts listening and disabled on capture or timeout.

### `GetStatId`
```cpp
virtual TStatId GetStatId() const override;
```
* **Specifiers:** `FTickableGameObject` override
* **Parameters:** None.
* **Returns:** A cycle-stat identifier in `STATGROUP_Tickables` for `ULimenAsyncActionKeyRebind`.
* **Behavior:** Supplies the tickable stats identifier.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnKeyPressed` | `FOnKeyPressed(const FEnhancedActionKeyMapping& PressedKey)` | After the listener captures a key, cleanup runs, and the action's mapping copy has its key replaced. |
 `OnTimeout` | `FTimeoutDelegate()` | When `TotalTickTime >= TimeoutTime`; cleanup happens before broadcast. |

## Lifecycle & Usage Notes

The returned action is activated by the async-action caller. `Activate` needs a valid world context, controller, game instance modal subsystem, and successful listener spawn; only the controller-null case is explicitly guarded. Cleanup destroys the listener, re-enables controller input, restores the previous input mode (or calls `SetUIInput` when it was undefined), and removes the modal. Normal completion hides and removes it; destruction removes it directly.

The listener is configured to process the key press while paused, but the timeout uses `DeltaTime` and this class delegates paused ticking to its base. Consequently, the countdown can stop during pause even while key presses are still captured. The result is a mapping copy; this action does not apply or persist it.

## Related
* [Key Rebinding System](limen-key-bind-settings-system-key-rebinding.md)
* [Key Rebinding Quick Start](limen-key-bind-settings-quickstart-key-rebinding.md)
* [`ALimenInputListener` API Reference](limen-key-bind-settings-api-alimen-input-listener.md)