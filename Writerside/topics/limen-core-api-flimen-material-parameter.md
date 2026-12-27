# FLimenMaterialParameter

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/BlueprintUtils.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | `USTRUCT(DisplayName="FMaterialParameter", BlueprintType)` |

## Purpose & Role

`FLimenMaterialParameter` stores one named scalar, vector/color, or texture value and can apply it to a `UMaterialInstanceDynamic`. Its type tag determines which storage member is meaningful and which `Set*ParameterValue` call is used. It is a value type that can be assembled in C++ or edited through reflected properties; it does not look up material parameters or create a dynamic material instance.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Name` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadWrite` | Material parameter name passed to the dynamic material setter. |
| `Type` | `ELimenMaterialParameterType` | `Scalar` | `EditAnywhere, BlueprintReadWrite` | Determines which value slot is used. |
| `Scalar` | `float` | `0.f` | `EditAnywhere, BlueprintReadWrite, EditConditionHides` when `Type == Scalar` | Scalar parameter value. |
| `Vector` | `FLinearColor` | `FLinearColor::Transparent` | `EditAnywhere, BlueprintReadWrite, EditConditionHides` when `Type == Vector` | Vector/color storage. `FColor`, `FVector`, and `FVector4` values are converted to this field by `Set`. |
| `Texture` | `TObjectPtr<UTexture>` | `nullptr` | `EditAnywhere, BlueprintReadWrite, EditConditionHides` when `Type == Texture` | Texture parameter storage, held as a reflected UObject reference. |

## Functions

### `FLimenMaterialParameter`
```cpp
FLimenMaterialParameter();
explicit FLimenMaterialParameter(const FName& InName,
    ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar);
template<typename T>
explicit FLimenMaterialParameter(const FName& InName,
    ELimenMaterialParameterType InType = ELimenMaterialParameterType::Scalar, T Value = T(0));
FLimenMaterialParameter(const FLimenMaterialParameter& Other);
template<typename T>
explicit FLimenMaterialParameter(const FName& InName, const T& Value);
template<typename T>
explicit FLimenMaterialParameter(FName&& InName, T Value);
```
* **Specifiers:** C++ constructor overloads.
* **Parameters:** Name-based overloads set `Name`; `InType` selects the storage kind in the explicitly typed forms; value-deducing overloads infer it from the supplied value. Supported inferred values are floating-point, `FLinearColor`, `FColor`, `FVector`, `FVector4`, and `UTexture*`.
* **Returns:** None.
* **Behavior:** Every constructor initializes storage to zero/transparent/null. Value-taking overloads then call `Set`; the copy constructor copies the name, tag, scalar, vector, and texture pointer.

### `operator==` / `operator!=`
```cpp
bool operator==(const FLimenMaterialParameter& Other) const;
bool operator!=(const FLimenMaterialParameter& Other) const;
```
* **Specifiers:** C++ const operators.
* **Parameters:** `Other` — parameter to compare.
* **Returns:** Equality or inequality based only on `Name`.
* **Behavior:** The stored value and type are not compared. `GetTypeHash` likewise hashes only `Name`, allowing the struct to serve as a key in `TSet`.

### `GetParameterType`
```cpp
template<typename T>
static consteval ELimenMaterialParameterType GetParameterType();
```
* **Specifiers:** C++ `consteval` static template.
* **Parameters:** `T` — supported value type.
* **Returns:** `Scalar` for floating-point types, `Vector` for `FLinearColor`, `FColor`, `FVector`, or `FVector4`, and `Texture` for `UTexture*`.
* **Behavior:** Resolves the type at compile time. Any other type fails compilation through a `static_assert`.

### `Set`
```cpp
template<typename T>
void Set(T Value);
```
* **Specifiers:** C++ template.
* **Parameters:** `Value` — supported floating-point, color/vector, or `UTexture*` value that must match the existing `Type`.
* **Returns:** None.
* **Behavior:** Writes to the matching slot. `FColor` converts to `FLinearColor`; `FVector` fills RGB and sets alpha to zero; `FVector4` fills RGBA. A tag mismatch triggers `ensureAlways` but does not stop the write. Unsupported types fail compilation.

### `operator=`
```cpp
template<typename T>
FLimenMaterialParameter& operator=(T Value);
FLimenMaterialParameter& operator=(const FLimenMaterialParameter& Other);
```
* **Specifiers:** C++ assignment overloads.
* **Parameters:** A supported value to store, or another parameter to copy.
* **Returns:** Reference to this parameter.
* **Behavior:** Value assignment delegates to `Set` and does not change `Type`; copy assignment copies all five data members and avoids self-assignment.

### `Get`
```cpp
template<typename T>
T Get() const;
```
* **Specifiers:** C++ const template.
* **Parameters:** `T` — floating-point, `FLinearColor`, `FVector`, `FVector4`, or `UTexture*`, matching `Type`.
* **Returns:** Intended to return the stored value converted to the requested supported type; a texture would return the stored pointer.
* **Behavior:** The type branches contain the scalar, vector, and texture reads, but a trailing dependent `static_assert(TAlwaysFalse<T>::value, ...)` is outside the `if constexpr` chain. Consequently, instantiating `Get<T>` fails compilation for every `T`, including the listed types. `FColor` is accepted by `Set` but is not a supported `Get` type even in the intended branch logic.

### `ApplyTo`
```cpp
void ApplyTo(UMaterialInstanceDynamic* Material) const;
```
* **Specifiers:** C++ const method.
* **Parameters:** `Material` — target dynamic material; null is ignored.
* **Returns:** None.
* **Behavior:** Calls the matching scalar, vector, or texture setter using `Name` and the selected slot. `Invalid` reaches `checkNoEntry` and is not an applicable parameter.

## Lifecycle & Usage Notes

The `Texture` member is a `TObjectPtr` marked with `UPROPERTY`, so Unreal tracks that UObject reference. Set `Type` consistently with values passed to `Set`; the ensure is diagnostic rather than a conversion or rejection. Avoid `Get` until its trailing assertion is corrected. Because equality is name-only, a set cannot retain two distinct values for the same parameter name.

## Related
* [Graphics Settings and PSO Batching](limen-core-system-graphics-and-pso.md)
* [Quick Start](limen-core-quickstart-graphics-and-pso.md)
* [`ELimenMaterialParameterType`](limen-core-api-e-limen-material-parameter-type.md)
* [`FLimenMaterialParameterList`](limen-core-api-flimen-material-parameter-list.md)