# ULimenMath

| | |
| :--- | :--- |
| **Module** | `LimenCore` |
| **Header** | `#include "BlueprintLibraries/LimenMath.h"` |
| **Inherits** | `UBlueprintFunctionLibrary` |
| **Reflection** | `UCLASS()` |

## Purpose & Role

`ULimenMath` provides stateless helpers for decimal rounding, rotating actors/pawns/transforms around pivots, nearest actor/component selection, approximate cone-volume sweeps, and angle handling. Use its pure math methods where possible; world and collision methods operate on supplied objects/worlds. The same header also contains inline direction helpers, a network-quantized rotator, and `Limen::Math` free helpers documented in their own API topic or the supplementary section below.

## Properties

No properties; all class functions are static.

## Functions

### `RoundToNearestInteger`
```cpp
static int64 RoundToNearestInteger(double Value);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** `Value` is the input double.
* **Returns:** `FMath::RoundToInt64(Value)`.
* **Behavior:** Rounds to nearest integer using Unreal math semantics.

### `RoundToNearestDouble` / `RoundToNearestFloat`
```cpp
static double RoundToNearestDouble(double Value, uint8 NumDecimals = 2);
static float RoundToNearestFloat(float Value, uint8 NumDecimals = 2);
```
* **Specifiers:** Both `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** `Value` is rounded; `NumDecimals` specifies the retained decimal places (defaults to two).
* **Returns:** Rounded value in the input precision.
* **Behavior:** Forwards to `Limen::Math::RoundToNearestDecimal`, which scales by a power of ten, rounds, and returns the original value if the scaled value is non-finite.

### `RotateActorAroundPoint`
```cpp
static void RotateActorAroundPoint(AActor* Actor, FVector Point, double DegreeRotation,
    FVector Axis = FVector(0.f, 0.f, 1.f));
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Actor may be null; `Point` is world-space pivot; rotation is degrees; axis defaults to world up.
* **Returns:** None.
* **Behavior:** Null actor is ignored. Otherwise normalizes the axis, rotates the actor's pivot-relative location and actor quaternion, then applies location/rotation with `TeleportPhysics`.

### `RotatePawnAroundPoint`
```cpp
static bool RotatePawnAroundPoint(AController* Controller, FVector Point, double DegreeRotation,
    FVector Axis = FVector(0.f, 0.f, 1.f));
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Controller must possess a pawn; pivot, degrees, and axis define the rotation.
* **Returns:** False if controller or pawn is null; true after updating the pawn and controller.
* **Behavior:** Rotates pawn offset and actor quaternion around the pivot, preserves actor scale, sets actor transform, and updates control rotation to the new pawn rotation.

### `RotatePointAroundPoint`
```cpp
static FTransform RotatePointAroundPoint(FVector Point, FVector RotationCenter, double DegreeRotation,
    FVector Axis = FVector(0.f, 0.f, 1.f));
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Point and center are positions; rotation is degrees around the axis.
* **Returns:** Transform at the rotated position with identity rotation and unit scale.
* **Behavior:** Normalizes the axis, rotates the translated point vector with a quaternion, and translates it back.

### `RotateTransform`
```cpp
static FTransform RotateTransform(FTransform TransformToRotate, FVector RotationCenter,
    double DegreeRotation, FVector Axis = FVector(0.f, 0.f, 1.f));
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Full transform, pivot, degrees, and axis.
* **Returns:** Rotated transform.
* **Behavior:** Translates transform to pivot-relative space, rotates both translation and rotation by the quaternion, preserves scale, then translates back.

### `GetClosestActorTo`
```cpp
static AActor* GetClosestActorTo(const FVector& Location, const TArray<AActor*>& ActorsList);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Reference location and candidate actor list.
* **Returns:** Closest valid actor by squared distance to actor location, or `nullptr` if none are valid.
* **Behavior:** Skips invalid actor entries; distance comparison avoids square roots.

### `GetClosestActorOfClassTo`
```cpp
static AActor* GetClosestActorOfClassTo(const FVector& Location, const TArray<AActor*>& ActorsList,
    const TSubclassOf<AActor>& InClass);
```
* **Specifiers:** `BlueprintCallable`.
* **Parameters:** Location, candidates, and required class.
* **Returns:** Closest matching actor, or `nullptr` if no actor has a qualifying primitive component.
* **Behavior:** Skips invalid actors, empty class filters, and classes outside `InClass`; measures distance to each matching actor's nearest primitive component (body distance when possible, component location fallback).

### `GetClosestComponentTo`
```cpp
static UPrimitiveComponent* GetClosestComponentTo(const FVector& Location,
    const TArray<UPrimitiveComponent*>& ComponentsList, float& OutClosestDistanceSquared);
template<typename ReturnType, typename ArrayClass>
static ReturnType* GetClosestComponentTo(const FVector& Location,
    const TArray<ArrayClass*>& ComponentsList, float* OutClosestDistanceSquared = nullptr);
