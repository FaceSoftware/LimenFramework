# Fire Methods

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "LimenCore",
      "LimenInteraction",
      "LimenWeapons"
  });
  ```
- **Required Setup:** A working weapon, as described in [Fire a weapon](limen-weapons-quickstart-weapon-firing.md). For hits, targets need a `ULimenDamageComponent`.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's API macro. Pick one of the three options.

### Option A: tune the built-in hitscan

1. Derive your weapon from `ALimenLineTraceWeapon`.
2. Create a Blueprint child of `LimenLineTraceFireMethod` and set **Bullet Tracer**, **Bullet Hole Decal Material**, **Trace Channel**, or **Debug Mode**.
3. In your weapon Blueprint, set **Fire Method Class** to that child.
4. Optionally, lower **Impact Distance Falloff Multiplier** on the weapon below `1` to reduce damage with range.

### Option B: use projectiles

`MyRocketFireMethod.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "FireMethods/LimenProjectileFireMethod.h"
#include "MyRocketFireMethod.generated.h"

UCLASS()
class MYGAME_API UMyRocketFireMethod : public ULimenProjectileFireMethod
{
    GENERATED_BODY()

public:
    UMyRocketFireMethod();
};
```

`MyRocketFireMethod.cpp`:

```cpp
#include "MyRocketFireMethod.h"

#include "MyRocket.h" // your replicated, self-moving actor

UMyRocketFireMethod::UMyRocketFireMethod()
{
    ProjectileClass = AMyRocket::StaticClass();
    ProjectileMaxFreeFallTime = 5.f;
}
```

In your weapon constructor:

```cpp
FireMethodClass = UMyRocketFireMethod::StaticClass();
```

`AMyRocket` must provide its own movement, collision, and damage.

### Option C: write your own

A simple shotgun. `MyShotgunFireMethod.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "FireMethods/LimenWeaponFireMethod.h"
#include "MyShotgunFireMethod.generated.h"

UCLASS()
class MYGAME_API UMyShotgunFireMethod : public ULimenWeaponFireMethod
{
    GENERATED_BODY()

public:
    virtual void ProcessFire(AController* InController, APawn* InPawn, ALimenWeapon* InWeapon, uint64 InShotsToSimulate) override;
};
```

`MyShotgunFireMethod.cpp`:

```cpp
#include "MyShotgunFireMethod.h"

#include "Actors/LimenWeapon.h"
#include "CollisionQueryParams.h"
#include "Components/LimenDamageComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

void UMyShotgunFireMethod::ProcessFire(AController* InController, APawn* InPawn, ALimenWeapon* InWeapon, uint64 InShotsToSimulate)
{
    if (!IsValid(InController) || !IsValid(InPawn) || !IsValid(InWeapon) || !InWeapon->HasAuthority() || InShotsToSimulate == 0)
    {
        return;
    }
    Super::ProcessFire(InController, InPawn, InWeapon, InShotsToSimulate);

    FVector Start;
    FRotator Rotation;
    if (!InWeapon->GetFiringLocationAndDirection(Start, Rotation))
    {
        return;
    }

    FCollisionQueryParams Query;
    Query.AddIgnoredActor(InWeapon);
    Query.AddIgnoredActor(InPawn);

    constexpr int32 PelletCount = 8;
    for (int32 Pellet = 0; Pellet < PelletCount; ++Pellet)
    {
        const FVector Direction = FMath::VRandCone(Rotation.Vector(), FMath::DegreesToRadians(4.f));
        const FVector End = Start + Direction * InWeapon->GetWeaponRange();

        FHitResult Hit;
        if (!InWeapon->GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query) || !Hit.GetActor())
        {
            continue;
        }

        if (ULimenDamageComponent* Damage = Hit.GetActor()->FindComponentByClass<ULimenDamageComponent>())
        {
            FDamageParameters Parameters;
            Parameters.DamageValue = InWeapon->GetBaseDamage() / PelletCount;
            Parameters.HitComponent = Hit.Component;
            Parameters.HitBoneName = Hit.BoneName;
            Parameters.DamageDirection = (Start - Hit.ImpactPoint).Rotation();
            Damage->ApplyDamage(InController, InWeapon, InWeapon->GetDamageType(), Parameters);
        }
    }
}
```

Select it in your weapon constructor:

```cpp
FireMethodClass = UMyShotgunFireMethod::StaticClass();
```

## Verification

* **Hitscan:** enable **Debug Mode**. A red line appears for three seconds, and the log reports the hit counts.
* **Projectile:** each shot spawns one `AMyRocket`, which disappears after at most five seconds.
* **Custom:** a target in front of the weapon receives one `OnDamageReceived` per pellet that hit.

To check the built-in behavior, run `Limen.Weapons.LineTrace` and `Limen.Weapons.Projectile`.

## Common Pitfalls

* **Projectile method does nothing.** `ProjectileClass` is unset or abstract, or `ProjectileMaxFreeFallTime` is not positive. Ammo is still consumed.
* **Projectile does not appear.** Spawning at the eye viewpoint can be rejected by the actor's spawn collision handling. Override `GetFiringLocationAndDirection` to spawn in front of the pawn.
* **Assertion in `Super::ProcessFire`.** An input was null, or it ran on a client without a local player controller.
* **Hitscan hits nothing.** `WeaponRange` is `0`, the target ignores the trace channel, or it has no damage component.
* **Linker error on `ULimenLineTraceFireMethod`.** The class is not exported. Use `ALimenLineTraceWeapon` or a Blueprint child.
* **Effects missing or doubled on clients.** Tracer and decal multicasts are unreliable, and a predicting client also plays its own copy.

## Next Steps
* [Architecture: Fire Methods](limen-weapons-system-fire-methods.md)
* [`ULimenWeaponFireMethod` API Reference](limen-weapons-api-u-limen-weapon-fire-method.md)
* [Receive damage](limen-weapons-quickstart-damage.md)
* [Module Overview](limen-weapons-overview.md)
