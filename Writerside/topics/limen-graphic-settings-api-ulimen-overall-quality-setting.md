# ULimenOverallQualitySetting

 | |
 :--- | :--- |
 **Module** | `LimenGraphicSettings` |
 **Header** | `#include "Settings/LimenOverallQualitySetting.h"` |
 **Inherits** | `ULimenSelectionSetting` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

This selection setting maps Low, Medium, High, Epic, and optionally Cinematic entries to complete engine scalability quality levels. It writes the selected values to `UGameUserSettings`, preserves the current resolution quality instead of changing it, applies and saves the settings, and can request an application restart after a user-initiated change when the engine's discard-unused-quality setting requires it.

Each preset is represented by an `FOverallQualitySettingDefinition`, combining the selection identifier and a `FBPQualityLevels` value. The constructor initializes `bUseCinematicQualityLevel` to false and initially adds only Low, Medium, High, and Epic. `SetDefaults` adds the Cinematic choice when the flag is true at that point.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `LowQualityLevels` | `FOverallQualitySettingDefinition` | Low ID and Low quality levels, except Shadow Quality is set to Medium | `EditAnywhere, Category="Overall Quality Setting"` | Preset applied for the Low entry. |
| `MediumQualityLevels` | `FOverallQualitySettingDefinition` | Medium ID and Medium levels | `EditAnywhere, Category="Overall Quality Setting"` | Preset applied for the Medium entry. |
| `HighQualityLevels` | `FOverallQualitySettingDefinition` | High ID and High levels | `EditAnywhere, Category="Overall Quality Setting"` | Preset applied for the High entry and the default selection. |
| `EpicQualityLevels` | `FOverallQualitySettingDefinition` | Epic ID and Epic levels | `EditAnywhere, Category="Overall Quality Setting"` | Preset applied for the Epic entry. |
| `bUseCinematicQualityLevel` | `bool` | `false` | `EditAnywhere, Category="Overall Quality Setting"` | When true at `SetDefaults`, causes the Cinematic preset entry to be included. |
| `CinematicQualityLevels` | `FOverallQualitySettingDefinition` | Cinematic ID and Cinematic levels | `EditAnywhere, Category="Overall Quality Setting", meta=(EditCondition="bUseCinematicQualityLevel")` | Quality definition used when the optional Cinematic tier is enabled. |
| `DiscardUnusedQualityCVarName` | `TCHAR[]` constexpr | `r.DiscardUnusedQuality` | `static constexpr` | Public constant naming the CVar checked to determine whether a restart prompt is needed after a user request. |

## Functions

### `ULimenOverallQualitySetting`
```cpp
ULimenOverallQualitySetting();
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Sets metadata, constructs and initializes Low/Medium/High/Epic/Cinematic definitions from their enum values, adjusts Low's shadow quality to Medium, defaults `bUseCinematicQualityLevel` to false, adds only Low/Medium/High/Epic selections, and defaults selection to High.

### `SetDefaults`
```cpp
virtual void SetDefaults() override;
```
* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Removes any existing selection with the Cinematic preset ID. If `bUseCinematicQualityLevel` is true, constructs a Cinematic entry using the configured ID and appends it. This override does not call the base implementation.

### `ApplySettingImplementation`
```cpp
virtual void ApplySettingImplementation(bool bUserRequest) override;
```
* **Specifiers:** C++ only; protected override
* **Parameters:** `bUserRequest` — whether the apply was initiated by a user; controls whether the restart-consent flow is considered.
* **Returns:** None.
* **Behavior:** Converts the current selection ID to `EBPQualityLevel`, retrieves the configured quality values, converts them to raw scalability settings, preserves the current resolution-quality value, assigns the result to `ScalabilityQuality`, applies with `ApplySettings(true)`, and saves. For user requests, checks `r.DiscardUnusedQuality`; if true and a modals subsystem is available, displays a restart consent modal. Accepted consent hides the modal and quits from editor builds or restarts the application in non-editor builds.

### `UnFormatQualitySetting`
```cpp
EBPQualityLevel UnFormatQualitySetting(const FName& SelectionId) const;
```
* **Specifiers:** C++ only; private helper
* **Parameters:** `SelectionId` — configured tier identifier.
* **Returns:** The matching Low/Medium/High/Epic/Cinematic enum.
* **Behavior:** Compares against each preset's `Id`; invokes `checkNoEntry()` for an unknown identifier and returns Low as the fallback expression.

### `GetDesiredQualityLevels`
```cpp
FBPQualityLevels GetDesiredQualityLevels(EBPQualityLevel Level) const;
```
* **Specifiers:** C++ only; private helper
* **Parameters:** `Level` — engine quality tier.
* **Returns:** The `QualityLevels` payload from the matching preset definition.
* **Behavior:** Switches over all five levels; an unexpected value triggers `checkNoEntry()` and returns the Low definition as fallback.

## Lifecycle & Usage Notes

The change is applied and saved immediately. Resolution quality is explicitly copied from the current engine scalability settings before applying. A restart prompt is conditional on both a user-initiated request and `r.DiscardUnusedQuality` being true; absence of the modal subsystem leaves the applied changes without a prompt. Set `bUseCinematicQualityLevel` before `SetDefaults` runs for the Cinematic entry to be included.

## Related
* [Rendering Quality](limen-graphic-settings-system-rendering-quality.md)
* [Quality Definition API Reference](limen-graphic-settings-api-f-overall-quality-setting-definition.md)