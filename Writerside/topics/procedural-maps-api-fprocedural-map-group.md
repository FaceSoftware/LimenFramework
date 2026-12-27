# FProceduralMapGroup

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "MapBuilders/LimenProceduralMapBuilder.h"` |
 **Inherits** | Plain C++ struct |
 **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FProceduralMapGroup` is a named collection of soft references to `UProceduralMapParameters` assets. A builder stores an array of groups and addresses a map by its group name and zero-based index. Keeping references soft allows the configured map assets to load on demand; the builder resolves the selected asset synchronously when a map is loaded.

The struct is a configuration record, not a loaded map instance. It does not enforce unique group names or validate its entries itself. `ALimenProceduralMapBuilder::BeginPlay` performs a null-reference check in editor builds, and `LoadMap` resolves the chosen entry.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `GroupName` | `FName` | Default-initialized `FName` | `EditDefaultsOnly, BlueprintReadOnly, Category = "Maps"` | Name used by the builder to locate this group. The implementation does not enforce uniqueness. |
| `GroupMaps` | `TArray<TSoftObjectPtr<UProceduralMapParameters>>` | Empty array by normal member initialization | `EditDefaultsOnly, BlueprintReadOnly, Category = "Maps"` | Soft parameter-asset references; each element is addressed by index and loaded synchronously by the builder. |

## Functions

### `operator==`
```cpp
bool operator==(const FName& InGroupName) const;
```
* **Specifiers:** C++ only.
* **Parameters:** `InGroupName` — group name to compare against.
* **Returns:** `true` when `GroupName == InGroupName`.
* **Behavior:** Compares only the group name; it does not inspect map entries. The builder uses this comparison to find a group by name.

## Lifecycle & Usage Notes

The builder's `DoesMapExist`, `GetCollectionMapCount`, and loading path all resolve the first group with the requested name. Duplicate names are not rejected, so later groups with the same name are unreachable through these lookups; use unique names to avoid ambiguity.

## Related
* [Map Lifecycle](procedural-maps-system-map-lifecycle.md)
* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)
* [ALimenProceduralMapBuilder API](procedural-maps-api-alimen-procedural-map-builder.md)
* [UProceduralMapParameters API](procedural-maps-api-u-procedural-map-parameters.md)