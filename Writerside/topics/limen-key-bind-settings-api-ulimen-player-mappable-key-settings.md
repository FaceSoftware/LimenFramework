# ULimenPlayerMappableKeySettings

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "MappableKeySettings/LimenPlayerMappableKeySettings.h"` |
 **Inherits** | `UPlayerMappableKeySettings` |
 **Reflection** | `UCLASS(Blueprintable, BlueprintType)` |

## Purpose & Role

This subclass adds Limen-specific display and editability metadata to an Enhanced Input player-mappable key. When the runtime subsystem builds key-bind settings, it requires mapping metadata recognized as this class; mappings without compatible metadata are skipped with a warning. `ULimenKeyBind` reads the description and in-game editability flag, and honors the handling-type fields only when override is enabled.

Configure an instance on a player-mappable action-key mapping. This metadata object does not itself handle input, edit a key, or persist user settings.

## Properties

 Name | Type | Default | Specifiers | Description |
 :--- | :--- | :--- | :--- | :--- |
 `Description` | `FText` | Empty text | `EditAnywhere, BlueprintReadOnly, Category="Settings"` | User-facing explanation copied to the generated key-bind setting. |
 `bEditableInGame` | `bool` | `true` | `EditAnywhere, BlueprintReadOnly, Category="Settings"` | Controls the generated setting's key-bind-specific editability. |
 `bCanOverrideActionHandlingType` | `bool` | `false` | `EditAnywhere, BlueprintReadOnly, Category="Settings"` | Enables `ULimenKeyBind` to preserve and change `InputHandlingType`. |
 `InputHandlingType` | `EInputActionHandlingType` | `NotApplicable` | `EditAnywhere, BlueprintReadOnly, Category="Settings"` | Declares the action handling behavior and provides the initial value for an overridable setting. |

## Lifecycle & Usage Notes

The type has no additional methods or implementation-side lifecycle. The key-bind subsystem obtains it from each player-mappable mapping while creating settings. If the metadata is absent, that mapping does not receive a generated key-bind setting. `EInputActionHandlingType` is declared in the same header and has its own [API reference](limen-key-bind-settings-api-e-input-action-handling-type.md).

## Related
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)
* [Key Bindings Quick Start](limen-key-bind-settings-quickstart-key-bindings.md)
* [`ULimenKeyBind` API Reference](limen-key-bind-settings-api-ulimen-key-bind.md)