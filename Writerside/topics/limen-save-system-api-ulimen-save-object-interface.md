# ULimenSaveObjectInterface

 | |
 :--- | :--- |
 **Module** | `LimenSaveSystem` |
 **Header** | `#include "Interfaces/LimenSaveObjectInterface.h"` |
 **Inherits** | `UInterface` |
 **Reflection** | `UINTERFACE()` |

## Purpose & Role

`ULimenSaveObjectInterface` is Unreal's reflected wrapper paired with the native `ILimenSaveObjectInterface` contract. Implementing classes inherit the `I` interface; this `UInterface` type supplies the reflection metadata, while the actual callbacks and identity method are declared on `ILimenSaveObjectInterface`.

This wrapper has no properties or callable functions of its own. It is not a save record or a serializer, and it does not cause an object to be collected or saved automatically. A `UCLASS` participates by inheriting and implementing `ILimenSaveObjectInterface`; the wrapper itself is not a direct base class for that implementation.

## Lifecycle & Usage Notes

The wrapper is metadata used by Unreal reflection. It is not instantiated directly. The paired native interface is consumed by `FObjectSaveData` and `FActorSaveData` when capturing or applying data. The interface declarations are native C++ virtual functions, not `UFUNCTION` events.

```cpp
#include "GameFramework/Actor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "MySaveableActor.generated.h"

UCLASS()
class AMySaveableActor : public AActor, public ILimenSaveObjectInterface
{
    GENERATED_BODY()

public:
    bool ShouldSaveData() const override { return true; }
    bool ShouldLoadData() const override { return true; }
    void PreDataSaved() override {}
    void PostDataSaved() override {}
    void PreDataLoaded() override {}
    void PostDataLoaded() override {}
    FName GetUniqueDeterministicId() const override { return FName(TEXT("example-id")); }
};
```

## Related
* [Object and Actor Serialization](limen-save-system-system-object-serialization.md)
* [Quick Start](limen-save-system-quickstart-object-serialization.md)
* [`ILimenSaveObjectInterface` API Reference](limen-save-system-api-ilimen-save-object-interface.md)