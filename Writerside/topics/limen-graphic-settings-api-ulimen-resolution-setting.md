# ULimenResolutionSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenResolutionSetting.h"` |
 **Inherits** | `ULimenSelectionSetting`, `FTickableGameObject` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This display selection setting builds its available width-by-height modes from RHI-supported screen resolutions, applies a selected mode through `UGameUserSettings`, and presents a timed confirmation modal after a user-initiated change. A rejected or unconfirmed change is reverted to the cached resolution. It also tracks window mode and monitor events to update resolution choices and editability.

The confirmation countdown is implemented with `FTickableGameObject` and ticks only while a confirmation is pending. Resolution selection is disallowed in windowed-fullscreen mode. The confirmation flow depends on the modal subsystem and game instance/world being available when a user-requested change is applied.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ResolutionChangeTimeout` | `float` | `10.f` | `EditAnywhere, Category="Screen Resolution Setting"` | Countdown duration before reverting an unconfirmed change. The initial modal text is formatted with a literal ten seconds, while the subsequent countdown uses this property. |
| `ConfirmationModalTitle` | `FText` | `New resolution` | `EditAnywhere, Category="Screen Resolution Setting"` | Title passed to the confirmation modal. |
| `ConfirmationModalText` | `FText` | Contains `{0}` placeholder describing the remaining confirmation time | `EditAnywhere, Category="Screen Resolution Setting"` | Message template formatted with remaining seconds. |
| `bApplySettingInEditor` | `bool` | `false` | `EditAnywhere, Category="Screen Resolution Setting"`; `WITH_EDITORONLY_DATA` | Editor-only-data option gating resolution changes in editor builds. |
| `bIsResolutionChangeConfirmed` | `bool` | `false` in constructor | C++ private member | Tracks the response from the pending confirmation modal. |
| `bShouldTick` | `bool` | `false` in constructor | C++ private member | Enables conditional ticking during a pending modal countdown. |
| `CurrentTime` | `float` | `0` in constructor | C++ private member | Remaining time in seconds. |
| `CurrentWindowMode` | `EWindowMode::Type` | No explicit initializer in this class | C++ private member | Last observed applied window mode, set by `OnWindowModeApplied` and used by `CanEdit`. |
| `LastWindowMode` | `EWindowMode::Type` | No explicit initializer in this class | C++ private member | Previous mode used to detect transitions involving windowed fullscreen. |
| `CachedResolutionId` | `FName` | None | C++ private member | Resolution ID cached before applying a change; used for automatic rollback. |
| `ModalWidget` | `TWeakObjectPtr<ULimenGenericModalWidget>` | Unset | C++ private member | Pending confirmation widget; weakly referenced to avoid ownership. |

## Functions

### `ULimenResolutionSetting`
```cpp
ULimenResolutionSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes confirmation flags and time, sets metadata and the resolution change text, sets a 10-second timeout, and defaults editor application to false.

### `NotifySubsystemInitialized`
```cpp
virtual void NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem) override;
```
* **Specifiers:** C++ only
* **Parameters:** `ModularSettingsSubsystem` — subsystem containing related settings.
* **Returns:** None.
* **Behavior:** Calls the base method, finds the window-mode setting and subscribes `OnWindowModeApplied` to its `OnSettingApplied` event, then finds the display-monitor setting and subscribes `OnMonitorDisplayApplied` to that setting's event. Either subscription is skipped when its setting is absent.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** False only when `CurrentWindowMode` is `WindowedFullscreen`.
* **Behavior:** Disallows resolution selection while windowed fullscreen is active.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Rebuilds the resolution selection list and broadcasts `OnSettingPossibleValuesUpdated(this)`.

### `Tick`
```cpp
virtual void Tick(float DeltaTime) override;
```
* **Specifiers:** C++ only
* **Parameters:** `DeltaTime` — elapsed frame time.
* **Returns:** None.
* **Behavior:** If the modal weak pointer is invalid, disables ticking. Otherwise decrements `CurrentTime`. If accepted, hides/removes the modal, clears its weak pointer, and disables ticking. If time is below zero, restores `CachedResolutionId`, applies that setting, hides/removes the modal, and disables ticking. Otherwise updates the modal text with the remaining time.

### `GetTickableTickType`
```cpp
virtual ETickableTickType GetTickableTickType() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `ETickableTickType::Conditional`.
* **Behavior:** Uses `IsTickable()` to decide whether ticking occurs.

### `IsTickable`
```cpp
virtual bool IsTickable() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `bShouldTick`.
* **Behavior:** Enables ticking only during confirmation.

