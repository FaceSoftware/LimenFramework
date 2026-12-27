# ULimenString

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenString.h"` |
| **Inherits** | `UBlueprintFunctionLibrary` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenString` provides Blueprint-callable string helpers. It is stateless and has two operations: split around a character position while removing that character, and compare `FText` values using Unreal's text ordering.

## Properties

No instance properties; both methods are static.

## Functions

### `SplitStringAtIndex`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen String Library")
static void SplitStringAtIndex(const FString& InString, int32 Index,
    FString& OutLeftPart, FString& OutRightPart);
```
* **Specifiers:** `BlueprintCallable`, category `Limen String Library`.
* **Parameters:** `InString` source; `Index` is the character to discard and must be in `[0, Len)` for nonempty input; outputs receive substrings on either side.
* **Returns:** None.
* **Behavior:** Empty input clears both outputs. Otherwise checks index bounds, writes characters before index to left output and those after index to right output. The character at `Index` is omitted.

### `CompareText`
```cpp
UFUNCTION(BlueprintCallable, Category="Limen String Library")
static bool CompareText(const FText& A, const FText& B);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Text values to compare.
* **Returns:** True if `A.CompareTo(B) < 0`.
* **Behavior:** Uses Unreal `FText` comparison semantics; it does not test equality.

## Lifecycle & Usage Notes

For `SplitStringAtIndex`, invalid nonempty indices trigger `checkf`; empty string is handled before validating index and simply clears outputs. The header also exposes `GET_STRING_HELPER` and `GET_STRING` macros, not class methods.

## Related
* [Core Utilities](limen-core-system-core-utilities.md)
* [Quick Start](limen-core-quickstart-core-utilities.md)