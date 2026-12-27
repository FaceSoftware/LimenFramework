# ULimenGraphicalSettingsSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Subsystems/LimenGraphicalSettingsSubsystem.h"` |
 **Inherits** | `ULimenModularSettingsSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This subsystem is the runtime owner and coordinator for the configured graphical setting objects. Its settings list comes from `ULimenGraphicalSettingsDeveloperSettings`; it creates each configured class as a child object, adds it to the modular settings collection, and initializes the collected settings after creation. Its save-data identifier is `GraphicSettings`.

The subsystem also bridges settings to the active player camera. When a non-null player controller is assigned, it adds the configured camera modifier to the controller's camera manager and binds the modifier back to this subsystem. Settings contribute post-process changes through `OnPostProcessSettingEvaluate`. It is not an options-menu UI; consumers query or subscribe to its setting instances and can obtain the active camera modifier.

## Properties

This class declares no public or protected data properties. Its public multicast delegates are documented under **Delegates & Events**.

## Functions

### `ULimenGraphicalSettingsSubsystem`
```cpp
ULimenGraphicalSettingsSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets the inherited save-data name to `GraphicSettings`.

### `ShouldCreateSubsystem`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** C++ only
* **Parameters:** `Outer` — the object that would own the subsystem; first passed to the base implementation.
* **Returns:** `false` when the base implementation rejects creation; otherwise returns the `bUseSubsystem` value in the default `ULimenGraphicalSettingsDeveloperSettings` object (or `false` if that object is unavailable).
* **Behavior:** Gates subsystem creation using both the inherited eligibility check and the project's graphical-settings developer configuration.

### `PlayerControllerChanged`
```cpp
virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
```
* **Specifiers:** C++ only
* **Parameters:** `NewPlayerController` — the controller now associated with the subsystem. A null value is passed to the base implementation and then returns without broadcasting this class's delegate.
* **Returns:** None.
* **Behavior:** Calls the base implementation, then for a non-null controller checks its camera manager and the configured modifier class. If both are usable, synchronously loads the class, adds a camera modifier, casts it to `ULimenGraphicalSettingsCameraModifier`, and binds it to this subsystem. Finally broadcasts `OnPlayerControllerChanged` with the non-null controller. The delegate still broadcasts if the camera manager or modifier setup is unavailable.

### `UseStorageInEditor`
```cpp
virtual bool UseStorageInEditor() const override;
```
* **Specifiers:** C++ only; compiled with `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** The configured `bEnableSavesInEditor` value, or `false` if default developer settings are unavailable.
* **Behavior:** Overrides the base storage decision for editor runs.

### `GetCameraModifier`
```cpp
ULimenGraphicalSettingsCameraModifier* GetCameraModifier() const;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** The currently held camera modifier, or `nullptr` if the weak reference is unset or expired.
* **Behavior:** Returns the weakly referenced modifier without creating one.

### `LoadDefaultSettingsList`
```cpp
virtual void LoadDefaultSettingsList() override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Caches the default developer settings, iterates its soft setting-class list, skips null entries after an ensure, synchronously loads each class, creates an instance owned by this subsystem, and adds it to the collection. It then invokes `InitializeSetting(this)` on every collected setting.

## Delegates & Events

| Name | Signature | When It Fires |
| :--- | :--- | :--- |
| `OnPostProcessSettingEvaluate` | `FPostProcessSettingsDelegate(FPostProcessSettings& OutSettings)` | The bound camera modifier broadcasts on each `ModifyPostProcess` evaluation while its weak subsystem reference is valid. Subscribers mutate the passed settings by reference. |
| `OnPlayerControllerChanged` | `FPlayerControllerChanged(APlayerController* PlayerController)` | At the end of `PlayerControllerChanged` for a non-null controller, after attempting to attach and bind the configured modifier. |

## Lifecycle & Usage Notes

Subsystem creation is conditional on developer settings, and settings are instantiated during the modular subsystem's default-list loading. The camera modifier is installed when a non-null player controller is associated; `GetCameraModifier()` is weakly held and may return null until that happens or after the modifier expires. In editor builds, persistence is controlled by `bEnableSavesInEditor`.

The public delegate members are native multicast delegates, not reflected Blueprint delegates. Consumers that subscribe with UObject-bound callbacks should remove their subscriptions with the owner's lifecycle. See [the subsystem system page](limen-graphic-settings-system-settings-subsystem.md) for the module-level flow.

## Related
* [Graphic Settings Subsystem](limen-graphic-settings-system-settings-subsystem.md)
* [Module Overview](limen-graphic-settings-overview.md)