# Input Sensitivity

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Entry Point** | `ULimenSensitivitySetting` |
 **Dependencies** | `LimenModularSettings`, `EnhancedInput`, `Engine` |

## Overview & Problem Solved

A sensitivity option has to change how strongly one input moves the game, and it has to keep doing so when the player changes pawns. This setting stores a number and writes it into a **Scalar** modifier of the runtime mapping.

Use it for look or aim multipliers that can be expressed as one uniform scale. If you need separate X and Y values or an inverted axis on the same modifier, this class is not enough.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 [`ULimenSensitivitySetting`](limen-key-bind-settings-api-ulimen-sensitivity-setting.md) | Value setting bound to one Input Action. |
 `ULimenValueSetting` | External base class that holds the value, its range, and its default. |
 [`ULimenKeyBindSubsystem`](limen-key-bind-settings-api-ulimen-key-bind-subsystem.md) | Supplies the [runtime mapping context](limen-key-bind-settings-system-mapping-contexts.md). |
 `UInputModifierScalar` | Engine modifier that receives the value. |

| Member | C++ default |
| :--- | :--- |
| `DevelopmentName` | `setting_sensitivity` |
| `Category` | `Mouse` |
| `DisplayName` | `Mouse Sensitivity` |
| `Description` | `Multiplier for mouse movement.` |
| `DecimalsDisplayed` | `1` |
| `ValueRange` | `0` to `10` |
| `DefaultSettingValue` | `1` |
| `BoundInputAction` | `nullptr` |
| `bInputActionBoundToPlayerController` | `false` |

`BoundInputAction` and `bInputActionBoundToPlayerController` are protected `EditAnywhere` properties. Set them in a subclass, because the native class is bound to no action and has no effect.

<!-- TODO: verify that ValueRange is empty before the constructor appends 0 and 10 -->
<!-- TODO: verify that the base classes allow Blueprint subclasses of ULimenSensitivitySetting -->

## Lifecycle & Data Flow

### Initialization

1. The subsystem that lists the class in `SettingsList` creates and initializes it.
2. `SetDefaults` calls the parent, then finds the key-bind subsystem. It uses the owner if the owner is a `ULimenKeyBindSubsystem`. Otherwise it asks the owner's local player.
3. A `check` asserts that the key-bind subsystem exists.

### Runtime Execution

`ApplySettingImplementation` does the following:

1. Calls the parent.
2. Looks up the context for the current player controller if `bInputActionBoundToPlayerController` is `true`, otherwise for the current pawn.
3. Returns if there is no context or the context does not map `BoundInputAction`.
4. Finds the first mapping of the action that has a `UInputModifierScalar`.
5. Sets that modifier's `Scalar` to the current value on all three axes.
6. Requests a `Rebuild` of the control mappings and returns.

`ShouldReApplyOnPawnChange()` returns `true`.

<!-- TODO: verify that the base class applies the setting after loading and when the pawn changes -->

### Teardown

There is no cleanup. The modifier keeps the last value for as long as the object exists.

<!-- TODO: verify that modifiers are duplicated with the runtime context; otherwise this setting changes the modifier in the source asset -->

## Decoupling & Extension Points

* **Bind an action:** Create one subclass per option and set `BoundInputAction`.
* **Choose the context:** Use `bInputActionBoundToPlayerController`.
* **Host:** The setting can live in the key-bind `SettingsList` or in another modular settings subsystem of the same local player.
* **Change the behavior:** `SetDefaults`, `ShouldReApplyOnPawnChange`, and `ApplySettingImplementation` are virtual.

## Limitations & Edge Cases

* **Modifier location:** The Scalar modifier must be on the mapping in the context. Modifiers defined on the Input Action asset are not searched.
* **One mapping only:** If the action has several mappings with Scalar modifiers, such as mouse and gamepad, only the first one changes.
* **All axes are overwritten:** An authored value such as `(1, -1, 1)` becomes a uniform value, which removes the inversion.
* **Empty modifier entries:** The search calls `IsA` on each modifier without a null check. An unset entry on a mapping of the bound action crashes if the search reaches it before finding a Scalar modifier.

<!-- BUG: ULimenSensitivitySetting::ApplySettingImplementation dereferences null elements of Mapping.Modifiers -->

* **Silent no-op:** A missing pawn, context, action, or modifier produces no log message.
* **Required subsystem:** With `bUseSubsystem` set to `false`, `SetDefaults` fails its `check`, even when another subsystem hosts the setting.
* **Unchecked references:** `ApplySettingImplementation` relies on the subsystem cached in `SetDefaults` and on the Enhanced Input subsystem, without checking either.
* **Initialization order:** A host other than the key-bind subsystem needs the key-bind subsystem to exist already.

<!-- TODO: verify subsystem initialization order when another modular settings subsystem hosts this setting -->

* **Shared name:** Give every subclass a unique `DevelopmentName`.

## Related
* [Quick Start: Input Sensitivity](limen-key-bind-settings-quickstart-input-sensitivity.md)
* [Input Mapping Contexts](limen-key-bind-settings-system-mapping-contexts.md)
* [Module Overview](limen-key-bind-settings-overview.md)