### `GetStatId`
```cpp
virtual TStatId GetStatId() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** A cycle-stat identifier for `ULimenResolutionSetting` in `STATGROUP_Tickables`.
* **Behavior:** Supplies Unreal's tick profiling identifier.

### `IsTickableWhenPaused`
```cpp
virtual bool IsTickableWhenPaused() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Always `true`.
* **Behavior:** Keeps the confirmation timeout advancing while gameplay is paused.

### `IsTickableInEditor`
```cpp
virtual bool IsTickableInEditor() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Always `false`.
* **Behavior:** Prevents this tickable from running in editor worlds.

### `GetTickableGameObjectWorld`
```cpp
virtual UWorld* GetTickableGameObjectWorld() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The result of `FTickableGameObject::GetTickableGameObjectWorld()`.
* **Behavior:** Uses the base tickable's world resolution.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — if true, starts the user confirmation flow after applying.
* **Returns:** None.
* **Behavior:** Reads and caches the current engine screen resolution before attempting the change. When editor application is enabled (or outside editor), sets the resolution from the current selection ID and calls `ApplySettings(false)`. Non-user applies return immediately afterward. User applies request a confirmation modal, bind the response callback if a widget is returned, initialize the configured timeout, clear confirmation state, and enable ticking. If no modal widget is returned, no countdown is started.

### `FormatResolution`
```cpp
static FString FormatResolution(const FScreenResolutionRHI& InResolution);
static FString FormatResolution(const uint32 Width, const uint32 Height);
```
* **Specifiers:** C++ only; private static overloads
* **Parameters:** Either an RHI resolution record, or width and height in pixels.
* **Returns:** A `WxH` string such as `1920x1080`.
* **Behavior:** Formats dimensions with a lowercase `x` separator.

### `DeFormatResolution`
```cpp
static FIntPoint DeFormatResolution(const FString& InResolutionString);
```
* **Specifiers:** C++ only; private static helper
* **Parameters:** `InResolutionString` — formatted width-by-height identifier.
* **Returns:** `FIntPoint(X=width, Y=height)`.
* **Behavior:** Finds the `x`, splits at that index, checks both components are numeric, and converts them to integers. Malformed strings trigger checks rather than returning an error value.

### `OnWindowModeApplied`
```cpp
void OnWindowModeApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — expected window-mode setting.
* **Returns:** None.
* **Behavior:** Casts to `ULimenWindowModeSetting`, updates `CurrentWindowMode`, and returns if it matches `LastWindowMode`. On transitions into or out of windowed fullscreen, resets to the default resolution, applies it, and broadcasts `OnSettingEditableStateChanged(this)`. Updates `LastWindowMode` after processing.

### `OnMonitorDisplayApplied`
```cpp
void OnMonitorDisplayApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — applied monitor setting (unused).
* **Returns:** None.
* **Behavior:** Rebuilds resolution choices, broadcasts `OnSettingPossibleValuesUpdated(this)`, and applies the setting.

### `ResolutionConfirmationReceived`
```cpp
void ResolutionConfirmationReceived(ULimenGenericModalWidget* ULimenGenericModalWidget, const bool bConfirmed);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `ULimenGenericModalWidget` — response source (unused); `bConfirmed` — whether the user accepted.
* **Returns:** None.
* **Behavior:** Stores the response and sets `CurrentTime=-1.f` when declined, causing rollback on the next tick.

### `RepopulateResolutions`
```cpp
void RepopulateResolutions();
```
* **Specifiers:** C++ only; private helper
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Clears choices. If the dynamic RHI returns supported resolutions, formats each as a selection and uses the last list entry as default. Otherwise creates one fallback choice from the desktop resolution and makes it default.

### `FormatModalText`
```cpp
virtual FText FormatModalText(float SecondsRemaining) const;
```
* **Specifiers:** C++ only; protected virtual
* **Parameters:** `SecondsRemaining` — current countdown value.
* **Returns:** `ConfirmationModalText` formatted with the time rounded to zero fractional digits, without grouping, and with at most two integral digits.
* **Behavior:** Uses Unreal number formatting options before inserting the value into the configured text.

## Lifecycle & Usage Notes

The timer is conditional, runs while paused, and does not tick in editor. A user-requested apply requires a world/game instance and modal subsystem to create the confirmation UI. Cancellation does not roll back immediately; it schedules the rollback for the next tick. Supported resolutions are assumed to contain an entry when the RHI reports success, because the implementation reads `PossibleSelections.Last()`.

`NotifySubsystemInitialized` subscribes to the window-mode and monitor settings independently when those objects are present. `CurrentWindowMode` and `LastWindowMode` have no explicit initializers in this class; the window-mode callback updates them when that setting is applied.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Window Mode API Reference](limen-graphic-settings-api-ulimen-window-mode-setting.md)
* [Display Monitor API Reference](limen-graphic-settings-api-ulimen-display-monitor-setting.md)