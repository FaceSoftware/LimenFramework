# Lighting and Ray Tracing

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Entry Point** | The lighting setting classes, owned by `ULimenGraphicalSettingsSubsystem` |
 **Dependencies** | `LimenModularSettings` (public); `Engine`, `RHI`, `LimenCore` (private) |

## Overview & Problem Solved

Lighting options depend on each other and on the hardware. A choice between hardware and software Lumen tracing, for example, is meaningless while another global illumination method is active. This system keeps the related options consistent by having dependent settings listen to the settings they depend on.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenGlobalIlluminationSetting`](limen-graphic-settings-api-ulimen-global-illumination-setting.md) | Lumen, Screen-Space, or Disabled. Applied through the camera post-process pipeline. |
 [`ULimenRayTracingSetting`](limen-graphic-settings-api-ulimen-ray-tracing-setting.md) | On / Off for `r.RayTracing`. |
 [`ULimenHardwareRayTracingSetting`](limen-graphic-settings-api-ulimen-hardware-ray-tracing-setting.md) | Hardware or software tracing for Lumen (`r.Lumen.HardwareRayTracing`). |
 [`ULimenRayTracedShadowsSetting`](limen-graphic-settings-api-ulimen-ray-traced-shadows-setting.md) | On / Off for `r.MegaLights.Allowed`. |

| Setting | `DevelopmentName` | Category | Default |
| :--- | :--- | :--- | :--- |
| Global Illumination | `setting_gimode` | `Graphics` | Lumen |
| Ray-Tracing | `setting_rt` | `Ray-Tracing` | On if supported |
| Lumen Ray-Tracing | `setting_lumenhrt` | `Ray-Tracing` | Hardware if supported, else Software |
| Ray-Traced Shadows | `setting_rtshadows` | `Ray-Tracing` | On if supported |

Hardware support is read from `GRHIGlobals.RayTracing.Supported`.

```
Global Illumination ──OnSettingApplied──► Lumen Ray-Tracing
Ray-Tracing ─────────OnSettingApplied──► Lumen Ray-Tracing
Ray-Tracing ─────────OnSettingApplied──► Ray-Traced Shadows
```

## Lifecycle & Data Flow

### Initialization

* The global illumination setting binds to `OnPostProcessSettingEvaluate` in `SetDefaults()`.
* The ray tracing setting creates two console settings and refreshes its default.
* The Lumen ray tracing setting creates its console settings, then finds the ray tracing and global illumination settings and binds to their `OnSettingApplied`.
* The ray-traced shadows setting finds the ray tracing setting, binds to it, and creates its console settings.

The Lumen ray tracing and shadow settings require `ULimenGraphicalSettingsSubsystem` as their owner and do not test it for `null`.

### Global illumination

Every evaluation sets `DynamicGlobalIlluminationMethod` from the applied value, with its override flag. `GetAppliedGlobalIlluminationMethod()` returns `Lumen`, `ScreenSpace`, or `None`. An applied identifier that matches none of the three entries fails `check`.

### Ray tracing

`CanEdit()` requires the base class to allow it and the hardware to support ray tracing. Apply runs the console setting that matches the current identifier, writing `r.RayTracing`.

<!-- TODO: verify that r.RayTracing can be changed at runtime in the target engine version; it may need a restart -->

### Lumen ray tracing

The list starts with Software and Hardware. A third `Disabled` entry is added at runtime.

**When global illumination is applied:**

* If the method is Lumen, `Disabled` is removed. Only if it was present, the value becomes the default when ray tracing is on or the ray tracing setting is missing, otherwise Software.
* Otherwise `Disabled` is added and selected.

**When ray tracing is applied:**

* With a global illumination setting, the same Lumen test applies.
* Without one, the value becomes the default when ray tracing is on, otherwise Software.

Because of the "only if it was present" rule, turning ray tracing off while global illumination stays Lumen keeps a Hardware selection. Returning to Lumen from another method picks the default or Software, not the player's earlier choice.

Both handlers then apply the setting and recalculate editability. The setting is editable when ray tracing is on **or** global illumination is Lumen. `OnSettingEditableStateChanged` is broadcast. It does not test hardware support, so Hardware can be selected on unsupported machines.

<warning>

No console setting exists for the `Disabled` entry. When it is selected and applied, `ApplySettingImplementation` finds no match and fails `checkf`. In builds without that check, the null result is then dereferenced.

</warning>

<!-- BUG: ULimenHardwareRayTracingSetting has no console setting for NoneEntry, so applying it after GI leaves Lumen fails checkf -->
<!-- TODO: verify whether the base ApplySetting reaches ApplySettingImplementation for NoneEntry -->
<!-- TODO: verify the intended editability rule; the code uses OR between the ray tracing and Lumen conditions -->

### Ray-traced shadows

Apply writes `r.MegaLights.Allowed`. When the ray tracing setting is applied, this setting:

1. Temporarily allows editing.
2. Sets its own toggle to match ray tracing and applies with `bUserRequest` set to `false`.
3. Allows editing only when ray tracing is on.
4. Broadcasts `OnSettingEditableStateChanged`.

Step 2 overwrites the player's shadow choice every time ray tracing is applied. `CanEdit()` does not test hardware support directly.

<!-- TODO: verify that r.MegaLights.Allowed exists in the target engine version; Limen.uplugin names 5.3 -->
<!-- TODO: verify whether IsEnabled on ULimenToggleSetting reports the current or the applied value -->

### Teardown

The module does not remove its delegate bindings or restore console variables.

## Decoupling & Extension Points

* Each dependency is optional. If a related setting is not in `SettingsList`, that reaction is skipped.
* Other settings can bind to `OnSettingApplied` or call `GetAppliedGlobalIlluminationMethod()`.
* The entry identifiers are `EditAnywhere`, but the list is built in the constructor from generated identifiers. Changing an identifier alone breaks the match.

## Limitations & Edge Cases

* The reactions depend on the order in which values are applied at load.
* `GetAppliedGlobalIlluminationMethod()` and the post-process callback assert if no global illumination value has been applied yet.
* `SetDefaults()` adds bindings and console settings again on every call.
* The Lumen ray tracing and shadow settings crash if created outside the graphics subsystem.
* Global illumination needs the camera modifier to take effect.

<!-- TODO: verify the order in which the base subsystem loads and applies settings, and whether SetDefaults can run more than once -->

## Related
* [Quick Start: Lighting and Ray Tracing](limen-graphic-settings-quickstart-lighting-and-ray-tracing.md)
* [Post-Process Effects](limen-graphic-settings-system-post-process-effects.md)
* [Module Overview](limen-graphic-settings-overview.md)
