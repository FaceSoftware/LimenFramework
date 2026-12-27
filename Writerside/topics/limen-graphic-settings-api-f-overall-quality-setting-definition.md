# FOverallQualitySettingDefinition

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenOverallQualitySetting.h"` |
 **Inherits** | None |
 **Reflection** | `USTRUCT()` |

## Purpose & Role

This configuration struct pairs a selection identifier with the engine quality-level settings to apply for that preset. `ULimenOverallQualitySetting` owns a definition for each quality tier and maps the chosen ID to the corresponding `FBPQualityLevels` when applying the setting.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Id` | `FName` | Default `FName` | `EditAnywhere` | Identifier used by the quality setting's selection entry and lookup. |
| `QualityLevels` | `FBPQualityLevels` | Default-constructed quality levels | `EditAnywhere` | Engine quality-level values applied when this definition is selected. |

## Lifecycle & Usage Notes

The owning quality setting initializes the built-in tier definitions in its constructor, and its apply path converts the selected ID back to an enum before retrieving the matching quality values.

## Related
* [Rendering Quality](limen-graphic-settings-system-rendering-quality.md)
* [Overall Quality Setting API Reference](limen-graphic-settings-api-ulimen-overall-quality-setting.md)