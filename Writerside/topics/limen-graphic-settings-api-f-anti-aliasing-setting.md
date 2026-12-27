# FAntiAliasingSetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenAntiAliasingSetting.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

This struct defines one anti-aliasing choice by pairing a displayable selection entry with console-variable assignments. `ULimenAntiAliasingSetting` stores one definition per supported method and builds selection entries and CVar handles from them during initialization.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Entry` | `FSelectionSettingEntry` | Default-constructed entry | `EditAnywhere, BlueprintReadOnly` | The displayed option and selection ID for this anti-aliasing method. |
| `CVars` | `TMap<FString, int32>` | Empty map | `EditAnywhere, BlueprintReadOnly` | Integer console-variable values applied when this entry is selected. |

## Lifecycle & Usage Notes

The owning setting initializes built-in values for Disabled, FXAA, MSAA, TAA, and TSR in its constructor, and later turns each configured CVar map into an application handle. Changes to a definition's CVar map are consumed during `SetDefaults`.

## Related
* [Rendering Quality](limen-graphic-settings-system-rendering-quality.md)
* [Anti-Aliasing Setting API Reference](limen-graphic-settings-api-ulimen-anti-aliasing-setting.md)