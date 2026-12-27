# ULimenKeyBindSubsystem

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Subsystems/LimenKeyBindSubsystem.h"` |
 **Inherits** | `ULimenModularSettingsSubsystem` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenKeyBindSubsystem` loads the configured player-controller and pawn Input Mapping Contexts, creates transient runtime duplicates, and exposes class- and instance-based lookup. It also builds modular settings for each eligible player-mappable key and broadcasts applied key mapping updates for local-player consumers.

This subsystem is the runtime boundary between `ULimenKeyBindDeveloperSettings` configuration, the modular setting objects, and consumers that apply mapping contexts. It is created only when the inherited `bUseSubsystem` setting is enabled. Runtime mapping copies are retained strongly by this subsystem and exposed through weak references in its class maps.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `OnKeyBindUpdate` | `FKeyBindUpdate` | Empty native multicast delegate | C++ member | Broadcasts an applied mapping to subscribed consumers. |

## Functions

### `ULimenKeyBindSubsystem`
```cpp
ULimenKeyBindSubsystem();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Sets the inherited save-data name to `InputSettings`.

### `ShouldCreateSubsystem`
```cpp
virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
```
* **Specifiers:** `USubsystem` override
* **Parameters:** `Outer` — Object for which Unreal is considering subsystem creation.
* **Returns:** `false` if the parent rejects creation; otherwise returns `ULimenKeyBindDeveloperSettings::bUseSubsystem`.
* **Behavior:** Applies the parent subsystem policy before consulting the key-bind developer setting.

### `Initialize`
```cpp
virtual void Initialize(FSubsystemCollectionBase& Collection) override;
```
* **Specifiers:** `USubsystem` override
* **Parameters:** `Collection` — Unreal subsystem dependency collection.
* **Returns:** Nothing.
* **Behavior:** Caches the default developer settings, synchronously loads each configured player and pawn mapping context, and logs and skips failed loads. For each loaded asset it creates a transient duplicate owned by this subsystem, retains a strong pointer, and adds a weak pointer to the corresponding class map. It then calls the parent initializer, which continues modular-settings setup.

### `Deinitialize`
```cpp
virtual void Deinitialize() override;
```
* **Specifiers:** `USubsystem` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the parent deinitializer, then empties the strong references that retain runtime context duplicates.

### `UseStorageInEditor`
```cpp
virtual bool UseStorageInEditor() const override;
```
* **Specifiers:** `ULimenModularSettingsSubsystem` override; available under `WITH_EDITOR`
* **Parameters:** None.
* **Returns:** `true` when the developer settings object exists and `bEnableSavesInEditor` is true.
* **Behavior:** Uses the key-bind developer setting rather than the parent implementation to determine whether editor storage is enabled.

### `GetPlayerInputMappingContext<T>`
```cpp
template<typename T>
UInputMappingContext* GetPlayerInputMappingContext() const;
```
* **Specifiers:** C++ template
* **Parameters:** `T` — Must derive from `APlayerController` (`static_assert`).
* **Returns:** The best matching configured player mapping context, or `nullptr` when none matches.
* **Behavior:** Forwards `T::StaticClass()` to the class-based lookup.

### `GetPawnInputMappingContext<T>`
```cpp
template<typename T>
UInputMappingContext* GetPawnInputMappingContext() const;
```
* **Specifiers:** C++ template
* **Parameters:** `T` — Must derive from `APawn` (`static_assert`).
* **Returns:** The best matching configured pawn mapping context, or `nullptr` when none matches.
* **Behavior:** Forwards `T::StaticClass()` to the class-based lookup.

### `GetPlayerInputMappingContext`
```cpp
UInputMappingContext* GetPlayerInputMappingContext(const APlayerController* PlayerController) const;
```
* **Specifiers:** C++ only
* **Parameters:** `PlayerController` — Controller instance to resolve; may be null.
* **Returns:** `nullptr` for null or no matching class; otherwise the best matching runtime context.
* **Behavior:** Resolves the instance class and delegates to class-based lookup.

### `GetPawnInputMappingContext`
```cpp
UInputMappingContext* GetPawnInputMappingContext(const APawn* Pawn) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Pawn` — Pawn instance to resolve; may be null.
* **Returns:** `nullptr` for null or no matching class; otherwise the best matching runtime context.
* **Behavior:** Resolves the instance class and delegates to class-based lookup.

### `GetPlayerInputMappingContext`
```cpp
UInputMappingContext* GetPlayerInputMappingContext(const TSubclassOf<APlayerController>& PlayerControllerClass) const;
```
* **Specifiers:** C++ only
* **Parameters:** `PlayerControllerClass` — Controller class to match; may be null.
* **Returns:** The runtime context for the most specific configured class that is a superclass of the requested class, or `nullptr` if no valid entry matches.
* **Behavior:** Synchronously loads configured class keys, ignores invalid classes and contexts, and keeps a candidate when it is a superclass of the requested class and more derived than the previous candidate.

