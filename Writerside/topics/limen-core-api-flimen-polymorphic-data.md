# FLimenPolymorphicData

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/LimenPolymorphicData.h"` |
| **Inherits** | Plain C++ struct |
| **Reflection** | Plain C++ |

## Purpose & Role

`FLimenPolymorphicData` is a type-erased, single-value byte container for trivially copyable C++ types. It stores payload size and a [`FLimenTypeRegistry`](limen-core-api-flimen-type-registry.md) ID, supports copy/move, and exposes explicit or implicit extraction. It is not a general UObject serializer and does not serialize type names or schema information.

## Properties

Private `DataType`, `DataSize`, and `Data` hold the type ID, payload byte count, and owned byte array. There are no public/protected data members.

## Functions

### Constructors and destructor
```cpp
FLimenPolymorphicData();
~FLimenPolymorphicData();
FLimenPolymorphicData(FLimenPolymorphicData&& Other);
FLimenPolymorphicData(const FLimenPolymorphicData& Other);
```
* **Specifiers:** C++ special members.
* **Parameters:** Move/copy source container.
* **Returns:** None.
* **Behavior:** Default creates empty sentinel state. Move transfers bytes and resets source ID/size. Copy allocates independent bytes when nonempty. Destructor releases owned storage.

### Assignment operators
```cpp
template<class T> FLimenPolymorphicData& operator=(const T& InData);
FLimenPolymorphicData& operator=(const FLimenPolymorphicData& InData);
```
* **Specifiers:** C++ assignment overloads.
* **Parameters:** Trivially copyable value or another container.
* **Returns:** Reference to this container.
* **Behavior:** Templated assignment statically requires trivially copyable `T`, records its type ID and size, allocates a fresh buffer, and copies bytes. Container copy assignment self-checks, frees old storage, and deep-copies nonempty input.

### `ContainsDataType`
```cpp
template<class T> bool ContainsDataType() const;
```
* **Specifiers:** C++ template.
* **Parameters:** Type to test.
* **Returns:** True only when data exists and both stored size and registered ID match `T`.
* **Behavior:** Performs metadata checks without reading the payload.

### `operator T` / `As`
```cpp
template<class T> operator T() const;
template<class T> T As() const;
```
* **Specifiers:** C++ template conversion and accessor.
* **Parameters:** `T` must be trivially copyable and must exactly match stored type ID and size.
* **Returns:** A copied value of type `T`.
* **Behavior:** Implicit conversion delegates to `As`; `As` statically checks trivial copyability, uses `checkf` on mismatch, then copies bytes into a local value. Do not rely on mismatched extraction as a recoverable null/error case.

### `Serialize`
```cpp
void Serialize(FArchive& Ar);
```
* **Specifiers:** C++ method; must be called by owning serialization code.
* **Parameters:** Archive to read/write.
* **Returns:** None.
* **Behavior:** Serializes type ID, size, and raw payload bytes. On load it clears old storage and rejects negative size or payload bounds that exceed a known archive size, sets archive error, and resets to sentinel. If payload serialization errors, it also resets data/id/size.

## Lifecycle & Usage Notes

Payload bytes must represent a trivially copyable value and extraction must use the exact same type. The archive format is raw binary and runtime type IDs are not a persistent/cross-process schema; use a stable explicit versioned representation for save games or network protocols. Loading validates payload bounds but does not validate that the type ID is registered or that ID corresponds to the payload's declared size.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)
* [`FLimenTypeRegistry`](limen-core-api-flimen-type-registry.md)