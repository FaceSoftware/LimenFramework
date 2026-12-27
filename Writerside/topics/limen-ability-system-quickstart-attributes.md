# Attributes

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenAbilitySystem"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "LimenAbilitySystem" });
  ```
- **Required Setup:** None.

## Minimal C++ Integration

This example adds health and a custom recharging shield. The shield absorbs damage first, the overflow goes to health, and health freezes at zero.

### 1. Include the Required Headers

```cpp
#include "Attributes/LimenAttributeBase.h"
#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"
```

### 2. Core Usage

`MyShieldAttribute.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Attributes/LimenAttributeBase.h"
#include "MyShieldAttribute.generated.h"

UCLASS()
class UMyShieldAttribute : public ULimenAttributeBase
{
    GENERATED_BODY()

public:
    UMyShieldAttribute()
    {
        MaxValue = 50.f;
        InitialValue = 50.f;
        RechargeRate = 10.f;
        RechargeDelay = FFloatRange::Inclusive(3.f, 3.f);
    }

protected:
    virtual void AttributeEmpty() override
    {
        Super::AttributeEmpty();

        // Reaching zero skips AttributeUpdated, which is what starts the recharge delay.
        AttributeUpdated();
    }
};
```

`MyCombatCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCombatCharacter.generated.h"

class ULimenAbilityComponent;
class ULimenAttributeBase;

UCLASS()
class AMyCombatCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMyCombatCharacter();
    virtual void PreInitializeComponents() override;
    virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
        class AController* EventInstigator, AActor* DamageCauser) override;

private:
    void HandleAbilityComponentReady(ULimenAbilityComponent* Component);
    void HandleHealthChanged(ULimenAttributeBase* Attribute, float NewValue);
    void HandleHealthEmpty(ULimenAttributeBase* Attribute, float NewValue);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenAbilityComponent> AbilityComponent;
};
```

`MyCombatCharacter.cpp`:

```cpp
#include "MyCombatCharacter.h"

#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"
#include "MyShieldAttribute.h"

AMyCombatCharacter::AMyCombatCharacter()
{
    AbilityComponent = CreateDefaultSubobject<ULimenAbilityComponent>(TEXT("AbilityComponent"));
    AbilityComponent->AddAttributeClass<ULimenHealthAttribute>();
    AbilityComponent->AddAttributeClass<UMyShieldAttribute>();
}

void AMyCombatCharacter::PreInitializeComponents()
{
    Super::PreInitializeComponents();
    AbilityComponent->OnAbilityComponentReady.BindUObject(this, &AMyCombatCharacter::HandleAbilityComponentReady);
}

void AMyCombatCharacter::HandleAbilityComponentReady(ULimenAbilityComponent* Component)
{
    if (!Component->IsReadyForGameplay())
    {
        return;
    }

    ULimenHealthAttribute* Health = Component->GetAttribute<ULimenHealthAttribute>();
    if (!Health)
    {
        return;
    }

    // The callback can run again after a reactivation, so avoid duplicate bindings.
    Health->OnAttributeChanged.RemoveAll(this);
    Health->OnAttributeFull.RemoveAll(this);
    Health->OnAttributeEmpty.RemoveAll(this);

    // On the server, Changed does not fire when the value lands on zero or the maximum.
    Health->OnAttributeChanged.AddUObject(this, &AMyCombatCharacter::HandleHealthChanged);
    Health->OnAttributeFull.AddUObject(this, &AMyCombatCharacter::HandleHealthChanged);
    Health->OnAttributeEmpty.AddUObject(this, &AMyCombatCharacter::HandleHealthEmpty);

    // Read the current value once; earlier changes are not replayed.
    HandleHealthChanged(Health, Health->GetCurrentValue());
}

float AMyCombatCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
    AController* EventInstigator, AActor* DamageCauser)
{
    const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
    if (!HasAuthority() || Damage <= 0.f)
    {
        return Damage;
    }

    float Remaining = Damage;
    if (UMyShieldAttribute* Shield = AbilityComponent->GetAttribute<UMyShieldAttribute>())
    {
        // Returns the part of the damage that the shield could not absorb.
        Remaining = Shield->SafeModifyValueBy(-Damage);
    }

    if (ULimenHealthAttribute* Health = AbilityComponent->GetAttribute<ULimenHealthAttribute>())
    {
        Health->ModifyValueBy(-Remaining);
    }

    return Damage;
}

void AMyCombatCharacter::HandleHealthChanged(ULimenAttributeBase* Attribute, float NewValue)
{
    UE_LOG(LogTemp, Log, TEXT("Health: %.0f (%.0f%%)"), NewValue, Attribute->GetCurrentValueAsPercentage());
}

void AMyCombatCharacter::HandleHealthEmpty(ULimenAttributeBase* Attribute, float NewValue)
{
    HandleHealthChanged(Attribute, NewValue);

    if (HasAuthority())
    {
        // A freeze range does not trigger on a move to zero, so freeze explicitly.
        Attribute->FreezeAttribute(true);
    }

    UE_LOG(LogTemp, Log, TEXT("%s died"), *GetName());
}
```

To revive the character on the server, call `Health->FreezeAttribute(false)` and then `Health->Full()`.

## Verification

Apply 70 damage on the server, for example with `UGameplayStatics::ApplyDamage`. The shield absorbs 50 and the log shows `Health: 80 (80%)`. Three seconds later the shield starts to recharge at 10 per second. Apply enough damage to reach zero: `... died` is logged and later damage no longer changes health.

## Common Pitfalls

- **Changing values on a client:** setters do not check authority. The change stays local until replication overwrites it.
- **Listening only to `OnAttributeChanged`:** on the server it misses moves to zero and to the maximum.
- **Freeze at zero with `FreezeRange`:** it does not trigger on moves to a bound. Freeze from `OnAttributeEmpty`, as above.
- **Recharge delay after emptying:** it does not start by itself. See the `AttributeEmpty` override in `UMyShieldAttribute`.
- **Lowering a maximum:** clamping the current value fires `OnAttributeFull`, not `OnAttributeChanged`.
- **Freezing:** frozen attributes ignore `Full()`, `Empty()`, and recharge until you unfreeze them.
- **Blueprint binding:** the delegates are native. Forward them through your own dynamic delegate if Blueprints need them.

## Next Steps

* [Architecture: Attributes](limen-ability-system-system-attributes.md)
* [`ULimenAttributeBase` API Reference](limen-ability-system-api-ulimen-attribute-base.md)
* [Quick Start: Behavior Tree Integration](limen-ability-system-quickstart-behavior-tree-integration.md)