```
* **Specifiers:** Blueprint-callable base overload and C++ typed template.
* **Parameters:** `Location` is reference point; candidate array entries may be invalid; output distance is squared. In the template, `ArrayClass` must derive from `UPrimitiveComponent`, and `ReturnType` is the requested cast type.
* **Returns:** Nearest primitive component (or cast result), `nullptr` if none is valid.
* **Behavior:** Prefers `FBodyInstance::GetSquaredDistanceToBody`; if no body or that query fails, measures distance to component location. The non-template form always assigns the best distance, which stays `TNumericLimits<float>::Max()` for an empty/invalid list; the template only writes output when its pointer is non-null.

### `ConeTraceMultiByProfile`
```cpp
static bool ConeTraceMultiByProfile(const UWorld* World, const FConeData& InConeData,
    const FName& ProfileName, TArray<FHitResult>& OutHits, const FCollisionQueryParams& QueryParams,
    const FCollisionResponseParams& ResponseParams, float TraceResolution, bool bThreadSafe = true);
```
* **Specifiers:** C++ only static function.
* **Parameters:** World and valid cone; profile; output hits; query/response settings; finite positive sweeps-per-unit `TraceResolution`; `bThreadSafe` controls optional debug drawing branch.
* **Returns:** True if any sphere sweep reports a blocking hit; false for invalid world/cone/resolution, excessive trace count, or no blocking hits.
* **Behavior:** Clears output first, subdivides cone height into `ceil(height * resolution)` segments, sphere-sweeps each segment with radius at its far end, then adds at most one hit per actor. `ResponseParams` is accepted but not passed to `SweepMultiByProfile`. In non-test/non-shipping builds debug circles are drawn only when `QueryParams.bDebugQuery && !bThreadSafe`; this means the `false` setting enables rather than disables that branch.

### `IsInteger`
```cpp
static bool IsInteger(double Test);
```
* **Specifiers:** C++ only static function.
* **Parameters:** Value to test.
* **Returns:** True when distance to `FMath::RoundToDouble` is below `UE_DOUBLE_KINDA_SMALL_NUMBER`.
* **Behavior:** Uses a tolerance rather than exact equality.

### `WrappedClamp`
```cpp
template<typename T> static T WrappedClamp(T Value, T Min, T Max);
```
* **Specifiers:** C++ template; `T` must be arithmetic.
* **Parameters:** `Min` must be no greater than `Max`; `Max` is exclusive for non-degenerate ranges.
* **Returns:** Wrapped value in `[Min, Max)`; returns `Min` when endpoints are equal.
* **Behavior:** Checks endpoint order, then uses floating-point modulo or integer modulo with correction for negative values.

### `ClampToMajorAxis`
```cpp
static FRotator ClampToMajorAxis(const FRotator InRotator);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** Rotator to clamp and quantize component-wise.
* **Returns:** Rotator with each component replaced by a 0/90/180/270-degree bucket after `FRotator::Clamp()`.
* **Behavior:** Uses ordered inclusive comparisons; exact bucket boundaries follow the first matching branch.

### `QuantizeWithHysteresis`
```cpp
static float QuantizeWithHysteresis(float AngleDegrees, float StepDegrees,
    float HysteresisDegrees, float& LastSnapDegrees);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** Angle, quantization step, sticky-band tolerance, and an output reference for the snapped angle.
* **Returns:** Nearest step when within tolerance, otherwise raw input angle.
* **Behavior:** Computes nearest step and writes `LastSnapDegrees` only inside the tolerance. The implementation never reads the prior `LastSnapDegrees`, so the output does not actually preserve previous snap state once outside the band; `StepDegrees == 0` is not guarded.

### `SignedAngleAroundAxis`
```cpp
static float SignedAngleAroundAxis(const FVector& From, const FVector& To, const FVector& Axis);
```
* **Specifiers:** `BlueprintCallable`, `BlueprintPure`.
* **Parameters:** Source and target vectors and axis; vectors are projected onto the plane perpendicular to the axis.
* **Returns:** Signed angle in degrees computed with `atan2(dot(axis,cross), dot)`.
* **Behavior:** Normalizes the axis and projected vectors, then applies the right-hand sign convention.

## Related Header Helpers

The public `Limen::Math` inline functions in this header are `IsNearlyEqualByULP` overloads for `FVector`, `FQuat`, and `FRotator`; `SwizzleVector2` and `SwizzleIntVector2`; `RoundToNearestDecimal`; `RandRange`; and `ClampAxis`. They respectively compare components with decimal tolerance, swap X/Y, round arithmetic values while preserving non-finite scaled inputs, choose a random value only when a float range has both bounds (otherwise ensure and return `-1.f`), and clamp supported vector components (`FVector2D`, `FIntVector2`, `FVector`, `FIntVector`, `FVector4`, `FIntVector4`).

## Lifecycle & Usage Notes

The library has no state. Actor transforms, world sweeps, and component queries must be used with valid engine objects and on an appropriate thread; the cone method's `bThreadSafe` flag only gates its debug drawing path and does not make collision queries generally thread-safe.

## Related
* [Math and String Utilities](limen-core-system-math-and-string.md)
* [Quick Start](limen-core-quickstart-math-and-string.md)
* [`EDirection3D`](limen-core-api-e-direction-3d.md)
* [`FRotator_NetQuantize`](limen-core-api-frotator-net-quantize.md)
* [`FConeData`](limen-core-api-f-cone-data.md)