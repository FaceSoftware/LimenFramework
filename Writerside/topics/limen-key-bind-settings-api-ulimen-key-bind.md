# ULimenKeyBind

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "Settings/LimenKeyBind.h"` |
 **Inherits** | `ULimenSetting`; implements `Limen::ModularSettings::TLimenSettingInterface<FEnhancedActionKeyMapping>` |
 **Reflection** | `UCLASS(Blueprintable)` |

## Purpose & Role

`ULimenKeyBind` represents one player-mappable Enhanced Input action-key mapping as a modular setting. It maintains a current mapping copy for unapplied edits, a saved snapshot of the applied mapping, and a default mapping used by reset behavior. The associated live mapping is changed only when the setting applies its current value, after which Enhanced Input control mappings are requested to rebuild.

The key-bind subsystem creates one instance for each player-mappable mapping with `ULimenPlayerMappableKeySettings` metadata. The setting derives its name, display label, category, description, and editability from that metadata. It is not a general mapping-context editor: a proposed value must use the same action as the original mapping.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `bCanEdit` | `bool` | `false` in the constructor; replaced from mapping metadata during initialization | `EditAnywhere, Category="Keybind Setting"` | Key-bind-specific editability; `CanEdit` also requires the parent setting to allow editing. |
 `RebuiltMappingContextOptions` | `FModifyContextOptions` | Default-constructed | `EditAnywhere, Category="Keybind Setting"` | Options passed to Enhanced Input when requesting a mapping rebuild after apply. |
 `RebuiltMappingContextType` | `EInputMappingRebuildType` | `RebuildWithFlush` | `EditAnywhere, Category="Keybind Setting"` | Rebuild policy passed with the context options after apply. |

## Functions

### `ULimenKeyBind`
```cpp
ULimenKeyBind();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Initializes the base setting labels and description, starts with editing disabled and no active mapping pointer, sets handling type to `NotApplicable`, and selects `RebuildWithFlush` as the mapping rebuild type.

### `Serialize`
```cpp
virtual void Serialize(FArchive& Ar) override;
```
* **Specifiers:** `UObject`/setting override
* **Parameters:** `Ar` — Archive used by the parent setting and saved mapping wrapper.
* **Returns:** Nothing.
* **Behavior:** Serializes the base setting, then serializes `AppliedKeyMappingCopy` using its custom key-name serialization.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Calls the parent implementation. If the configured default mapping has no action, logs an error and returns; it does not otherwise modify the mapping in this method.

### `CanEdit`
```cpp
virtual bool CanEdit() const override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** `true` only when both the parent setting and `bCanEdit` allow edits.
* **Behavior:** Combines the parent editability rule with the player-mappable setting's in-game editability.

### `PostDataLoaded`
```cpp
virtual void PostDataLoaded() override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Copies `AppliedKeyMappingCopy` to the current mapping. If the mapping has Limen metadata and permits handling-type overrides, restores `SavedInputHandlingType` into that metadata, then calls the parent implementation.

### `InitializeSetting`
```cpp
void InitializeSetting(
    ULimenModularSettingsSubsystem* InOwnerSubsystem,
    FEnhancedActionKeyMapping* InActionKeyMapping);
```
* **Specifiers:** C++ only
* **Parameters:**
  * `InOwnerSubsystem` — Modular settings subsystem that will own this setting.
  * `InActionKeyMapping` — Live player-mappable mapping represented by this setting; must be non-null and player-mappable.
* **Returns:** Nothing.
* **Behavior:** Checks `IsPlayerMappable()`, then retrieves `ULimenPlayerMappableKeySettings`. If that metadata is absent, returns without initialization. Otherwise copies mapping display metadata, description, and editability, records an overridable handling type when enabled, stores the live pointer and default mapping, then initializes the parent setting.

### `SetInputActionHandlingType`
```cpp
void SetInputActionHandlingType(const EInputActionHandlingType NewType);
```
* **Specifiers:** C++ only
* **Parameters:** `NewType` — Handling value to assign when the mapping allows overrides.
* **Returns:** Nothing.
* **Behavior:** Does nothing if Limen key settings are absent, override is disabled, or the value is unchanged. Otherwise updates the current mapping's metadata and the saved handling type.

