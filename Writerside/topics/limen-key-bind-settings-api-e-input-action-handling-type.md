# EInputActionHandlingType

 | |
 :--- | :--- |
 **Module** | `LimenKeyBindSettings` |
 **Header** | `#include "MappableKeySettings/LimenPlayerMappableKeySettings.h"` |
 **Inherits** | None (scoped enum with underlying type `uint8`) |
 **Reflection** | `UENUM(BlueprintType)` |

## Purpose & Role

This enum represents how the game's key-bind UI describes the behavior of an input action. It is metadata carried by `ULimenPlayerMappableKeySettings`; this module stores and restores the selected enum value when the mapping metadata allows an override. The enum itself does not change Enhanced Input action behavior.

## Properties

This enum declares no properties.

## Values

 Name | Value | Description |
 :--- | :--- | :--- |
 `NotApplicable` | `0` (implicit) | No action-handling behavior is specified. |
 `Hold` | `1` (implicit) | The action is active while its input remains held. |
 `Toggle` | `2` (implicit) | Input toggles the action between active and inactive. |

## Lifecycle & Usage Notes

`ULimenPlayerMappableKeySettings::InputHandlingType` defaults to `NotApplicable`. Runtime editing and save restoration are performed by `ULimenKeyBind` only when `bCanOverrideActionHandlingType` is enabled on the mapping settings.

## Related
* [Key Bindings System](limen-key-bind-settings-system-key-bindings.md)
* [`ULimenPlayerMappableKeySettings` API Reference](limen-key-bind-settings-api-ulimen-player-mappable-key-settings.md)