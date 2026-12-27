# TGridArray

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "GridArray/GridArray.h"` |
| **Inherits** | Plain C++ class template |
| **Reflection** | Plain C++ |

## Purpose & Role

`TGridArray<T>` stores a fixed 2D grid in a private flat `TArray<T>` using row-major indexing (X varies fastest). It provides allocation and index/coordinate conversion, but does not expose element access in this header; it is therefore a storage/conversion primitive that currently requires extension or additional access code to read/write its elements.

## Properties

Private `Elements` stores values; private `Size` stores dimensions and defaults to `(0,0)`. There are no public/protected data members.

## Functions

### `TGridArray`
```cpp
TGridArray();
~TGridArray();
```
* **Specifiers:** C++ constructor/destructor.
* **Parameters:** None.
* **Returns:** None.
* **Behavior:** Constructor leaves the grid empty; destructor is default behavior.

### `Reserve`
```cpp
void Reserve(FIntVector2 InSize);
```
* **Specifiers:** C++ only.
* **Parameters:** Nonnegative X/Y dimensions whose product fits `int32`.
* **Returns:** None.
* **Behavior:** Checks dimensions/product, resizes the backing array to `X*Y`, and stores the new size. Despite the name, `SetNum` allocates/initializes elements rather than only reserving capacity.

### `CoordinateToIndex`
```cpp
int32 CoordinateToIndex(FIntVector2 Coordinate) const;
```
* **Specifiers:** C++ only.
* **Parameters:** X/Y coordinate inside the grid bounds.
* **Returns:** `Y * Size.X + X`.
* **Behavior:** Uses checks for nonnegative and in-range coordinates.

### `IndexToCoordinate`
```cpp
FIntVector2 IndexToCoordinate(int32 Index) const;
```
* **Specifiers:** C++ only.
* **Parameters:** Valid flat index.
* **Returns:** `(Index % Size.X, Index / Size.X)`.
* **Behavior:** Checks array validity; calling before a nonzero-width `Reserve` is not a valid use.

## Lifecycle & Usage Notes

The grid has no bounds-safe result API: invalid coordinates/indices trip `check`. Repeated `Reserve` resets/resizes the elements. There is no `operator[]` or getter/setter for `Elements` in the current class definition.

## Related
* [Grid Placement](limen-core-system-grid-placement.md)
* [Quick Start](limen-core-quickstart-grid-placement.md)