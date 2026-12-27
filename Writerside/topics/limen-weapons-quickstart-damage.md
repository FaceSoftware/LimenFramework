# Damage

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core",
      "CoreUObject",
      "Engine",
      "LimenWeapons"
  });
  ```
- **Required Setup:** None. No weapon is needed.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's API macro.

### 1. A damage-over-time type

`MyBurnDamage.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "DamageTypes/LimenDamageType.h"
#include "MyBurnDamage.generated.h"

UCLASS()
class MYGAME_API UMyBurnDamage : public ULimenDamageType
{
    GENERATED_BODY()

public:
    virtual float ProcessRawDamage(const float DeltaSeconds, const FDamageParameters& DamageParams) override;
    virtual bool ShouldStopApplyingDamage() const override;

private:
    float Elapsed = 0.f;
};
```

`MyBurnDamage.cpp`:

```cpp
#include "MyBurnDamage.h"

namespace
{
    constexpr float BurnDuration = 3.f;
}

float UMyBurnDamage::ProcessRawDamage(const float DeltaSeconds, const FDamageParameters& DamageParams)
{
    const float Step = FMath::Min(DeltaSeconds, BurnDuration - Elapsed);
    Elapsed += Step;
    return DamageParams.DamageValue * Step; // DamageValue is damage per second
}

bool UMyBurnDamage::ShouldStopApplyingDamage() const
{
    return Elapsed >= BurnDuration;
}
```

### 2. A damageable actor

`MyTarget.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenDamageComponent.h"
#include "GameFramework/Actor.h"
#include "MyTarget.generated.h"

UCLASS()
class MYGAME_API AMyTarget : public AActor
{
    GENERATED_BODY()

public:
    AMyTarget();

    void Ignite();

protected:
    virtual void BeginPlay() override;

    float ApplyArmor(const FDamageParameters& Parameters, const ULimenDamageType* Type) const;

    UFUNCTION()
    void HandleDamage(AController* InstigatorController, AActor* Causer,
        TSubclassOf<ULimenDamageType> DamageType, const FDamageInfo& Damage);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenDamageComponent> DamageComponent;

    float Health = 100.f;
    float Armor = 0.25f;
};
```

`MyTarget.cpp`:

```cpp
#include "MyTarget.h"

#include "MyBurnDamage.h"

AMyTarget::AMyTarget()
{
    bReplicates = true;
    DamageComponent = CreateDefaultSubobject<ULimenDamageComponent>(TEXT("Damage"));
}

void AMyTarget::BeginPlay()
{
    Super::BeginPlay();
    DamageComponent->OnDamageReceived.AddDynamic(this, &AMyTarget::HandleDamage);
    DamageComponent->SetDamageCalculationFunction(this, &AMyTarget::ApplyArmor);
}

float AMyTarget::ApplyArmor(const FDamageParameters& Parameters, const ULimenDamageType* Type) const
{
    return Parameters.DamageValue * (1.f - Armor);
}

void AMyTarget::Ignite()
{
    FDamageParameters Parameters;
    Parameters.DamageValue = 10.f;
    DamageComponent->ApplyDamage(nullptr, this, UMyBurnDamage::StaticClass(), Parameters);
}

void AMyTarget::HandleDamage(AController* InstigatorController, AActor* Causer,
    TSubclassOf<ULimenDamageType> DamageType, const FDamageInfo& Damage)
{
    if (!HasAuthority())
    {
        return;
    }

    Health = FMath::Max(0.f, Health - Damage.DamageParameters.DamageValue);
    UE_LOG(LogTemp, Log, TEXT("Health: %.2f"), Health);
}
```

To make a weapon apply the burn, set `DamageType = UMyBurnDamage::StaticClass();` in the weapon constructor. `BaseDamage` then means damage per second.

The hitscan trace only finds targets that have collision on its trace channel, so give the actor a collision component, for example a static mesh that blocks `Visibility`.

## Verification

1. Place `AMyTarget` in a level and call `Ignite()` on the server.
2. The log shows health falling every frame for about three seconds, ending near `77.50`.
3. No further messages appear after that.

To check the built-in behavior, run the automation tests under `Limen.Weapons.Damage`.

## Common Pitfalls

* **No damage right after `ApplyDamage`.** It is delivered on the component's next tick.
* **Nothing on a client.** `ApplyDamage` only works on the authority.
* **Health changes twice or drifts on clients.** The delegate fires on clients too. Keep the `HasAuthority()` check and replicate health yourself.
* **Template bind does not compile.** The calculation method must be `const`.
* **Handler never called.** It must be a `UFUNCTION()` with the four-parameter signature. Do not name a parameter `Instigator`, which shadows `AActor::Instigator`.
* **Effect never ends.** `ShouldStopApplyingDamage` always returns `false`, and there is no removal API.

## Next Steps
* [Architecture: Damage](limen-weapons-system-damage.md)
* [`ULimenDamageComponent` API Reference](limen-weapons-api-u-limen-damage-component.md)
* [Choose or write a fire method](limen-weapons-quickstart-fire-methods.md)
* [Module Overview](limen-weapons-overview.md)
