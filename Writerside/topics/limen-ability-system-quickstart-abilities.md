# Abilities

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenAbilitySystem"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "LimenAbilitySystem" });
  ```
- **Required Setup:** None.

## Minimal C++ Integration

This example writes a one-shot dash with a two-second cooldown and a passive health regeneration, then triggers the dash through a server RPC.

### 1. Include the Required Headers

```cpp
#include "Abilities/LimenActiveAbility.h"
#include "Abilities/LimenPassiveAbility.h"
#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"
```

### 2. Core Usage

`MyDashAbility.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Abilities/LimenActiveAbility.h"
#include "MyDashAbility.generated.h"

UCLASS()
class UMyDashAbility : public ULimenActiveAbility
{
    GENERATED_BODY()

public:
    UMyDashAbility();

protected:
    virtual void AbilityActivated(AController* Controller, APawn* Pawn) override;

private:
    UPROPERTY(EditDefaultsOnly, Category="Dash")
    float DashStrength = 1500.f;
};
```

`MyDashAbility.cpp`:

```cpp
#include "MyDashAbility.h"

#include "GameFramework/Character.h"

UMyDashAbility::UMyDashAbility()
{
    AbilityCooldown = 2.f;
    bIsOneShot = true;
}

void UMyDashAbility::AbilityActivated(AController* Controller, APawn* Pawn)
{
    Super::AbilityActivated(Controller, Pawn);

    if (ACharacter* Character = Cast<ACharacter>(Pawn))
    {
        Character->LaunchCharacter(Character->GetActorForwardVector() * DashStrength, true, false);
    }
}
```

`MyRegenAbility.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Abilities/LimenPassiveAbility.h"
#include "MyRegenAbility.generated.h"

UCLASS()
class UMyRegenAbility : public ULimenPassiveAbility
{
    GENERATED_BODY()

public:
    virtual void Tick(float DeltaTime) override;
};
```

`MyRegenAbility.cpp`:

```cpp
#include "MyRegenAbility.h"

#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"

void UMyRegenAbility::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const ULimenAbilityComponent* Component = GetOwnerAbilityComponent();
    if (!Component)
    {
        return;
    }

    ULimenHealthAttribute* Health = Component->GetAttribute<ULimenHealthAttribute>();
    if (Health && !Health->IsEmpty())
    {
        Health->ModifyValueBy(2.f * DeltaTime);
    }
}
```

`MyDashCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyDashCharacter.generated.h"

class ULimenAbilityComponent;
class ULimenActiveAbility;

UCLASS()
class AMyDashCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMyDashCharacter();
    virtual void PreInitializeComponents() override;

    // Call this from your input binding on the owning client.
    UFUNCTION(Server, Reliable, BlueprintCallable)
    void Server_Dash();

private:
    void HandleAbilityComponentReady(ULimenAbilityComponent* Component);

    UFUNCTION()
    void HandleDashActivated(ULimenActiveAbility* Ability);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenAbilityComponent> AbilityComponent;
};
```

`MyDashCharacter.cpp`:

```cpp
#include "MyDashCharacter.h"

#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"
#include "MyDashAbility.h"
#include "MyRegenAbility.h"

AMyDashCharacter::AMyDashCharacter()
{
    AbilityComponent = CreateDefaultSubobject<ULimenAbilityComponent>(TEXT("AbilityComponent"));
    AbilityComponent->AddAttributeClass<ULimenHealthAttribute>();
    AbilityComponent->AddAbilityClass<UMyDashAbility>();
    AbilityComponent->AddAbilityClass<UMyRegenAbility>();
}

void AMyDashCharacter::PreInitializeComponents()
{
    Super::PreInitializeComponents();
    AbilityComponent->OnAbilityComponentReady.BindUObject(this, &AMyDashCharacter::HandleAbilityComponentReady);
}

void AMyDashCharacter::HandleAbilityComponentReady(ULimenAbilityComponent* Component)
{
    if (!Component->IsReadyForGameplay())
    {
        return;
    }

    if (UMyDashAbility* Dash = Component->GetAbility<UMyDashAbility>())
    {
        // Fires on the server and on clients.
        Dash->OnAbilityActivated.AddUniqueDynamic(this, &AMyDashCharacter::HandleDashActivated);
    }
}

void AMyDashCharacter::Server_Dash_Implementation()
{
    if (UMyDashAbility* Dash = AbilityComponent->GetAbility<UMyDashAbility>())
    {
        Dash->ActivateAbility(GetController(), this);
    }
}

void AMyDashCharacter::HandleDashActivated(ULimenActiveAbility* Ability)
{
    UE_LOG(LogTemp, Log, TEXT("%s dashed"), *GetName());
}
```

For a sustained ability (`bIsOneShot == false`), add a second server RPC that calls `DeactivateAbility(GetController(), this)`.

## Verification

Call `Server_Dash()`. The character launches forward and `... dashed` appears in the log on every instance that receives the actor. A second call within two seconds does nothing. On the server, `GetRemainingCooldownTime()` counts down from `2`.

## Common Pitfalls

- **Activating on a client:** the client's ability is not initialized, so the call returns without any error. Use a server RPC.
- **Reading cooldown for UI on a client:** cooldown and enabled state are not replicated, and `IsOnCooldown()` is always `false` there. Replicate the values yourself, or start a client-side timer from `OnAbilityActivated` using `GetFullCooldownTime()`. `IsActive()` is replicated, but a one-shot without delay never appears active.
- **Declaring a `Server` RPC on the ability:** it does not run in standalone. Declare the RPC on the actor, as above.
- **Forgetting `Super`:** `Initialize` and `Deinitialize` manage the owner, state, and timers. Always call the parent implementation.
- **Using attributes in `Initialize`:** attributes are initialized after all abilities.
- **Cleanup in `Deinitialize`:** it can run twice, and `GetOwner()` is `null` the second time.
- **Overriding `CanDeactivateAbility`:** returning `false` blocks `DeactivateAbility`, but not `Disable()` or forced deactivation.
- **Calling `Super::CanActivateAbility()`:** an override must include it, or cooldown, enabled, and active checks are lost.

## Next Steps

* [Architecture: Abilities](limen-ability-system-system-abilities.md)
* [`ULimenActiveAbility` API Reference](limen-ability-system-api-ulimen-active-ability.md)
* [Quick Start: Attributes](limen-ability-system-quickstart-attributes.md)
