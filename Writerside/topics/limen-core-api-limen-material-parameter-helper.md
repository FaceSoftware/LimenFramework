# ULimenMaterialParameterHelper

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | `UBlueprintFunctionLibrary` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenMaterialParameterHelper` exposes Blueprint-callable setters for the scalar, vector/color, and texture alternatives in [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md). It is a stateless function library, not an object developers instantiate. Each function assigns its input into the matching parameter and returns that same parameter by reference to support chaining.

## Properties

The function library declares no public or protected properties or member variables.

## Functions

### `SetValueAsScalar`
```cpp
static FLimenMaterialParameter& SetValueAsScalar(FLimenMaterialParameter& InParameter, float Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")`.
* **Parameters:** `InParameter` — parameter to mutate; its type should be `Scalar`. `Value` — scalar to store.
* **Returns:** The same parameter by reference.
* **Behavior:** Assigns `Value` through the parameter's value-assignment operator, then returns `InParameter`.

### `SetValueAsVector`
```cpp
static FLimenMaterialParameter& SetValueAsVector(FLimenMaterialParameter& InParameter, FLinearColor Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")`.
* **Parameters:** `InParameter` — parameter to mutate; its type should be `Vector`. `Value` — `FLinearColor` to store.
* **Returns:** The same parameter by reference.
* **Behavior:** Assigns `Value` through the parameter's value-assignment operator, then returns `InParameter`.

### `SetValueAsTexture`
```cpp
static FLimenMaterialParameter& SetValueAsTexture(FLimenMaterialParameter& InParameter, UTexture* Value);
```
* **Specifiers:** `UFUNCTION(BlueprintCallable, Category="Limen Material Parameter")`.
* **Parameters:** `InParameter` — parameter to mutate; its type should be `Texture`. `Value` — texture reference to store; null is accepted by the assignment path.
* **Returns:** The same parameter by reference.
* **Behavior:** Assigns `Value` through the parameter's value-assignment operator, then returns `InParameter`.

## Lifecycle & Usage Notes

The `.cpp` implementations are thin wrappers around `FLimenMaterialParameter::operator=` and do not change the parameter's `Type`. Construct or configure the value with the matching type before calling these functions; the underlying `Set` emits an ensure for a mismatched tag but still writes the slot. This `UCLASS` is not marked `LIMENCORE_API`, so its compiled helper functions are not exported for use from other modules.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md)