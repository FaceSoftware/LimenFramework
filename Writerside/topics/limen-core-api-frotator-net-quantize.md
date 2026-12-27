# FRotator_NetQuantize

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenMath.h"` |
| **Inherits** | `FRotator` |
| **Reflection** | `USTRUCT` with native Make/Break metadata |

## Purpose & Role

`FRotator_NetQuantize` is an `FRotator`-derived value wrapper whose `NetSerialize` implementation uses Unreal's compressed-short rotator serialization. It is intended for replicated rotation properties where the project accepts compressed precision in exchange for a six-byte rotation payload.

## Properties

It introduces no fields; it inherits pitch, yaw, and roll from `FRotator`.

## Functions

### Constructors
```cpp
FRotator_NetQuantize() = default;
explicit FRotator_NetQuantize(EForceInit E);
FRotator_NetQuantize(double InPitch, double InYaw, double InRoll);
FRotator_NetQuantize(const FRotator& InRot);
FRotator_NetQuantize(const FQuat& InQuat);
```
* **Specifiers:** C++ constructors.
* **Parameters:** `E` is the force-init option; the other constructors accept Euler components, an existing rotator, or a quaternion.
* **Returns:** None.
* **Behavior:** Each constructor forwards initialization to the corresponding `FRotator` constructor; the default constructor leaves default rotator initialization.

### `NetSerialize`
```cpp
bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess);
```
* **Specifiers:** C++ network-serialization hook enabled by `TStructOpsTypeTraits<FRotator_NetQuantize>::WithNetSerializer`.
* **Parameters:** `Ar` is the network archive; `Map` is accepted for the serializer contract but unused; `bOutSuccess` is set true.
* **Returns:** Always true, indicating the custom serializer handled the value.
* **Behavior:** Calls `SerializeCompressedShort(Ar)` and reports success. The header describes the custom format as 16 bits per component / six bytes on wire.

## Lifecycle & Usage Notes

The type itself does not replicate; use it as a property type on a replicated actor/object and let Unreal invoke its registered net serializer. Compressed precision differs from full `FRotator` precision.

## Related
* [Math and String Utilities](limen-core-system-math-and-string.md)
* [Quick Start](limen-core-quickstart-math-and-string.md)
* [`ULimenMath`](limen-core-api-limen-math.md)