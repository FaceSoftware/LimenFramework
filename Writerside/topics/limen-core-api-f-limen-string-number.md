# FLimenStringNumber

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "Namespaces/LimenCoreMath.h"` |
| **Inherits** | Plain reflected struct |
| **Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FLimenStringNumber` stores decimal digits as strings and implements arithmetic without converting the represented values to floating-point arithmetic. It is intended for decimal operations where binary floating-point precision is insufficient. It does not expose its integer, decimal, or sign fields; consumers use the operators and `ToString()`.

## Properties

The integer digits, fractional digits, and sign are private implementation state; there are no public/protected properties.

## Functions

### Constructors
```cpp
FLimenStringNumber();
FLimenStringNumber(const FString& InStr);
FLimenStringNumber(const FLimenStringNumber& Other);
template<typename T, typename = typename TEnableIf<TIsArithmetic<T>::Value>::Type>
FLimenStringNumber(T InValue);
```
* **Specifiers:** C++ constructors.
* **Parameters:** String input may include a sign and scientific notation; arithmetic input may be integral or floating-point.
* **Returns:** None.
* **Behavior:** Default represents zero. String input trims whitespace, splits sign/integer/fraction, normalizes zeros, and processes a valid exponent; arithmetic values are converted through integer text or `%.17g` for floating point. The copy constructor copies digits and sign. The implementation does not validate ordinary non-exponent strings as numeric digits, so malformed strings can be retained rather than reliably rejected.

### Arithmetic operators
```cpp
FLimenStringNumber operator+(const FLimenStringNumber& Other) const;
FLimenStringNumber operator-(const FLimenStringNumber& Other) const;
FLimenStringNumber operator*(const FLimenStringNumber& Other) const;
FLimenStringNumber operator/(const FLimenStringNumber& Other) const;
```
* **Specifiers:** C++ operators.
* **Parameters:** `Other` is the right operand.
* **Returns:** New number; operands are not modified.
* **Behavior:** Addition aligns fractional digit counts and performs signed magnitude arithmetic; subtraction adds the sign-inverted operand; multiplication uses digit-string schoolbook multiplication and combines signs; division uses long division with 20 fractional digits. Division by zero returns a value whose text is `NaN` (the parser does not provide a separate NaN state).

### Comparison operators
```cpp
bool operator==(const FLimenStringNumber& Other) const;
bool operator!=(const FLimenStringNumber& Other) const;
bool operator<(const FLimenStringNumber& Other) const;
bool operator>(const FLimenStringNumber& Other) const;
```
* **Specifiers:** C++ operators.
* **Parameters:** Other number.
* **Returns:** Whether the stored decimal values satisfy the comparison.
* **Behavior:** Equality compares normalized sign/integer/fraction strings; inequality negates equality; less-than handles sign then compares magnitude and aligned decimals; greater-than delegates to `Other < *this`.

### `ToString`
```cpp
FString ToString() const;
```
* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Decimal representation with optional minus and fractional digits when nonzero.
* **Behavior:** Emits integer part and appends `.` plus decimal digits unless the fractional part is empty or `0`.

## Lifecycle & Usage Notes

This is a value struct with no UObject ownership. Arithmetic is digit-based and division is limited to 20 fractional places. Input should be valid decimal text; malformed non-exponent text is not consistently converted to `NaN`, and division-by-zero `NaN` is text-backed rather than a dedicated numeric state.

## Related
* [Math and String Utilities](limen-core-system-math-and-string.md)
* [Quick Start](limen-core-quickstart-math-and-string.md)