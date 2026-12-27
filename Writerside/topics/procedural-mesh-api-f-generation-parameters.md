# FGenerationParameters

| | |
| :--- | :--- |
| **Module** | `ProceduralMesh` |
| **Header** | `#include "Components/LimenMeshInstanceBuilder.h"` |
| **Inherits** | None (plain C++ struct) |
| **Reflection** | `USTRUCT()` |

## Purpose & Role

`FGenerationParameters` stores the corner coordinates and per-axis spacing settings used by `ULimenMeshInstanceBuilder` to define a generation volume. The builder constructs its `FBox` from `Origin` and `Length`, then uses the static mesh bounds plus the selected offset to determine grid spacing. `Length` is documented as the maximum corner, not an extent vector.

The struct also provides the offset-selection helpers used during point generation. It is a reflected native struct with editor-editable fields; its declaration does not use `BlueprintType`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Origin` | `FVector` | `FVector::ZeroVector` | `EditAnywhere` | Minimum corner passed to the builder's `FBox` constructor. |
| `Length` | `FVector` | `FVector::ZeroVector` | `EditAnywhere` | Maximum corner passed with `Origin` to construct the generation area. Despite its name, this is a corner coordinate rather than a precomputed size. |
| `MeshOffset` | `FVector` | `FVector::ZeroVector` | `EditAnywhere`, `meta=(ClampMin="0", EditCondition="!bRandomOffset")` | Fixed per-axis spacing offset added to the mesh's bounding-box dimensions when the builder calculates grid spacing. The metadata affects editor input; `GetOffset` returns the stored value directly. |
| `bRandomOffset` | `bool` | `false` | `EditAnywhere` | Selects random per-axis offsets in `GetOffset` instead of `MeshOffset`. |
| `RandomOffsetMax` | `FVector` | `FVector::ZeroVector` | `EditAnywhere`, `meta=(ClampMin="0", EditCondition="bRandomOffset")` | Per-axis upper bound supplied to the global random subsystem when a random offset is requested. |
| `RandomOffsetMin` | `FVector` | `FVector::ZeroVector` | `EditAnywhere`, `meta=(ClampMin="0", EditCondition="bRandomOffset")` | Per-axis lower bound supplied to the global random subsystem when a random offset is requested. |

## Functions

### `GetOffset`

```cpp
float GetOffset(EAxis::Type Axis) const;
```

* **Specifiers:** C++ only
* **Parameters:**
  * `Axis` — The axis to query. `X`, `Y`, and `Z` select the matching vector component; other values return zero.
* **Returns:** The corresponding `MeshOffset` component when `bRandomOffset` is false, or a random float when it is true.
* **Behavior:** In random mode, obtains `ULimenGlobalRandomStreamSubsystem::Get()` and calls `RandomFloatRange` with the selected `RandomOffsetMax` component first and `RandomOffsetMin` component second. The function does not check the subsystem pointer before calling it. In fixed mode it returns the selected component directly. An unrecognized axis returns `0.f` in either mode.

### `GetMaxOffset`

```cpp
FVector GetMaxOffset() const;
```

* **Specifiers:** C++ only
* **Parameters:** None.
* **Returns:** `RandomOffsetMax` when random offsets are enabled; otherwise `MeshOffset`.
* **Behavior:** Selects the vector used by `ULimenMeshInstanceBuilder` to add offset values to the static mesh dimensions while estimating grid spacing. It does not generate a random value.

## Lifecycle & Usage Notes

The builder reads these values when `StartSpawningInstances()` is called; changing them does not regenerate existing instances automatically. Random `GetOffset` calls draw from the global random stream and therefore participate in that subsystem's shared sequence. The builder uses `GetMaxOffset()` for spacing and calls `GetOffset()` while iterating grid coordinates.

## Related

* [Boundary Shell Generation](procedural-mesh-system-boundary-shell-generation.md)
* [Quick Start: Boundary Shell Generation](procedural-mesh-quickstart-boundary-shell-generation.md)
* [Random Mesh Scattering](procedural-mesh-system-random-mesh-scattering.md)
* [Quick Start: Random Mesh Scattering](procedural-mesh-quickstart-random-mesh-scattering.md)
* [ULimenMeshInstanceBuilder API](procedural-mesh-api-ulimen-mesh-instance-builder.md)