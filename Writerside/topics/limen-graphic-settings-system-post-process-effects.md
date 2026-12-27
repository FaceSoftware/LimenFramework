# Post-Process Effects

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Entry Point** | `ULimenGraphicalSettingsCameraModifier`, `ULimenGraphicalSettingsSubsystem::OnPostProcessSettingEvaluate` |
 **Dependencies** | `LimenModularSettings` (public); `Engine`, `LimenCore` (private) |

## Overview & Problem Solved

Visual options such as brightness or motion blur must follow the player camera without requiring a post-process volume in every level. This system adds a camera modifier to the player camera. Each frame the modifier builds a fresh `FPostProcessSettings`, and every interested setting writes its own fields into it. Settings do not know about the camera, and the camera modifier does not know about the settings.

The depth-of-field setting is grouped here because it is a visual effect, but it does not use this pipeline. It writes to a `ULimenCameraComponent` on the pawn.

Global illumination also uses this pipeline. It is described in [Lighting and Ray Tracing](limen-graphic-settings-system-lighting-and-ray-tracing.md).

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenGraphicalSettingsCameraModifier`](limen-graphic-settings-api-ulimen-graphical-settings-camera-modifier.md) | `UCameraModifier` that resets the settings to `BasePostProcessSettings` and broadcasts the delegate. Not exported. |
 [`ULimenGraphicalSettingsSubsystem`](limen-graphic-settings-api-ulimen-graphical-settings-subsystem.md) | Attaches the modifier and owns `OnPostProcessSettingEvaluate`. |
 [`ULimenBrightnessSetting`](limen-graphic-settings-api-ulimen-brightness-setting.md) | Highlight and shadow gain from a [`FUserBrightnessData`](limen-graphic-settings-api-f-user-brightness-data.md) value. |
 [`ULimenMotionBlurSetting`](limen-graphic-settings-api-ulimen-motion-blur-setting.md) | Motion blur amount, `0` to `1`. |
 [`ULimenChromaticAberrationSetting`](limen-graphic-settings-api-ulimen-chromatic-aberration-setting.md) | Scene fringe intensity, `0` to `1`. |
 [`ULimenBlendableSetting`](limen-graphic-settings-api-ulimen-blendable-setting.md) | Toggles the weight of a blendable asset, such as a post-process material. |
 [`ULimenDynamicDepthOfFieldSetting`](limen-graphic-settings-api-ulimen-dynamic-depth-of-field-setting.md) | Toggles the dynamic depth-of-field flag on the pawn's camera component. |

## Lifecycle & Data Flow

### Initialization

1. Brightness, motion blur, chromatic aberration, and blendable settings bind to `OnPostProcessSettingEvaluate` in `SetDefaults()`.
2. When a player controller is assigned, the subsystem adds the modifier and calls `BindSubsystem`. See [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md).

### Runtime Execution

`ModifyPostProcess` does the following, in order:

1. Calls the parent implementation.
2. Replaces `PostProcessSettings` with `BasePostProcessSettings`. Anything the parent wrote is discarded.
3. Sets `PostProcessBlendWeight` to `1`.
4. If the subsystem is still valid, broadcasts `OnPostProcessSettingEvaluate`.

Only fields whose `bOverride_` flag is set take part in the engine's blend. Listener order is not guaranteed, so two listeners should not write the same field.

The post-process settings use the **applied** value of each setting. Changing the current value has no visual effect until the setting is applied.

### Setting behavior

| Setting | `DevelopmentName` | Range and default | What it writes each evaluation |
| :--- | :--- | :--- | :--- |
| Brightness | `setting_brightness` | `DefaultValue` of `1.0` / `1.0` | `ColorGainHighlights.W` = high tone, `ColorGainShadows.W` = low tone |
| Motion Blur | `setting_motionblur` | `0` to `1`, default `0.5` | `MotionBlurAmount` |
| Chromatic Aberration | `setting_chromaticaberration` | `0` to `1`, default `0.5` | `SceneFringeIntensity` |
| Blendable | `setting_blendable` | On / Off | `AddBlendable(BlendableAsset, 1 or 0)` |
| Depth of Field | `setting_ddof` | On / Off | Nothing |

### Brightness

`FUserBrightnessData` holds `HighToneValue` (default `1`, limits `0.5` to `2`) and `LowToneValue` (default `1`, limits `0` to `1.5`). Both values are `SaveGame`.

* `SetNewValue` returns `false` and logs an error when `CanEdit()` is `false` or `IsValueValid` fails. Otherwise it stores the whole struct as the current value, broadcasts `OnSettingUpdated`, and returns `true`.
* `IsValueValid` requires both numbers to be finite and within the inclusive limits of `DefaultValue`. The limit fields of the value you pass are not used for validation.
* `GetSettingValues` returns an empty array because the value is continuous.
* `SetDefaultValueImplementation` copies `DefaultValue` into the current value.
* `StoreAppliedValueFromCurrentValue` copies the current value into the saved applied value.
* `PostDataLoaded` copies the applied value back into the current value, then calls the base.
* `ApplySettingImplementation` is empty. The camera modifier picks up the applied value on its next evaluation.

The limit fields are stored along with the values even though they are not validated, so change a copy of `GetCurrentValue()` instead of building a new struct with different limits. The limits are not `SaveGame`.

### Motion blur and chromatic aberration

Both add `0` and `1` to `ValueRange` and set `DefaultSettingValue` to `0.5` in `SetDefaults()`. Motion blur shows one decimal and chromatic aberration shows two. Both assert with `check` that the value is in range while evaluating. Motion blur checks the applied value. Chromatic aberration checks the current value but writes the applied value.

Like brightness and blendables, both bind only when the owner is a `ULimenGraphicalSettingsSubsystem`.

### Blendable

`BlendableAsset` is an `EditAnywhere` object restricted to `BlendableInterface`. It has no default, so you must provide it in a subclass. The asset stays in the list in both states; only its weight changes between `1` and `0`. `ShouldReApplyOnPlayerControllerChange` returns `true`, and `ApplySettingImplementation` is empty.

In editor builds, a `check` asserts that the asset is not already in `WeightedBlendables`. It fails if two settings use the same asset, if a setting is bound twice, or if `BasePostProcessSettings` already contains the asset.

### Depth of field

`ApplySettingImplementation` gets the current player controller's pawn from the owning subsystem. If the pawn has a `ULimenCameraComponent`, it calls `SetDynamicDOFEnabled` with the current toggle state. Otherwise it does nothing. `ShouldReApplyOnPawnChange` returns `true`, so a new pawn receives the state.

The [`ULimenCameraComponent`](limen-core-api-limen-camera-component.md) documentation in `LimenCore` records that `GetCameraView` does not read this flag. If so, this setting has no visual effect with that camera component.

<!-- BUG: ULimenDynamicDepthOfFieldSetting sets a ULimenCameraComponent flag that is documented as not consumed by GetCameraView -->
<!-- TODO: verify against the current LimenCore source that the dynamic DOF flag is still unused -->

### Teardown

The module does not unbind its delegate listeners or remove the modifier. The listeners are bound with `AddUObject`, so a destroyed setting is not called.

## Decoupling & Extension Points

* **New effect:** Bind to `OnPostProcessSettingEvaluate` from any code, or create a `ULimenSetting` subclass that binds in `SetDefaults()`.
* **Baseline look:** Configure `BasePostProcessSettings` in a Blueprint child of the modifier and assign it to `CameraModifierClass`.
* **Blendable options:** Subclass `ULimenBlendableSetting` once per effect, each with its own `DevelopmentName`.
* **C++ limit:** The modifier class has no `LIMENGRAPHICSETTINGS_API`, so another C++ module cannot subclass it.

## Limitations & Edge Cases

* The delegate is broadcast every frame that the modifier runs. Keep listeners cheap.
* Effects need a player camera manager. Cameras that bypass it receive nothing.
* The brightness setting overrides the whole highlight and shadow gain vectors. Their color channels come from `BasePostProcessSettings`, which replaces gain color set by lower-priority volumes.
* `SetDefaults()` adds a new delegate binding on every call. A second call also appends to `ValueRange` again.

<!-- TODO: verify whether the base class calls SetDefaults more than once per setting -->

## Related
* [Quick Start: Post-Process Effects](limen-graphic-settings-quickstart-post-process-effects.md)
* [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [Module Overview](limen-graphic-settings-overview.md)
