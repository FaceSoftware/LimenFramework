# FLimenMaterialParameter::TAlwaysFalse

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | `std::false_type` |
| **Reflection** | Plain C++ struct template |

## Purpose & Role

`FLimenMaterialParameter::TAlwaysFalse<T>` is a nested compile-time false trait used to make unsupported material parameter type branches fail through `static_assert`. It is a different type from [`Limen::TAlwaysFalse<T>`](limen-core-api-t-always-false.md), which is declared in `Utils/LimenUtils.h`; this nested trait belongs to the material parameter implementation.

## Properties

There are no declared instance properties; the inherited `std::false_type::value` is always false.

## Functions

The struct declares no methods.

## Lifecycle & Usage Notes

The trait is used by `GetParameterType`, `Set`, and `Get` in [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md). The assertion in `Get` is currently outside the `if constexpr` branches, which makes every `Get<T>` instantiation fail, including supported types. This nested type has no runtime lifecycle.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`FLimenMaterialParameter`](limen-core-api-flimen-material-parameter.md)