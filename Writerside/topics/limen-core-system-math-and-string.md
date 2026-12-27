# Math and String Utilities

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenMath` |
 **Dependencies** | `LimenCore`, `Core`, `CoreUObject`, `Engine` |

## Overview & Problem Solved

This system is a stateless toolbox for operations that gameplay code tends to rewrite: rounding, orbiting actors around a pivot, closest-object queries, cone overlap queries, angle snapping, grid-style direction handling, a few string helpers, and decimal arithmetic on digit strings.

It is split by the kind of consumer:

* `ULimenMath` and `ULimenString` are Blueprint function libraries. Some of their members are C++ only.
* `Limen::Math`, declared in `BlueprintLibraries/LimenMath.h`, holds inline C++ helpers.
* `Namespaces/LimenCoreMath.h` holds two plain data types despite its folder name: the cone descriptor `FConeData` and the decimal type `FLimenStringNumber`.

Prefer `FMath` and `UKismetMathLibrary` when they already do what you need. Use this system for the specific behaviors described below, and read **Limitations & Edge Cases** before relying on it, because several behaviors differ from the header comments.

## Architecture & Key Components

No subsystem, component, asset or Gameplay Tag is involved. Every function is static or inline, or is a member of a value type.

 Type | Role |
 :--- | :--- |
 `ULimenMath` | Rounding, rotation around points, closest queries, cone trace, wrapping, angle helpers. Exported (`LIMENCORE_API`). |
 `Limen::Math` | Inline near-equality, swizzle, rounding, random and clamp helpers. Header only. |
 `EDirection3D` | Six axis directions plus `None`, with free helper functions. `UENUM(BlueprintType)`. |
 `FRotator_NetQuantize` | `FRotator` subclass with a 16-bit-per-component net serializer. |
 `FConeData` | Immutable cone description with lazily cached derived values. Plain C++, not exported, fully inline. |
 `FLimenStringNumber` | Decimal number held as digit strings. `USTRUCT(BlueprintType)`, exported. |
 `ULimenString` | Split a string at an index and order two `FText` values. Exported. |

### Function groups

#### Rounding and integer tests

 Function | Behavior |
 :--- | :--- |
 `ULimenMath::RoundToNearestInteger(double)` | Returns `FMath::RoundToInt64`. Halves go toward positive infinity: `2.5` gives `3`, `-1.5` gives `-1`. Blueprint pure. |
 `ULimenMath::RoundToNearestDouble(double, uint8 NumDecimals = 2)` | Forwards to `Limen::Math::RoundToNearestDecimal`. Blueprint pure. |
 `ULimenMath::RoundToNearestFloat(float, uint8 NumDecimals = 2)` | Same for `float`. The computation is done in `double`. Blueprint pure. |
 `Limen::Math::RoundToNearestDecimal(T, uint8 NumDecimals = 2)` | Template for arithmetic `T`. Scales by `10^NumDecimals`, rounds, divides back. Returns the input unchanged when the scaled value is not finite. |
 `ULimenMath::IsInteger(double)` | C++ only. True when the value is within `UE_DOUBLE_KINDA_SMALL_NUMBER` of a whole number. This is a loose tolerance, not an exact test. |

The usual binary floating-point limits apply: a decimal value that looks like an exact half may be stored slightly below or above it.

#### Rotation around a point

All four take `DegreeRotation` in degrees and an `Axis` that defaults to `(0, 0, 1)`. The axis is normalized internally.

 Function | What changes | Returns |
 :--- | :--- | :--- |
 `RotateActorAroundPoint(AActor*, Point, Degrees, Axis)` | Actor location and world rotation, set with `ETeleportType::TeleportPhysics`, no sweep. Null actor is ignored. | Nothing |
 `RotatePawnAroundPoint(AController*, Point, Degrees, Axis)` | Pawn transform through `SetActorTransform` (no sweep, no teleport flag), then the controller's control rotation is replaced with the new pawn rotation. | `false` if the controller or its pawn is null, otherwise `true` |
 `RotatePointAroundPoint(Point, Center, Degrees, Axis)` | Nothing; pure computation. | `FTransform` at the rotated location with identity rotation and unit scale |
 `RotateTransform(Transform, Center, Degrees, Axis)` | Nothing; pure computation. | `FTransform` with rotated location, pre-multiplied (world space) rotation and unchanged scale |

#### Closest actor and component

 Function | Distance measure | Result |
 :--- | :--- | :--- |
 `GetClosestActorTo(Location, ActorsList)` | Squared distance to the actor location. | `nullptr` if no valid entry |
 `GetClosestActorOfClassTo(Location, ActorsList, InClass)` | For each actor of `InClass` (or a subclass), the closest of its primitive components. | `nullptr` if `InClass` is null or nothing qualifies |
 `GetClosestComponentTo(Location, ComponentsList, float& OutSquared)` | `FBodyInstance::GetSquaredDistanceToBody`, falling back to component location when there is no body instance or the query fails. | `nullptr` and `OutSquared` equal to the maximum `float` if no valid entry |
 `GetClosestComponentTo<ReturnType>(Location, ComponentsList, float* OutSquared = nullptr)` | Same as above. C++ only template. | The overall closest component, then `Cast` to `ReturnType` |

In all of them invalid entries are skipped, and on equal distance the first entry wins. A location inside several collision bodies gives distance zero for each, so list order decides.

#### Cone geometry and cone trace

`FConeData::FromAngle(Apex, Orientation, Angle, Height)` takes the full opening angle in degrees. The axis is the orientation's forward vector.

 Member | Value |
 :--- | :--- |
 `IsPossible()` | Apex has no NaN, orientation is normalized, angle is finite and in `(0, 180)`, height is finite and positive. |
 `GetApex()`, `GetOrientation()`, `GetAngle()`, `GetHeight()` | The stored inputs. |
 `GetRadiusAtHeight(h)` | `h * tan(Angle / 2)`, not clamped to the cone height. |
 `GetBaseRadius()` | Radius at `Height`, cached. |
 `GetBaseCenterPoint()` / `GetSafeBaseCenterPoint()` | `Apex + Forward * Height`, cached or computed every call. |
 `GetHypotenuseLength()` | Slant length, cached. |
 `GetVolume()` | `PI * r^2 * h / 3`, cached. |

`ULimenMath::ConeTraceMultiByProfile(World, Cone, ProfileName, OutHits, QueryParams, ResponseParams, TraceResolution, bThreadSafe = true)` is C++ only. It approximates the cone with consecutive sphere sweeps; see **Lifecycle & Data Flow**.

#### Wrapping, clamping and angles

 Function | Behavior |
 :--- | :--- |
 `ULimenMath::WrappedClamp(Value, Min, Max)` | Template, C++ only. Wraps into `[Min, Max)`. Returns `Min` when `Min == Max`; `check`s `Min <= Max`. |
 `ULimenMath::ClampToMajorAxis(FRotator)` | Normalizes each component to `[0, 360)` and snaps it to `0`, `90`, `180` or `270`. At exact midpoints: `45` gives `0`, `135` gives `90`, `225` gives `180`, `315` gives `0`. |
 `ULimenMath::QuantizeWithHysteresis(Angle, Step, Hysteresis, float& LastSnap)` | If `Angle` is within `Hysteresis` of the nearest multiple of `Step`, writes that multiple to `LastSnap` and returns it. Otherwise returns `Angle`. |
 `ULimenMath::SignedAngleAroundAxis(From, To, Axis)` | Projects both vectors onto the plane normal to `Axis` and returns the signed angle in degrees from `atan2`. |

#### `Limen::Math` helpers

 Function | Behavior |
 :--- | :--- |
 `IsNearlyEqualByULP(FVector, FVector, Units = 4)` | Per component `FMath::IsNearlyEqualByULP`; `Units` is the maximum ULP distance. |
 `IsNearlyEqualByULP(FRotator, FRotator, Units = 4)` | Same, on raw components without angle normalization. |
 `IsNearlyEqualByULP(FQuat, FQuat, Units = 4)` | Not a ULP test: `A.Equals(B, 10^-Units)`. |
 `SwizzleVector2`, `SwizzleIntVector2` | Return a copy with X and Y exchanged. |
 `RandRange(FFloatRange)` | `FMath::RandRange` over the two bound values. An open bound triggers `ensureAlways` and returns `-1`. |
 `ClampAxis(In, Min, Max)` | Component-wise clamp for `FVector2D`, `FIntVector2`, `FVector`, `FIntVector`, `FVector4`, `FIntVector4`. Other types fail to compile. |
 `Clamp(Value, TRange)` | Clamps an arithmetic value between the range bound values. |

#### Directions

The enum values are `None` (0), `Forward` (+X), `Backward` (-X), `Left` (-Y), `Right` (+Y), `Up` (+Z), `Down` (-Z) and the hidden sentinel `MAX`.

 Symbol | Behavior |
 :--- | :--- |
 `AllDirections`, `TopViewDirections`, `SideViewDirections` | Global arrays: all six; Forward, Backward, Left, Right; Left, Right, Up, Down. |
 `DirectionAsInt` | Underlying `uint8`. |
 `GetOppositeDirection` | Opposite direction, or `None` for `None` and out-of-range values. |
 `GetDirectionVector` | Unit vector, or zero vector for `None` and out-of-range values. |
 `GetDirectionFromOrientation` | Direction whose unit vector equals the rotator's forward vector within the default tolerance, otherwise `None`. Roll has no effect. |

#### Replicated rotation

`FRotator_NetQuantize` implements `NetSerialize` with `FRotator::SerializeCompressedShort` and always reports success. The engine writes one flag bit per component plus 16 bits for each non-zero component, so the size is at most about 6 bytes and smaller for zero components. Angular precision is roughly `360 / 65536` degrees, and received values are not guaranteed to keep their original sign (for example `-90` can arrive as `270`).

#### String-number arithmetic

`FLimenStringNumber` stores a sign, an integer digit string and a decimal digit string.

* **Construction:** default (zero), from `FString`, copy, or from any arithmetic type. Integers go through `LexToString`; floating-point values are printed with `%.17g`, so binary representation error is visible (`1e-20` prints as `0.0000000000000000000099999999999999995`).
* **Parsing:** trims outer whitespace, accepts a leading sign, leading or trailing decimal point and an `e`/`E` exponent. Redundant zeros are removed and negative zero becomes zero. An empty string is zero.
* **Operators:** `+`, `-`, `*`, `/`, `==`, `!=`, `<`, `>`. There is no `<=`, `>=`, unary minus or compound assignment.
* **Division:** 20 decimal places, truncated rather than rounded (`1 / 3` gives `0.33333333333333333333`). Division by zero yields a value whose text is `NaN`.
* **Output:** `ToString()`; a zero fraction is omitted.

#### Strings

 Function | Behavior |
 :--- | :--- |
 `ULimenString::SplitStringAtIndex(InString, Index, Left, Right)` | Removes the character at `Index` and returns both sides. Empty input clears both outputs. |
 `ULimenString::CompareText(A, B)` | `A.CompareTo(B) < 0`, usable as an ascending sort predicate. |
 `GET_STRING(x)` | Macro that expands `x` and turns it into a narrow string literal. `GET_STRING_HELPER(x)` stringizes without expanding. |

## Lifecycle & Data Flow

1. **Initialization:** None. There is nothing to create or register. The direction arrays are `inline static` variables in a header, so every translation unit that includes `LimenMath.h` gets its own copy.
2. **Runtime Execution:** Calls are synchronous. Only `RotateActorAroundPoint` and `RotatePawnAroundPoint` modify world objects. The cone trace runs as follows:
   1. `OutHits` is emptied. A null world, an impossible cone, or a non-finite or non-positive `TraceResolution` returns `false`.
   2. The sweep count is `ceil(Height * TraceResolution)`, at least one. A count above `MAX_int32` returns `false`.
   3. The axis is cut into equal segments. Each segment is swept with `UWorld::SweepMultiByProfile` using a sphere whose radius is the cone radius at the far end of that segment.
   4. A hit is appended only if no stored hit has the same actor, so the first hit per actor is kept.
   5. The result is `true` if any sweep reported a blocking hit. `OutHits` can be non-empty while the result is `false` (overlaps only).
3. **Teardown:** None.

## Decoupling & Extension Points

There are no interfaces, virtual functions or `BlueprintNativeEvent` hooks. Extend by composing these functions in your own code. `FConeData` is shared with `ULimenConeTraceComponent`; see [Spatial Sensing](limen-core-system-spatial-sensing.md).

## Limitations & Edge Cases

<warning>
<code>FLimenStringNumber</code> only produces <code>NaN</code> for a malformed scientific-notation string or a division by zero. Other invalid text is not rejected, and no operator checks for <code>NaN</code>.
</warning>

### `FLimenStringNumber`

* Text without an `e` is not validated: `abc` is stored as `abc`, and `1.2.3` silently becomes `1.2`.
* Arithmetic on a `NaN` or otherwise non-numeric value produces meaningless digits instead of propagating `NaN`. Test `ToString() == TEXT("NaN")` after every division.
* `NaN == NaN` is `true` because comparison is textual.
* Constructing from `bool` yields `NaN`. Infinite or NaN floating-point input is not handled and stores non-numeric text.
* A valid but very large exponent allocates a correspondingly huge string. Do not parse untrusted input without a length and exponent limit.
* Cost grows quickly with digit count: digits are inserted at the front of strings, and division uses repeated subtraction. It is not suited to per-frame work.
* Its members are not `UPROPERTY`s, so the value is not saved, replicated or editable as a property. The type exposes no Blueprint functions.

### Rotation

* A zero `Axis` is not rejected. It produces a non-normalized quaternion, and `RotateActorAroundPoint` also moves the actor toward or through the pivot because it uses `FVector::RotateAngleAxis`.
* `RotatePawnAroundPoint` overwrites the control rotation, discarding any independent camera pitch or look direction. It returns `true` without checking whether the transform was applied.
* Neither mutating function handles replication. Call it with the authority your movement model requires.

### Closest queries

* `GetClosestActorOfClassTo` never returns an actor without primitive components.
* The templated `GetClosestComponentTo` does not search for the closest component *of* `ReturnType`. If the overall closest is another type, the result is `nullptr`.

### Cone trace

* `TraceResolution` is sweeps per Unreal unit (centimetre). A value of `1` on a 1000 unit cone performs 1000 sweeps. The hit deduplication is quadratic in the number of hits.
* The volume is an over-approximation. Spheres reach behind the apex and past the base, and each segment uses its larger radius. Filter the results if you need an exact cone.
* A multi sweep stops at its first blocking hit, so blocking objects can hide others within the same segment. Use a profile that overlaps the objects you want to collect.
* `ResponseParams` is ignored.
* `bThreadSafe` only gates debug drawing: circles are drawn when `QueryParams.bDebugQuery` is true **and** `bThreadSafe` is `false`, only for segments with hits, and never in Test or Shipping builds.
* `FConeData` caches into `mutable` members without a lock. Do not share one instance between threads.

### Angles, wrapping and helpers

* `QuantizeWithHysteresis` never reads `LastSnapDegrees`, so there is no real hysteresis state. A `Hysteresis` of at least half the step always snaps. A zero step is not guarded. In Blueprint the non-const reference appears as an output.
* `SignedAngleAroundAxis` cannot give a meaningful angle for a zero axis or a vector parallel to the axis.
* `WrappedClamp` with `uint32` or `uint64` gives wrong results when `Value < Min` because the subtraction wraps. Extreme signed values can overflow.
* The vector and rotator `IsNearlyEqualByULP` overloads treat `Units` as ULPs, not decimal digits as the header states. ULP comparison is very strict near zero, and `0` and `360` degrees compare unequal.
* `Limen::Math::Clamp` requires both range bounds to be set and treats exclusive bounds as inclusive.
* The direction arrays are mutable and, like the direction helper functions, live in the global namespace.

### Strings

* `SplitStringAtIndex` asserts with `checkf` when `Index` is outside a non-empty string. Validate the index first.
* The outputs must not alias the input string, because an output is emptied before the input is read.
* The index counts `TCHAR` units, not user-perceived characters.

### Exports

`FConeData` and `FRotator_NetQuantize` have no `LIMENCORE_API` macro. Their C++ members are inline and usable from other modules.

<!-- TODO: verify that declaring a UPROPERTY of type FRotator_NetQuantize in another module links, since the USTRUCT is not marked LIMENCORE_API -->

## Related

* [Quick Start: Math and String Utilities](limen-core-quickstart-math-and-string.md)
* [Module Overview](limen-core-module-overview.md)