### `GetPawnInputMappingContext`
```cpp
UInputMappingContext* GetPawnInputMappingContext(const TSubclassOf<APawn>& Pawn) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Pawn` — Pawn class to match; may be null.
* **Returns:** The runtime context for the most specific configured class that is a superclass of the requested class, or `nullptr` if no valid entry matches.
* **Behavior:** Applies the same most-specific matching rule as the player-controller overload.

### `GetInputMappingByAction`
```cpp
UInputMappingContext* GetInputMappingByAction(const UInputAction* Action) const;
```
* **Specifiers:** C++ only
* **Parameters:** `Action` — Input action to search for; may be null.
* **Returns:** The first runtime context containing a mapping for the action, or `nullptr` for null/unmapped actions.
* **Behavior:** Searches retained runtime contexts in array order and returns the first context with a matching mapping.

### `FindActionKeyMappingByAction`
```cpp
FEnhancedActionKeyMapping* FindActionKeyMappingByAction(const UInputAction* Action);
```
* **Specifiers:** C++ only
* **Parameters:** `Action` — Input action to find; may be null.
* **Returns:** A mutable pointer to the first mapping for the action, or `nullptr` when null or absent.
* **Behavior:** Searches mapping contexts in retained order and returns a pointer to the mapping stored in the matching context.

### `GetActionKeyMappingByAction`
```cpp
FEnhancedActionKeyMapping& GetActionKeyMappingByAction(const UInputAction* Action);
```
* **Specifiers:** C++ only
* **Parameters:** `Action` — Input action to find.
* **Returns:** A reference to the first matching mutable mapping; on a miss, a reference to a shared static empty mapping.
* **Behavior:** Returns `FindActionKeyMappingByAction` when found. Otherwise emits an `ensure`, resets the static fallback to a default mapping, and returns it. The fallback is not part of any runtime context.

### `SetActionKeyMappingByAction`
```cpp
bool SetActionKeyMappingByAction(
    const UInputAction* Action,
    const FEnhancedActionKeyMapping& InActionKeyMapping);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `Action` — Action whose existing mapping should be replaced; must be non-null.
  * `InActionKeyMapping` — Replacement mapping; its `Action` must equal `Action`.
* **Returns:** `true` if the first existing mapping for the action is replaced; `false` for invalid/mismatched arguments or when no mapping exists.
* **Behavior:** Replaces the first matching mapping in the runtime contexts. It does not itself request a control-mapping rebuild or broadcast `OnKeyBindUpdate`.

### `LoadDefaultSettingsList`
```cpp
virtual void LoadDefaultSettingsList() override;
```
* **Specifiers:** `ULimenModularSettingsSubsystem` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Iterates configured extra setting classes, skipping null references and logging classes that fail to load, then creates, initializes, and adds each loaded setting. It then scans every runtime context: only player-mappable entries with `ULimenPlayerMappableKeySettings` metadata produce a new `ULimenKeyBind`; missing metadata is warned and skipped. Each generated key-bind setting is connected to the applied-setting callback and added. The function does not call the parent's default-list loader.

## Delegates & Events

 Name | Signature | When It Fires |
 :--- | :--- | :--- |
 `OnKeyBindUpdate` | `FKeyBindUpdate(const FEnhancedActionKeyMapping& ActionKeyMapping)` | After a `ULimenKeyBind` setting is applied; the callback fetches its applied mapping, checks that its action is non-null, then broadcasts it. |

## Lifecycle & Usage Notes

The subsystem captures `ULimenKeyBindDeveloperSettings` and duplicates configured contexts during `Initialize`; failures to load configured assets are logged and skipped. The duplicate assets are retained strongly until `Deinitialize`, while class lookup maps hold weak pointers. Class lookups favor the most-derived configured ancestor, and action searches return the first match in the retained context order.

Extra `SettingsList` classes are initialized without a live mapping pointer. A `ULimenKeyBind` added that way can therefore reach the unguarded pointer dereference in `ApplySettingImplementation`; use that setting type only when it has a mapped-key initialization path. Also, `GetActionKeyMappingByAction`'s missing-action fallback is a shared mutable static object, not a safe stand-in for a mapping in the subsystem.

## Related
* [Input Mapping Contexts System](limen-key-bind-settings-system-mapping-contexts.md)
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)
* [Input Mapping Contexts Quick Start](limen-key-bind-settings-quickstart-mapping-contexts.md)
* [Key Bindings Quick Start](limen-key-bind-settings-quickstart-key-bindings.md)
* [`ULimenKeyBindDeveloperSettings` API Reference](limen-key-bind-settings-api-ulimen-key-bind-developer-settings.md)
* [`ULimenInputBindingsLocalPlayerSubsystem` API Reference](limen-key-bind-settings-api-ulimen-input-bindings-local-player-subsystem.md)