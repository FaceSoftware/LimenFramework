# FLimenDynamicParameter

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenDynamicParameter` describes one configurable value using an identifier, a user-facing label, a [`EDynamicParameterType`](limen-core-api-e-dynamic-parameter-type.md), and a string default. It is a metadata record rather than a runtime value container: the type field tells consuming settings or UI code how to interpret `DefaultValue`, but the struct does not parse or apply that string itself.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Id` | `FName` | `NAME_None` | `BlueprintReadWrite, EditAnywhere` | Identifier used by the consumer to distinguish this parameter. |
| `DisplayName` | `FText` | Empty text | `BlueprintReadWrite, EditAnywhere` | Localizable or user-facing label. |
| `Type` | `EDynamicParameterType` | `EDynamicParameterType::String` | `BlueprintReadWrite, EditAnywhere` | Indicates whether the string default represents a float, integer, or string. |
| `DefaultValue` | `FString` | Empty string | `BlueprintReadWrite, EditAnywhere` | Default value serialized as text; interpretation is left to the consumer. |

## Functions

The struct declares no explicit public or protected methods; it uses the generated default construction and member-wise value semantics.

## Lifecycle & Usage Notes

All four fields are reflected for editing and Blueprint access. No validation is performed when `Type` and `DefaultValue` are changed, so consumers should validate or parse the text when applying a setting.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)
* [`EDynamicParameterType`](limen-core-api-e-dynamic-parameter-type.md)