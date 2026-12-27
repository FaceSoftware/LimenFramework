# ULimenProceduralMap

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "Maps/LimenProceduralMap.h"` |
 **Inherits** | `UObject` |
 **Reflection** | `UCLASS(Abstract, NotBlueprintable, NotBlueprintType)` |

## Purpose & Role

`ULimenProceduralMap` is the abstract UObject base for generated map data. A concrete `ULimenMapAlgorithm` subclass selects a derived map class and populates an instance during generation; the builder retains that object as the data payload for one map ID. Concrete projects derive from this type to hold the generated representation needed later to build or destroy world content.

The base type intentionally has no fields, functions, serialization policy, or world-building behavior. It is not Blueprintable or directly instantiable; algorithm implementations provide a concrete C++ subclass through `GetGeneratedMapClass`.

## Properties

This class declares no public or protected properties.

## Functions

This class declares no public or protected methods.

## Lifecycle & Usage Notes

The algorithm creates the map object as a child of itself and retains it through generation. The builder then stores it with a strong UObject reference after successful generation. `DestroyMap` only removes built world content; it keeps the map data loaded. `UnloadMap` removes the instance and releases the builder's strong reference, subject to any other owning references.

```cpp
UCLASS()
class UMyGeneratedMap : public ULimenProceduralMap
{
    GENERATED_BODY()

public:
    UPROPERTY()
    TArray<FVector> GeneratedPoints;
};
```

The concrete data layout and ownership of any external resources are the derived class's responsibility; generation and builder callbacks may run across worker/game-thread boundaries, so only access generated state on a thread where its contents are safe.

## Related
* [Map Generation](procedural-maps-system-map-generation.md)
* [Quick Start: Map Generation](procedural-maps-quickstart-map-generation.md)
* [ULimenMapAlgorithm API](procedural-maps-api-ulimen-map-algorithm.md)
* [ALimenProceduralMapBuilder API](procedural-maps-api-alimen-procedural-map-builder.md)