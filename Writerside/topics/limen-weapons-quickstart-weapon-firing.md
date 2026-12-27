# Weapon Firing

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
- **Required Setup:** A possessed pawn. No Gameplay Tags, Project Settings, or INI entries are read by this system.

This walkthrough targets standalone play or a listen-server host. See [the limitations](limen-weapons-system-weapon-firing.md) before using it on clients.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's API macro.

### 1. Declare the weapon

`MyRifle.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/Weapons/LimenLineTraceWeapon.h"
#include "MyRifle.generated.h"

UCLASS()
class MYGAME_API AMyRifle : public ALimenLineTraceWeapon
{
    GENERATED_BODY()

public:
    AMyRifle(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

    void EquipTo(APawn* Pawn);

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void HandleFired(ALimenWeapon* Weapon);
};
```

### 2. Configure it

`MyRifle.cpp`:

```cpp
#include "MyRifle.h"

#include "GameFramework/Pawn.h"

AMyRifle::AMyRifle(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
    RoundsPerMinute = 600.f;    // 0 (the default) never fires
    bIsAutomatic = true;
    MagazineCapacity = 30;
    InitialAmmo = 30;
    ReloadTimeInSeconds = 2.f;
    BaseDamage = 20.f;
    WeaponRange = 10000.f;
    AINoiseEventLoudness = 1.f; // 0 (the default) is not heard by AI
}

void AMyRifle::BeginPlay()
{
    Super::BeginPlay();
    OnWeaponFired.AddDynamic(this, &AMyRifle::HandleFired);
}

void AMyRifle::EquipTo(APawn* Pawn)
{
    if (!HasAuthority() || !IsValid(Pawn) || !Pawn->GetController())
    {
        return;
    }

    SetOwner(Pawn);
    PickedUp(Pawn->GetController(), Pawn);
}

void AMyRifle::HandleFired(ALimenWeapon* Weapon)
{
    UE_LOG(LogTemp, Log, TEXT("Fired. Rounds left: %d"), Weapon->GetCurrentAmmo());
}
```

`EquipTo` is a minimal way to give the weapon an owner for a first test. It does not attach the weapon or add it to an inventory beyond whatever the item base class does in `PickedUp`. In a full game, use your `LimenInteraction` item pickup flow instead.

<!-- TODO: verify the intended pickup entry point in LimenInteraction and whether calling PickedUp directly is sufficient -->

### 3. Drive the trigger

In your character, keep a reference to the weapon and forward your input actions:

```cpp
// Header: UPROPERTY() TObjectPtr<ALimenWeapon> Weapon;
// Source: #include "Actors/LimenWeapon.h"

void AMyCharacter::StartFire()
{
    if (IsValid(Weapon))
    {
        Weapon->HoldTrigger();
    }
}

void AMyCharacter::StopFire()
{
    if (IsValid(Weapon))
    {
        Weapon->StopHoldingTrigger();
    }
}
```

Spawn and equip it, for example from the server-side `BeginPlay` of an already possessed character:

```cpp
// #include "MyRifle.h"
if (AMyRifle* Rifle = GetWorld()->SpawnActor<AMyRifle>(GetActorLocation(), GetActorRotation()))
{
    Rifle->EquipTo(this);
    Weapon = Rifle;
}
```

If the character is not possessed yet at `BeginPlay`, `EquipTo` does nothing. Call it from `PossessedBy` in that case.

### 4. Add view recoil (optional)

`MyRifleRecoil.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Recoil/LimenProceduralRecoil.h"
#include "MyRifleRecoil.generated.h"

UCLASS()
class MYGAME_API UMyRifleRecoil : public ULimenProceduralRecoil
{
    GENERATED_BODY()

public:
    UMyRifleRecoil();
};
```

`MyRifleRecoil.cpp`:

```cpp
#include "MyRifleRecoil.h"

UMyRifleRecoil::UMyRifleRecoil()
{
    PitchRange = FFloatRange(0.4f, 0.8f); // degrees per shot, positive kicks up
    YawRange = FFloatRange(-0.3f, 0.3f);
}
```

Select it in the `AMyRifle` constructor:

```cpp
// #include "MyRifleRecoil.h"
RecoilClass = UMyRifleRecoil::StaticClass();
```

The weapon creates the object in `BeginPlay`, so no other calls are needed.

## Verification

1. Play in the editor and hold the fire input.
2. The log prints about ten "Fired" lines per second, and the count drops from 29 to 0.
3. `IsHoldingTrigger()` returns `true` while the input is held.
4. With the recoil class set, the view climbs while firing and settles back after you release the input.
5. Place an actor with a damage component in front of the pawn to confirm hits. See [Receive damage](limen-weapons-quickstart-damage.md).

To check the built-in firing behavior, run the automation tests under `Limen.Weapons.Trigger`. They do not cover recoil.

## Common Pitfalls

* **Nothing fires.** Check `RoundsPerMinute > 0`, `CurrentAmmo > 0`, and that `PickedUp` ran with a valid controller and pawn.
* **Ammo drops but nothing is hit.** The weapon derives from `ALimenWeapon` and still uses the base fire method. Derive from `ALimenLineTraceWeapon` or set `FireMethodClass`.
* **Only one shot per press.** `bIsAutomatic` is `false`.
* **No recoil.** All three ranges default to `0..0`, or the owner pawn is not locally controlled.
* **Looping muzzle effects stop on other clients.** Observers call `StopWeaponFire` while the server is still firing. See [the limitations](limen-weapons-system-weapon-firing.md). Time effects from `OnWeaponFired` instead.
* **Client input is ignored.** The weapon is not an autonomous proxy on that client. Call a server RPC on your pawn and invoke `HoldTrigger` on the server.
* **Blueprint cannot find `HoldTrigger`.** It is C++ only. Add `BlueprintCallable` wrappers on your pawn or weapon.

## Next Steps
* [Architecture: Weapon Firing](limen-weapons-system-weapon-firing.md)
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Ammunition and Reload](limen-weapons-quickstart-ammunition-and-reload.md)
* [Module Overview](limen-weapons-overview.md)
