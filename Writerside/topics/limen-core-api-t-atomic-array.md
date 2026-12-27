# TAtomicArray

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Utils/TAtomicArray.h"` |
| **Inherits** | `TArray<T>` privately/protectedly inherited |
| **Reflection** | Plain C++ struct template |

## Purpose & Role

`TAtomicArray<T>` is a narrow array wrapper that protects insertion, indexed removal, shrinking, and snapshot copying with an `FCriticalSection`. It intentionally hides the inherited `TArray` interface from callers; use its locking operations rather than direct array access. It does not make the elements themselves thread-safe after a copy or after they are returned from `PopAt`.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `ArrayLock` | `mutable FCriticalSection` | Default constructed | Protected C++ member | Guards every public array operation. |

The backing `TArray<T>` is a protected base subobject; no raw reference to it is exposed.

## Functions

### `TAtomicArray`
```cpp
TAtomicArray();
~TAtomicArray();
```
* **Specifiers:** C++ constructor/destructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Initializes the base array and lock; destructor is empty.

### `Insert`
```cpp
int32 Insert(const T& Element);
int32 Insert(T&& Element);
```
* **Specifiers:** C++ overloads.
* **Parameters:** Value to copy or move into the array.
* **Returns:** Index returned by `TArray::Add`.
* **Behavior:** Locks the critical section, appends the value, and releases the lock on scope exit.

### `PopAt`
```cpp
T PopAt(int32 Index);
```
* **Specifiers:** C++ method.
* **Parameters:** Index to remove; relies on `TArray` bounds checks.
* **Returns:** Copy of the value at the index.
* **Behavior:** Locks, copies indexed value, removes it without shrinking, then returns the copy.

### `RemoveInvalid`
```cpp
void RemoveInvalid();
```
* **Specifiers:** C++ method.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Locks and calls `Shrink()` to release unused allocation. It does not filter invalid elements despite the method name.

### `Copy`
```cpp
TArray<T> Copy() const;
```
* **Specifiers:** C++ const method.
* **Parameters:** None.
* **Returns:** Independent array snapshot.
* **Behavior:** Locks and copies the inherited array.

## Lifecycle & Usage Notes

Concurrent access through these methods is serialized, but using `Copy()`'s result is outside the lock and only as safe as `T`'s own semantics. `PopAt` is the documented way to modify an element: remove it, modify locally, then insert again. There are no iterators or direct getters.

## Related
* [Threading](limen-core-system-threading.md)
* [Quick Start](limen-core-quickstart-threading.md)