# FBPQualityLevels

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | `USTRUCT(DisplayName="Quality Levels")` |

## Purpose & Role

`FBPQualityLevels` is an editable value snapshot for Unreal's full scalability settings set. It can be initialized from one [`EBPQualityLevel`](limen-core-api-e-bp-quality-level.md) preset, converted to `Scalability::FQualityLevels` for engine APIs, or populated from that engine struct. It is used by graphics settings workflows that need to expose individual scalability groups instead of only one overall preset; it does not apply or save settings by itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ResolutionQuality` | `float` | `0.f` | `EditAnywhere` | Screen-percentage resolution quality. |
| `ViewDistanceQuality` | `int32` | `0` | `EditAnywhere` | View-distance scalability level. |
| `AntiAliasingQuality` | `int32` | `0` | `EditAnywhere` | Anti-aliasing scalability level. |
| `ShadowQuality` | `int32` | `0` | `EditAnywhere` | Shadow scalability level. |
| `GlobalIlluminationQuality` | `int32` | `0` | `EditAnywhere` | Global-illumination scalability level. |
| `ReflectionQuality` | `int32` | `0` | `EditAnywhere` | Reflection scalability level. |
| `PostProcessQuality` | `int32` | `0` | `EditAnywhere` | Post-processing scalability level. |
| `TextureQuality` | `int32` | `0` | `EditAnywhere` | Texture scalability level. |
| `EffectsQuality` | `int32` | `0` | `EditAnywhere` | Effects scalability level. |
| `FoliageQuality` | `int32` | `0` | `EditAnywhere` | Foliage scalability level. |
| `ShadingQuality` | `int32` | `0` | `EditAnywhere` | Shading scalability level. |
| `LandscapeQuality` | `int32` | `0` | `EditAnywhere` | Landscape scalability level. |

## Functions

### `FBPQualityLevels`
```cpp
FBPQualityLevels();
```
* **Specifiers:** C++ constructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes every quality field to zero.

### `MakeFromQualityLevel`
```cpp
static FBPQualityLevels MakeFromQualityLevel(const EBPQualityLevel Level);
```
* **Specifiers:** C++ static method.
* **Parameters:** `Level` — one of the five standard scalability levels.
* **Returns:** A value whose fields are populated by `Scalability::FQualityLevels::SetFromSingleQualityLevel` and copied into this wrapper.
* **Behavior:** Builds an engine quality-level struct from the preset, then delegates field transfer to `FromRawStruct`.

### `ToRawStruct`
```cpp
Scalability::FQualityLevels ToRawStruct() const;
```
* **Specifiers:** C++ const method.
* **Parameters:** None.
* **Returns:** A `Scalability::FQualityLevels` containing all twelve corresponding fields.
* **Behavior:** Copies each wrapper property to the matching engine property; it does not apply the values to game settings.

### `FromRawStruct`
```cpp
static FBPQualityLevels FromRawStruct(const Scalability::FQualityLevels& RawStruct);
```
* **Specifiers:** C++ static method.
* **Parameters:** `RawStruct` — source engine scalability settings.
* **Returns:** A wrapper populated field by field from the source.
* **Behavior:** Copies the resolution and eleven integer quality groups without additional range validation.

## Lifecycle & Usage Notes

This is a value struct with no UObject ownership or automatic settings persistence. The constructor's zero values are a default snapshot, not an engine-selected preset; use `MakeFromQualityLevel` when a preset is intended. The Limen graphics-settings plugin uses this struct as the contents of selectable overall-quality presets. The declaration has no `LIMENCORE_API` export macro; its inline methods are available from the header, but its generated reflection symbols are not exported for other modules.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`EBPQualityLevel`](limen-core-api-e-bp-quality-level.md)