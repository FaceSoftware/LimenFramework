# ULimenVolumeLevelSetting

 | |
 :--- | :--- |
 **Module** | `LimenAudioSettings` |
 **Header** | `#include "Settings/LimenVolumeLevelSetting.h"` |
 **Inherits** | `ULimenValueSetting` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ULimenVolumeLevelSetting` represents a normalized volume value and applies it to an optional Unreal `USoundClass` (directly or through a `USoundMix`) and an optional FMOD Studio bus. It is useful when one user-facing setting needs to control either audio backend or both. Sound Class routing and FMOD bus routing are independent: absence of one target does not prevent applying to the other.

The setting resolves its FMOD bus in `SetDefaults()`, then uses the resolved bus during application. The constructor's initial range is zero through one, with a default value of one.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `FmodBusPrefix` | `const FString` | `bus:/` | `public, static inline, C++ only` | Prefix used to form an FMOD Studio bus path when `FmodBusName` does not already contain it. |
| `SoundClass` | `TObjectPtr<USoundClass>` | `nullptr` | `EditDefaultsOnly, BlueprintReadOnly`, Category `Volume Level Setting` | Optional Unreal Sound Class whose `Properties.Volume` is assigned the current setting value. |
| `SoundMix` | `TObjectPtr<USoundMix>` | `nullptr` | `EditDefaultsOnly, BlueprintReadOnly`, Category `Volume Level Setting` | Optional Sound Mix used with `SoundClass`. When both are configured and a world is available, the apply method sets a class override and pushes this mix. |
| `FmodBusName` | `FString` | `bus:/` | `EditDefaultsOnly, BlueprintReadOnly`, Category `Volume Level Setting|FMOD` | FMOD bus name or path used during `SetDefaults()` to resolve the bus. An empty value disables bus lookup; the default prefix alone refers to the FMOD master bus. |
| `FmodBus` | `FMOD::Studio::Bus*` | `nullptr` | `private, C++ only` | Non-owning pointer to the FMOD bus resolved from `FmodBusName`. It is reset before each lookup and also cleared when the FMOD runtime is unavailable during apply. |

The constructor also sets inherited setting metadata and values: `DevelopmentName` to `setting_`, empty display name and category, `DecimalsDisplayed` to `2`, `ValueRange` to `[0, 1]`, and `DefaultSettingValue` to `1.0`.

## Functions

### `ULimenVolumeLevelSetting`

```cpp
ULimenVolumeLevelSetting();
```
* **Specifiers:** `C++ constructor`
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the inherited value-setting range and default described above, sets the default FMOD bus name to `bus:/`, and clears the resolved bus pointer.

### `PreDataSaved`

```cpp
virtual void PreDataSaved() override;
```
* **Specifiers:** `C++ only` public override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `Super::PreDataSaved()` and performs no additional work.

### `PostDataLoaded`

```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** `C++ only` public override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `Super::PostDataLoaded()` and performs no additional work.

### `SetDefaults`

```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** `C++ only` public override.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Calls `Super::SetDefaults()`, clears `FmodBus`, and, if `FmodBusName` is not empty, builds a full path by preserving the name when it contains `bus:/` or prefixing it otherwise. It obtains the FMOD runtime Studio system and returns if unavailable. If `getBus` fails, it clears the pointer and logs the FMOD error using the attempted path.

### `ShouldReApplyOnPlayerControllerChange`

```cpp
virtual bool ShouldReApplyOnPlayerControllerChange() const override;
```
* **Specifiers:** `C++ only` public override.
* **Parameters:** None.
* **Returns:** `true` when both `SoundMix` and `SoundClass` are configured, or when the parent implementation returns `true`; otherwise `false`.
* **Behavior:** Requests a re-apply after a player-controller change when Sound Mix routing is configured, so the setting can apply once a world is available. If that condition is false, it delegates to `Super::ShouldReApplyOnPlayerControllerChange()`.

### `ApplySettingImplementation`

```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** `C++ only` protected override.
* **Parameters:** `bUserRequest` — indicates whether the apply originated from a user request; this implementation does not inspect it.
* **Returns:** None.
* **Behavior:** Checks for the FMOD Studio module and runtime system; when unavailable, it clears the resolved bus pointer. If `FmodBus` is non-null, calls `setVolume(GetCurrentValue())`. If `SoundClass` is null, it returns after FMOD handling. If a Sound Class is configured without a Sound Mix, it assigns the value to `SoundClass->Properties.Volume`. If both are configured and `GetWorld()` is valid, it calls `SetSoundMixClassOverride` with the current value, pitch `1.0`, fade time `0.0`, and `bApplyToChildren=true`, then pushes the Sound Mix modifier. With a configured mix but no world, Unreal sound routing is skipped. The parent apply implementation is not called.

<!-- BUG: Every Sound Mix apply pushes the modifier, but this class never pops it; repeated applies can accumulate pushed mix modifiers. -->

## Lifecycle & Usage Notes

The FMOD bus pointer is resolved only by `SetDefaults()`. If the runtime system or target bus is unavailable during that call, later `ApplySettingImplementation()` calls do not retry lookup; they can still update the Sound Class. The default bus path is `bus:/`, so leaving the default name controls the FMOD master bus when lookup succeeds. A Sound Mix apply requires a valid world and pushes the modifier on each apply. The `FmodBus` pointer is a raw FMOD handle and is not a UObject reference.

## Related
* [Volume Levels](limen-audio-settings-system-volume-levels.md)
* [Quick Start](limen-audio-settings-quickstart-volume-levels.md)
* [Module Overview](limen-audio-settings-overview.md)