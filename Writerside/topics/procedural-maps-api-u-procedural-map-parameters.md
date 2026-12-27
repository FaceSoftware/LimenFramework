# UProceduralMapParameters

 | |
 :--- | :--- |
 **Module** | `ProceduralMaps` |
 **Header** | `#include "DataAssets/ProceduralMapParameters.h"` |
 **Inherits** | `UDataAsset` |
 **Reflection** | `UCLASS()` |

## Purpose & Role

`UProceduralMapParameters` is the configuration asset used by the procedural map builder to select the generation algorithm and the actor class responsible for managing a built map. Each entry in a builder's map group points to one of these assets. The asset is a C++ extension point: it currently declares no editable properties, and subclasses can override its virtual class-selection functions to provide project-specific algorithm and manager types.

The base implementation selects `ULimenMapAlgorithm` and `ALimenProceduralMapManager`. The builder validates the selected algorithm before creating it and asks for the manager class when a loaded map begins building. Supply a concrete algorithm subclass through an override; the base algorithm itself does not implement a generated map type or generator.

## Properties

This class declares no public or protected properties.

## Functions

### `GetManagerClass`
```cpp
virtual TSubclassOf<ALimenProceduralMapManager> GetManagerClass() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** `ALimenProceduralMapManager::StaticClass()` in this implementation.
* **Behavior:** The builder uses the returned class to spawn the per-map manager actor in `MapBeginBuild`. Override it to choose a manager subclass; a null class results in no manager being spawned, and the base builder later requires a manager to proceed with a build.

### `GetGenerationAlgorithm`
```cpp
virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const;
```
* **Specifiers:** C++ only; virtual.
* **Parameters:** None.
* **Returns:** `ULimenMapAlgorithm::StaticClass()` in this implementation.
* **Behavior:** Returns the algorithm class used by the builder to generate the map data. The builder rejects a null, base, abstract, deprecated, or superseded algorithm class before starting generation. Override this method to return the concrete implementation that creates your map data.

## Lifecycle & Usage Notes

The builder loads the configured soft reference synchronously when `LoadMap` is requested, then retains the parameters asset for the lifetime of that loaded map instance. In editor builds it validates the asset before generation. The base class has no constructor setup, properties, or state of its own.

```cpp
UCLASS()
class UMyMapParameters : public UProceduralMapParameters
{
    GENERATED_BODY()

public:
    virtual TSubclassOf<ULimenMapAlgorithm> GetGenerationAlgorithm() const override;
    virtual TSubclassOf<ALimenProceduralMapManager> GetManagerClass() const override;
};
```

## Related
* [Map Generation](procedural-maps-system-map-generation.md)
* [Quick Start: Map Generation](procedural-maps-quickstart-map-generation.md)
* [Map Lifecycle](procedural-maps-system-map-lifecycle.md)
* [Quick Start: Map Lifecycle](procedural-maps-quickstart-map-lifecycle.md)