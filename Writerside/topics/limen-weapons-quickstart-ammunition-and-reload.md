# Ammunition and Reload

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
- **Required Setup:**
  - A working weapon, as described in [Fire a weapon](limen-weapons-quickstart-weapon-firing.md). This page reuses `AMyRifle`.
  - A `ULimenInventoryComponent` on the owner pawn.

<!-- TODO: verify any ULimenInventoryComponent setup, such as capacity limits, in the LimenInteraction module -->

## Minimal C++ Integration

Replace `MYGAME_API` with your module's API macro.

### 1. Declare an ammo type

`MyRifleRound.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenAmmo.h"
#include "MyRifleRound.generated.h"

UCLASS()
class MYGAME_API AMyRifleRound : public ALimenAmmo
{
    GENERATED_BODY()
};
```

### 2. Make the weapon accept it

In the `AMyRifle` constructor:

```cpp
// #include "MyRifleRound.h"
CompatibleAmmo = AMyRifleRound::StaticClass();
MagazineCapacity = 30;
InitialAmmo = 30;
ReloadTimeInSeconds = 2.f;
```

### 3. Give the pawn spare rounds

```cpp
#include "Components/LimenInventoryComponent.h"
#include "MyRifleRound.h"

void AMyCharacter::GrantRounds(const int32 Count)
{
    ULimenInventoryComponent* Inventory = FindComponentByClass<ULimenInventoryComponent>();
    if (!HasAuthority() || Inventory == nullptr)
    {
        return;
    }

    for (int32 Index = 0; Index < Count; ++Index)
    {
        AMyRifleRound* Round = GetWorld()->SpawnActor<AMyRifleRound>();
        if (Round != nullptr && !Inventory->AddItem(Round))
        {
            Round->Destroy();
            break;
        }
    }
}
```

### 4. Reload and update the HUD

```cpp
// Header
UFUNCTION()
void HandleAmmoUpdated(const int32 CurrentAmmo);

UFUNCTION()
void HandleReloadStarted(ALimenWeapon* ReloadingWeapon, const float ReloadTime);

UFUNCTION()
void HandleReloadCanceled(ALimenWeapon* ReloadingWeapon, const float ReloadTime);

// Source: #include "Actors/LimenWeapon.h"
void AMyCharacter::BindAmmo()
{
    if (IsValid(Weapon))
    {
        Weapon->OnAmmoUpdated.AddUniqueDynamic(this, &AMyCharacter::HandleAmmoUpdated);
        Weapon->OnWeaponReload.AddUniqueDynamic(this, &AMyCharacter::HandleReloadStarted);
        Weapon->OnWeaponReloadCanceled.AddUniqueDynamic(this, &AMyCharacter::HandleReloadCanceled);
        HandleAmmoUpdated(Weapon->GetCurrentAmmo()); // no initial broadcast
    }
}

void AMyCharacter::Reload()
{
    if (IsValid(Weapon))
    {
        Weapon->StartReloading(); // does nothing if CanReload() is false
    }
}

void AMyCharacter::HandleAmmoUpdated(const int32 CurrentAmmo)
{
    UE_LOG(LogTemp, Log, TEXT("Ammo: %d"), CurrentAmmo);
}

void AMyCharacter::HandleReloadStarted(ALimenWeapon* ReloadingWeapon, const float ReloadTime)
{
    // Start the reload animation here.
    UE_LOG(LogTemp, Log, TEXT("Reload started: %.1f s"), ReloadTime);
}

void AMyCharacter::HandleReloadCanceled(ALimenWeapon* ReloadingWeapon, const float ReloadTime)
{
    // Stop the reload animation here.
    UE_LOG(LogTemp, Log, TEXT("Reload canceled"));
}
```

To cancel, call `Weapon->StopReloading()`.

## Verification

1. Call `BindAmmo()` and `GrantRounds(45)`, then fire ten rounds. The log shows the count falling to 20.
2. Reload. The log shows "Reload started", `IsReloading()` is `true` for two seconds, then the log shows 30.
3. The inventory now holds 35 rounds: `Inventory->PeekItems(AMyRifleRound::StaticClass()).Num()`.
4. Fire a few rounds, then call `StopReloading()` during a reload. The log shows "Reload canceled", and the magazine and inventory do not change.

To check the built-in behavior, run the automation tests under `Limen.Weapons.Ammo`.

## Common Pitfalls

* **Reload does nothing.** `CompatibleAmmo` is unset, the pawn has no inventory component, the rounds are of another class, the magazine is full, or `MagazineCapacity` is `0`.
* **Reload is instant.** `ReloadTimeInSeconds` is still `0`.
* **Owning client gets no reload delegates.** The server started the reload. Start it on the owning client so that it is predicted.
* **Instant reload reports out of order.** With a zero duration, `OnAmmoUpdated` is broadcast before `OnWeaponReload`.
* **`IsReloading()` is true in the ammo handler.** `OnAmmoUpdated` is broadcast before the flag is cleared.
* **Calling from a client.** `StartReloading` is ignored unless the weapon is an autonomous proxy. Route through a server RPC on your pawn.

## Next Steps
* [Architecture: Ammunition and Reload](limen-weapons-system-ammunition-and-reload.md)
* [`ALimenWeapon` API Reference](limen-weapons-api-a-limen-weapon.md)
* [Fire a weapon](limen-weapons-quickstart-weapon-firing.md)
* [Module Overview](limen-weapons-overview.md)
