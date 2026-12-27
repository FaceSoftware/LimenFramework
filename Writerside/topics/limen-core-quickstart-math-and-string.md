# Math and String Utilities

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs `Core`, `CoreUObject` and `Engine`.

## Minimal C++ Integration

### 1. Include the Required Headers

`LimenMath.h` only forward declares `FConeData`, so include `LimenCoreMath.h` to build a cone.

```cpp
#include "BlueprintLibraries/LimenMath.h"
#include "BlueprintLibraries/LimenString.h"
#include "Namespaces/LimenCoreMath.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
```

### 2. Core Usage

```cpp
void RunLimenMathExample(AActor* Owner, const TArray<AActor*>& Candidates)
{
    if (!IsValid(Owner) || !Owner->GetWorld())
    {
        return;
    }

    const FVector Origin = Owner->GetActorLocation();

    // Closest actor and the signed angle toward it.
    if (const AActor* Closest = ULimenMath::GetClosestActorTo(Origin, Candidates))
    {
        const float Angle = ULimenMath::SignedAngleAroundAxis(
            Owner->GetActorForwardVector(),
            Closest->GetActorLocation() - Origin,
            FVector::UpVector);
        UE_LOG(LogTemp, Log, TEXT("Closest: %s at %.1f degrees"), *Closest->GetName(), Angle);
    }

    // Cone query: 45 degree opening, 10 m long, 0.01 sweeps per unit = 10 sweeps.
    const FConeData Cone = FConeData::FromAngle(Origin, Owner->GetActorQuat(), 45.f, 1000.f);
    const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LimenConeExample), false, Owner);
    const FCollisionResponseParams ResponseParams;
    TArray<FHitResult> Hits;
    ULimenMath::ConeTraceMultiByProfile(Owner->GetWorld(), Cone, FName(TEXT("OverlapAll")),
        Hits, QueryParams, ResponseParams, 0.01f);
    UE_LOG(LogTemp, Log, TEXT("Actors in cone volume: %d"), Hits.Num());

    // Wrapping and clamping.
    const float Heading = ULimenMath::WrappedClamp(-90.f, 0.f, 360.f); // 270
    const FVector Clamped = Limen::Math::ClampAxis(
        FVector(500.f, -500.f, 0.f), FVector(-100.f), FVector(100.f)); // (100, -100, 0)

    // Directions.
    const EDirection3D Back = GetOppositeDirection(EDirection3D::Forward);
    const FVector BackVector = GetDirectionVector(Back); // (-1, 0, 0)

    // Orbit a point without moving anything.
    const FVector Orbited = ULimenMath::RotatePointAroundPoint(
        Origin + FVector(100.f, 0.f, 0.f), Origin, 90.0).GetLocation();

    // Decimal arithmetic on digit strings.
    const FLimenStringNumber A{FString(TEXT("0.1"))};
    const FLimenStringNumber B{FString(TEXT("0.2"))};
    UE_LOG(LogTemp, Log, TEXT("0.1 + 0.2 = %s"), *(A + B).ToString()); // 0.3

    // Split "1920x1080", guarding the index.
    const FString Size = TEXT("1920x1080");
    int32 Separator = INDEX_NONE;
    if (Size.FindChar(TEXT('x'), Separator))
    {
        FString Width;
        FString Height;
        ULimenString::SplitStringAtIndex(Size, Separator, Width, Height);
        UE_LOG(LogTemp, Log, TEXT("Width %s, Height %s"), *Width, *Height);
    }

    UE_LOG(LogTemp, Log, TEXT("Heading %.0f, Clamped %s, Back %s, Orbited %s"),
        Heading, *Clamped.ToString(), *BackVector.ToString(), *Orbited.ToString());
}
```

## Verification

Call the function from `BeginPlay` with a few actors and check the Output Log:

* `0.1 + 0.2 = 0.3`
* `Width 1920, Height 1080`
* `Heading 270`
* The cone count rises when you place actors with collision in front of the owner.

To see the sweep circles, set `bDebugQuery = true` on a non-const `FCollisionQueryParams` and pass `false` as the final `bThreadSafe` argument, on the game thread.

The module's automation tests under the `Limen.Core.Math`, `Limen.Core.String` and `Limen.Core.StringNumber` names cover many of these behaviors.

## Common Pitfalls

* **Cone resolution is per centimetre.** Start around `0.01` to `0.05`, not `1`.
* **A `false` cone result does not mean no hits.** It only means nothing blocked. Inspect `OutHits`.
* **The cone is approximate.** Actors slightly behind the apex or beyond the base can be returned.
* **`FLimenStringNumber` does not validate plain text** and does not propagate `NaN`. Validate input and check division results.
* **`SplitStringAtIndex` asserts** on an out-of-range index.
* **`QuantizeWithHysteresis` is effectively stateless;** implement your own state if you need true hysteresis.
* **`RotatePawnAroundPoint` replaces the control rotation.**

## Next Steps

* [Architecture: Math and String Utilities](limen-core-system-math-and-string.md)
