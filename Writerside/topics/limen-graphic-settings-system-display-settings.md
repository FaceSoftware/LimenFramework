# Display Settings

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Entry Point** | The display setting classes, owned by `ULimenGraphicalSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings` (public); `Engine`, `Slate`, `SlateCore`, `RHI`, `ApplicationCore`, `LimenCore`, `LimenModals`, `LimenWidgets` (private) |

## Overview & Problem Solved

This system covers how the game is presented on the screen: window mode, resolution, monitor, vertical sync, frame-rate limit, and screen percentage. The settings react to each other, and a risky resolution change reverts itself unless the player confirms it.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenWindowModeSetting`](limen-graphic-settings-api-ulimen-window-mode-setting.md) | Fullscreen, Windowed Fullscreen, or Windowed through `UGameUserSettings`. |
 [`ULimenResolutionSetting`](limen-graphic-settings-api-ulimen-resolution-setting.md) | RHI resolutions, with a timed confirmation modal. Also an `FTickableGameObject`. |
 [`ULimenDisplayMonitorSetting`](limen-graphic-settings-api-ulimen-display-monitor-setting.md) | Moves the game window to a selected monitor. |
 [`ULimenVSyncSetting`](limen-graphic-settings-api-ulimen-v-sync-setting.md) | On / Off vertical sync. |
 [`ULimenFramesPerSecondLimitSetting`](limen-graphic-settings-api-ulimen-frames-per-second-limit-setting.md) | Frame-rate limit. |
 [`ULimenScreenPercentageSetting`](limen-graphic-settings-api-ulimen-screen-percentage-setting.md) | `r.ScreenPercentage`. |
 `ULimenModalsSubsystem` | External. Shows the resolution confirmation. |

| Setting | `DevelopmentName` | Options or range | Default | Applies in editor |
| :--- | :--- | :--- | :--- | :--- |
| Window Mode | `setting_windowmode` | Up to three modes | First enabled mode (Fullscreen) | Only with `bApplySettingInEditor` |
| Resolution | `setting_resolution` | `WxH` entries | Last RHI entry, or desktop size | Only with `bApplySettingInEditor` |
| Monitor | `setting_displaymonitor` | One entry per monitor | Primary, else first | Only with `bApplySettingInEditor` |
| VSync | `setting_vsync` | On / Off | Not set by this module | Yes |
| FPS Limit | Not set by this module | `0` to `360` | `60` | Yes |
| Screen Percentage | `setting_screenpercentage` | `50` to `100` | `90` | Yes |

All of them use the category `Display`.

<!-- TODO: verify the inherited default DevelopmentName used by ULimenFramesPerSecondLimitSetting and the inherited default toggle state used by ULimenVSyncSetting -->

## Lifecycle & Data Flow

### Window mode

* **Construction:** The constructor adds the three entries, stores their identifiers, and selects the first one as the default.
* **Defaults:** `SetDefaults()` asserts that `GEngine` and its user settings exist, then rebuilds the list from the `bUseFullscreen`, `bUseWindowedFullscreen`, and `bUseWindowed` flags, using the three `...OptionDisplayId` properties as identifiers. It asserts that at least one mode is enabled and makes the first one the default. It does not call the parent `SetDefaults()`.
* **Apply:** `ApplySettingImplementation` converts the current identifier to `EWindowMode`, calls `SetFullscreenMode`, then `ApplySettings(false)`. An unknown identifier hits `checkNoEntry`.
* **Query:** `GetAppliedWindowMode()` reads the applied identifier. If nothing has been applied yet, it falls back to the current selection and then to the default.

### Resolution

1. **Subscriptions:** `NotifySubsystemInitialized` binds `OnWindowModeApplied` to the window-mode setting and `OnMonitorDisplayApplied` to the monitor setting. A setting that is not listed is skipped.
2. **Options:** `SetDefaults()` rebuilds the list from `GDynamicRHI->RHIGetAvailableResolutions`, ignoring refresh rate, and broadcasts `OnSettingPossibleValuesUpdated`. The default is the last entry. If the RHI call fails, the desktop resolution is the only entry. It does not call the parent `SetDefaults()`.
3. **Editability:** `CanEdit()` returns `false` only while the tracked window mode is Windowed Fullscreen. It does not call the parent `CanEdit()`.
4. **Mode change:** When the mode switches into or out of Windowed Fullscreen, the setting resets to its default, applies, and broadcasts `OnSettingEditableStateChanged`.
5. **Monitor change:** When the monitor setting is applied, the list is rebuilt, `OnSettingPossibleValuesUpdated` is broadcast, and the resolution is applied again.
6. **Apply:** The current screen resolution is cached, then the selected one is set and `ApplySettings(false)` is called.
7. **Confirmation:** Only for user requests, a confirmation modal opens. `ResolutionChangeTimeout` (default `10` seconds) starts counting.
8. **Tick:** The setting ticks only while a confirmation is pending, including while the game is paused, but not in the editor. Accept closes the modal. Cancel or timeout restores the cached resolution and applies it.

<!-- TODO: verify the default bUserRequest argument of ULimenSetting::ApplySetting. If it is true, rollback, window-mode changes and monitor changes open a confirmation modal. In the timeout branch of Tick, the new modal would be hidden immediately and the old one left on screen -->

Other details:

* The first modal text always shows `10` seconds. Later frames show the real remaining time.
* `RHIGetAvailableResolutions` takes no monitor argument, so the rebuilt list is not necessarily specific to the selected monitor.
* The tracked window mode starts as Fullscreen, so applying a saved Windowed Fullscreen mode at load resets the resolution to its default.
* A second user request made while a confirmation is pending caches the unconfirmed resolution as the rollback target and opens another modal.
* The countdown text allows at most two integer digits.
* The modal subsystem is reached through `GetWorld()->GetGameInstance()` without null checks.
* A successful RHI call that returns no resolutions would call `Last()` on an empty list.

### Monitor

* `SetDefaults()` calls the parent, then rebuilds the list from Slate display metrics. Empty and duplicate identifiers are skipped. The primary monitor is the default, otherwise the first. It removes its earlier window-mode binding first, so it is safe to call repeatedly.
* `CanEdit()` requires Slate, more than one monitor, and the window-mode override.
* When `bAllowEditIfWindowed` is `false` (default `true`), the setting observes the window mode, evaluates it once immediately, and blocks editing while Windowed. It does not broadcast `OnSettingEditableStateChanged`, so refresh your UI yourself.
* `PostDataLoaded()` calls `ULimenSetting::PostDataLoaded()` directly. It restores the saved monitor if editing is allowed and the value is valid, otherwise it selects the default. It then applies.
* Apply moves the window to the top left of the monitor's work area, including when loading applies the monitor the window is already on. A missing monitor falls back to the primary, then the first. It does nothing in a commandlet, with `-RenderOffscreen`, when nothing can be rendered, or without a game viewport window.

With a single monitor, `CanEdit()` is `false`, so loading replaces a saved monitor with the default.

### VSync

Apply calls `SetVSyncEnabled` with the current toggle value, then `ApplySettings(true)`.

### FPS limit

`SetDefaults()` repairs a degenerate or unbounded `FPSRange` (default `30` to `360`), sets the value range to `0` through the upper bound, and sets the default to `60`. Apply floors the value. A floored value below the lower bound of `FPSRange` becomes `0`, which means unlimited. Any other value is clamped into `FPSRange`. It then calls `SetFrameRateLimit` and `ApplySettings(false)`.

With the default range, `30` limits the game to 30 frames per second, and `29.9` or less removes the limit.

The default of `60` is not adjusted to a custom `FPSRange`.

### Screen percentage

`SetDefaults()` sets the range `50` to `100`, the default `90`, and creates a console setting. Apply writes the current value to `r.ScreenPercentage`. Applying before `SetDefaults()` uses an invalid handle. The description text is empty.

### Teardown

The module does not restore the window mode, resolution, or console variables, and does not remove its delegate bindings. A modal that is open when the setting is destroyed is not closed by this module.

## Decoupling & Extension Points

* **Cross-setting reactions** use `GetItem` and `OnSettingApplied`, so a missing related setting only removes that reaction.
* **Window modes:** Set the `bUse...` flags or the `...OptionDisplayId` names in a subclass or Blueprint child.
* **Editor testing:** Set `bApplySettingInEditor` in a subclass or Blueprint child.
* **Text:** Override `ConfirmationModalTitle`, `ConfirmationModalText` (keep `{0}`), and the two monitor description formats.
* **FPS range:** Set `FPSRange` in a subclass or Blueprint child.

## Limitations & Edge Cases

* The resolution reactions to window-mode and monitor changes depend on those settings being in `SettingsList`.
* The reactions depend on the order in which the base classes apply values.
* The monitor setting does not call `ApplySettings` and does not persist through `UGameUserSettings`.
* `SetDefaults()` of the FPS limit and screen percentage settings appends to `ValueRange` on every call.
* The window-mode, VSync, and FPS settings assume `GEngine` and its user settings exist.

## Related
* [Quick Start: Display Settings](limen-graphic-settings-quickstart-display-settings.md)
* [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [Module Overview](limen-graphic-settings-overview.md)
