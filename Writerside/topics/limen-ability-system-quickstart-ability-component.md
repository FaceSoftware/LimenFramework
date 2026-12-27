# Ability Component

<warning>
<p><code>ULimenAbilityComponent</code> is deprecated in favor of Unreal's Gameplay Ability System. See <a href="limen-ability-system-system-ability-component.md">the architecture page</a>.</p>
</warning>

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenAbilitySystem"` to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "LimenAbilitySystem" });
  ```
- **Required Setup:** None. No Gameplay Tags, Project Settings, or Data Assets are needed. The owning actor must replicate if clients need the objects; `ACharacter` already does.

## Minimal C++ Integration

This character gets two attributes and the built-in sprint ability. It binds to the readiness delegate early enough to receive the server call.

### 1. Include the Required Headers

```cpp
#include "Abilities/LimenVariableMovementAbility.h"
#include "Attributes/LimenHealthAttribute.h"
#include "Attributes/LimenStaminaAttribute.h"
#include "Components/LimenAbilityComponent.h"
```

### 2. Core Usage

`MyAbilityCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyAbilityCharacter.generated.h"

class ULimenAbilityComponent;

UCLASS()
class AMyAbilityCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMyAbilityCharacter();
    virtual void PreInitializeComponents() override;

private:
    void HandleAbilityComponentReady(ULimenAbilityComponent* Component);

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<ULimenAbilityComponent> AbilityComponent;
};
```

`MyAbilityCharacter.cpp`:

```cpp
#include "MyAbilityCharacter.h"

#include "Abilities/LimenVariableMovementAbility.h"
#include "Attributes/LimenHealthAttribute.h"
#include "Attributes/LimenStaminaAttribute.h"
#include "Components/LimenAbilityComponent.h"

AMyAbilityCharacter::AMyAbilityCharacter()
{
    AbilityComponent = CreateDefaultSubobject<ULimenAbilityComponent>(TEXT("AbilityComponent"));

    // Configure only. Objects are created when the component activates.
    AbilityComponent->AddAttributeClass<ULimenHealthAttribute>();
    AbilityComponent->AddAttributeClass<ULimenStaminaAttribute>();
    AbilityComponent->AddAbilityClass<ULimenVariableMovementAbility>();
}

void AMyAbilityCharacter::PreInitializeComponents()
{
    Super::PreInitializeComponents();

    // This runs before the component auto-activates.
    AbilityComponent->OnAbilityComponentReady.BindUObject(this, &AMyAbilityCharacter::HandleAbilityComponentReady);
}

void AMyAbilityCharacter::HandleAbilityComponentReady(ULimenAbilityComponent* Component)
{
    UE_LOG(LogTemp, Log, TEXT("Abilities ready: %d, attributes ready: %d"),
        Component->GetAbilities().Num(), Component->GetAttributes().Num());

    if (ULimenStaminaAttribute* Stamina = Component->GetAttribute<ULimenStaminaAttribute>())
    {
        UE_LOG(LogTemp, Log, TEXT("Stamina: %.0f"), Stamina->GetCurrentValue());
    }
}
```

### 3. Add at Runtime (Optional)

`AddAbility` and `AddAttribute` work on the server after the component has activated, and the new object replicates. Declare this in `AMyAbilityCharacter` (`public:`, with `#include "Templates/SubclassOf.h"` and a `class ULimenAttributeBase;` forward declaration):

```cpp
void GrantAttribute(TSubclassOf<ULimenAttributeBase> AttributeClass);
```

Implement it in `MyAbilityCharacter.cpp`:

```cpp
void AMyAbilityCharacter::GrantAttribute(TSubclassOf<ULimenAttributeBase> AttributeClass)
{
    // Do not add before activation, and do not add the same attribute twice.
    if (!HasAuthority() || !AttributeClass || !AbilityComponent->IsReadyForGameplay()
        || AbilityComponent->GetAttribute(AttributeClass))
    {
        return;
    }

    AbilityComponent->AddAttribute(AttributeClass);
}
```

Clients that are already ready get no new `OnAbilityComponentReady` call, so look the object up when you need it.

## Verification

Spawn the character in Play In Editor. The log shows `Abilities ready: 1, attributes ready: 2` and `Stamina: 100` on the server. In a client and server session, the client prints the same counts after replication completes.

## Common Pitfalls

- **Binding in `BeginPlay`:** the server has already executed the delegate by then. Bind in `PreInitializeComponents`, or check `IsReadyForGameplay()` before you bind.
- **Using `AddAbility` for defaults:** use `AddAbilityClass` in constructors. `AddAbility` creates an object immediately and needs an owner with authority.
- **Adding before activation:** auto-activation replaces the object. With `bAutoActivate` off, or after `DestroyAllAbilities`, a following `Activate(false)` asserts.
- **Single binding:** `OnAbilityComponentReady` is a single-cast delegate. A second `Bind` replaces the first.
- **Client objects are not initialized:** `GetOwner()` inside them is `null`, and calling `ActivateAbility` on them does nothing. Send a server RPC instead.
- **`DeactivateAll...` on death:** abilities and attributes ignore requests until reinitialized. `Activate(false)` restores them on a respawn and resets attribute values.
- **Sprint ability:** stamina also recharges while sprinting, so the default net drain is about 8 per second. See [Abilities](limen-ability-system-system-abilities.md).

## Next Steps

* [Architecture: Ability Component](limen-ability-system-system-ability-component.md)
* [`ULimenAbilityComponent` API Reference](limen-ability-system-api-ulimen-ability-component.md)
* [Quick Start: Abilities](limen-ability-system-quickstart-abilities.md)