### `SetNewValue`
```cpp
virtual bool SetNewValue(const FEnhancedActionKeyMapping& NewValue) override;
```
* **Specifiers:** `TLimenSettingInterface<FEnhancedActionKeyMapping>` override
* **Parameters:** `NewValue` — Candidate complete mapping.
* **Returns:** `false` when editing is disallowed or the mapping is invalid; otherwise stores it, broadcasts `OnSettingUpdated`, and returns `true`.
* **Behavior:** Validates before copying the candidate into `CurrentKeyMappingCopy`. If the candidate's metadata enables a handling-type override, updates the saved handling type as well. A rejected value is logged.

### `IsValueValid`
```cpp
virtual bool IsValueValid(const FEnhancedActionKeyMapping& Test) override;
```
* **Specifiers:** `TLimenSettingInterface<FEnhancedActionKeyMapping>` override
* **Parameters:** `Test` — Candidate mapping to validate.
* **Returns:** `true` only if its key is not `EKeys::Invalid`, its action is non-null, and its action equals the default mapping's action.
* **Behavior:** Prevents replacing this setting with a mapping for another action.

### `GetSettingValues`
```cpp
virtual const TArray<FEnhancedActionKeyMapping>& GetSettingValues() const & override final;
```
* **Specifiers:** `TLimenSettingInterface<FEnhancedActionKeyMapping>` override, `final`
* **Parameters:** None.
* **Returns:** A reference to a static empty array.
* **Behavior:** Key mappings are edited as complete values rather than chosen from a predefined list.

### `GetCurrentValue`
```cpp
virtual FEnhancedActionKeyMapping GetCurrentValue() const override final;
```
* **Specifiers:** `TLimenSettingInterface<FEnhancedActionKeyMapping>` override, `final`
* **Parameters:** None.
* **Returns:** A copy of the current mapping, including edits that have not yet been applied.

### `GetAppliedValue`
```cpp
virtual FEnhancedActionKeyMapping GetAppliedValue() const override final;
```
* **Specifiers:** `TLimenSettingInterface<FEnhancedActionKeyMapping>` override, `final`
* **Parameters:** None.
* **Returns:** A copy of the mapping last stored as applied.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(const bool bUserRequest) override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** `bUserRequest` — Passed by the base setting contract; this implementation does not use it.
* **Returns:** Nothing.
* **Behavior:** Assigns `CurrentKeyMappingCopy` through `ActiveKeyMappingPtr`, obtains the owner's local player's `UEnhancedInputLocalPlayerSubsystem` and checks it, then requests a control-mapping rebuild using `RebuiltMappingContextOptions` and `RebuiltMappingContextType`. It does not call the base apply implementation.

### `StoreAppliedValueFromCurrentValue`
```cpp
virtual void StoreAppliedValueFromCurrentValue() override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Copies the mapping currently referenced by `ActiveKeyMappingPtr` into `AppliedKeyMappingCopy`.

### `SetDefaultValueImplementation`
```cpp
virtual void SetDefaultValueImplementation() override;
```
* **Specifiers:** `ULimenSetting` override
* **Parameters:** None.
* **Returns:** Nothing.
* **Behavior:** Replaces `CurrentKeyMappingCopy` with a saveable copy of `DefaultKeyMappingCopy`; it does not directly apply that value to the live mapping.

## Delegates & Events

The class declares no delegates of its own. Accepted `SetNewValue` calls broadcast the inherited `OnSettingUpdated` event; the subsystem listens for the setting's applied notification to broadcast `OnKeyBindUpdate`.

## Lifecycle & Usage Notes

The subsystem creates and initializes each setting with a pointer into its duplicated runtime mapping context. That pointer must remain valid while the setting can apply or store values. The default mapping is captured during initialization; reset changes the current copy, and applying is a separate operation. `FSaveableEnhancedActionKeyMapping` supplies the saved applied-key representation.

<!-- BUG: Settings created from the inherited SettingsList have no active mapping pointer; ApplySettingImplementation dereferences ActiveKeyMappingPtr without checking it. -->

## Related
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)
* [Key Bindings Quick Start](limen-key-bind-settings-quickstart-key-bindings.md)
* [`FSaveableEnhancedActionKeyMapping` API Reference](limen-key-bind-settings-api-f-saveable-enhanced-action-key-mapping.md)
* [`ULimenPlayerMappableKeySettings` API Reference](limen-key-bind-settings-api-ulimen-player-mappable-key-settings.md)