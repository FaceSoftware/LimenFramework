# TAlwaysFalse

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/LimenUtils.h"` |
| **Inherits** | `std::false_type` |
| **Reflection** | Plain C++ struct template |

## Purpose & Role

`Limen::TAlwaysFalse<T>` is a compile-time false type trait. It is intended for dependent `static_assert` branches in templates: because its value depends on `T`, the assertion is evaluated only when that unsupported template branch is instantiated. It carries no runtime data and is not a general validation mechanism.

## Properties

There are no declared instance properties; the inherited `std::false_type::value` is always false.

## Functions

The struct declares no methods.

## Lifecycle & Usage Notes

The type is evaluated entirely at compile time and has no UObject, threading, or runtime lifecycle. Use it from a template-dependent branch such as `static_assert(Limen::TAlwaysFalse<T>::value, "Unsupported type")`.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)