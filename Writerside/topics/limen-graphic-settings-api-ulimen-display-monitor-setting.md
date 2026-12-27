# ULimenDisplayMonitorSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenDisplayMonitorSetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This selection setting enumerates connected monitors and applies a selected monitor to the game window. Its choices are populated from Slate display metrics, with monitor IDs as selection IDs and friendly names as display labels. When the saved monitor is restored, the setting validates it against current choices, falls back to the default if needed, and applies the result.

The monitor list and display movement are dependent on desktop Slate/window availability. The setting can optionally prevent edits while windowed by observing the window-mode setting; its default permits monitor selection while windowed.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `MonitorDescriptionTextFormat` | `FText` | `Monitor with the name {0}.` | `EditAnywhere, Category="Display Monitor Setting"` | Format used for non-primary monitor descriptions; the friendly name is supplied as argument `{0}`. |
| `PrimaryMonitorDescriptionTextFormat` | `FText` | `Your primary monitor.` | `EditAnywhere, Category="Display Monitor Setting"` | Description used for the monitor marked primary. |
| `bAllowEditIfWindowed` | `bool` | `true` | `EditAnywhere, Category="Display Monitor Setting"` | When false, the setting tracks the window-mode setting and disables edits while the applied mode is windowed. |
| `bApplySettingInEditor` | `bool` | `false` | `EditAnywhere, Category="Display Monitor Setting"`; `WITH_EDITORONLY_DATA` | Editor-only-data option gating whether window movement is applied in editor builds. |

## Functions

### `ULimenDisplayMonitorSetting`
```cpp
ULimenDisplayMonitorSetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets development name `setting_displaymonitor`, display metadata, text formats, editability override `true`, and `bAllowEditIfWindowed=true`; editor-only apply defaults to `false`.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `true` only when Slate is initialized, more than one monitor is present in cached display metrics, and `bCanEditOverride` is true.
* **Behavior:** Combines monitor count and cached window-mode editability.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls the base method, removes this object's prior window-mode callback, resets its weak reference and editability override, and (only when `bAllowEditIfWindowed` is false) finds the window-mode setting, subscribes to its applied event, and immediately updates editability. It clears prior choices/default, returns if Slate is unavailable, then builds unique non-empty monitor-ID entries from current metrics. The primary monitor is selected as default; if none is marked primary, the first available choice is used.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `ULimenSetting::PostDataLoaded()`. If editing is currently allowed and the saved applied entry is valid, selects that value; otherwise sets the default. It then applies the setting.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — apply origin; unused.
* **Returns:** None.
* **Behavior:** In editor builds, runs only when `bApplySettingInEditor` is true; in other builds it runs unconditionally. It returns if the application cannot move a game window or if the viewport window is invalid. Otherwise it resolves the current monitor ID, falling back to primary and then first monitor, and moves the game window to the target monitor's work-area top-left. It returns without action if no monitor resolves.

### `ResolveMonitor`
```cpp
static const FMonitorInfo* ResolveMonitor(const FDisplayMetrics& DisplayMetrics, FName MonitorId);
```
* **Specifiers:** C++ only; private static helper
* **Parameters:** `DisplayMetrics` — snapshot containing monitor records; `MonitorId` — requested display identifier.
* **Returns:** Matching monitor, otherwise primary monitor, otherwise first monitor, or `nullptr` for an empty list.
* **Behavior:** Finds a non-None matching ID first, then performs the documented fallback sequence.

### `CanMoveGameWindow`
```cpp
static bool CanMoveGameWindow();
```
* **Specifiers:** C++ only; private static helper
* **Parameters:** None.
* **Returns:** `true` only when Slate is initialized, rendering is possible, execution is not a commandlet or `RenderOffscreen`, and the engine viewport has a valid window.
* **Behavior:** Checks runtime prerequisites for moving the game window.

### `WindowModeSettingApplied`
```cpp
void WindowModeSettingApplied(const ULimenSetting* Setting);
```
* **Specifiers:** C++ only; private callback
* **Parameters:** `Setting` — setting that was applied.
* **Returns:** None.
* **Behavior:** Ignores callbacks unless they came from the currently referenced window-mode setting. Sets `bCanEditOverride` to whether the applied window mode is not `Windowed`.

## Lifecycle & Usage Notes

Window movement is guarded against commandlet/offscreen and missing-window conditions, and `PostDataLoaded` always applies the recovered or default selection. The window-mode listener is only attached when windowed editing is disabled and is removed before rebuilding defaults. Monitor selection requires an initialized Slate application with at least two monitors to be editable.

## Related
* [Display Settings](limen-graphic-settings-system-display-settings.md)
* [Window Mode API Reference](limen-graphic-settings-api-ulimen-window-mode-setting.md)