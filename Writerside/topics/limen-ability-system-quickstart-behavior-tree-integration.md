# Behavior Tree Integration

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenAbilitySystem"` and the AI modules to your `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "NetCore", "AIModule", "GameplayTasks", "LimenAbilitySystem" });
  ```
- **Required Setup:**
  - An AI pawn with a `ULimenAbilityComponent` that has `ULimenHealthAttribute`, `ULimenStaminaAttribute`, and `ULimenVariableMovementAbility`, such as the character in the [Ability Component quick start](limen-ability-system-quickstart-ability-component.md).
  - A Behavior Tree with a Blackboard containing these keys:

| Key | Type |
| :--- | :--- |
| `SprintAbility` | Object, base class `LimenActiveAbility` |
| `Health` | Object, base class `LimenAttributeBase` |
| `HealthFraction` | Float |
| `IsHealthLow` | Bool |
| `IsSprinting` | Bool |

## Minimal C++ Integration

The controller puts the ability and attribute instances into the blackboard before it starts the tree.

### 1. Include the Required Headers

```cpp
#include "Abilities/LimenVariableMovementAbility.h"
#include "Attributes/LimenHealthAttribute.h"
#include "Components/LimenAbilityComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
```

### 2. Core Usage

`MyAbilityAIController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MyAbilityAIController.generated.h"

class UBehaviorTree;

UCLASS()
class AMyAbilityAIController : public AAIController
{
    GENERATED_BODY()

protected:
    virtual void OnPossess(APawn* InPawn) override;

    UPROPERTY(EditDefaultsOnly, Category="AI")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
```

`MyAbilityAIController.cpp`:

```cpp
#include "MyAbilityAIController.h"

#include "Abilities/LimenVariableMovementAbility.h"
#include "Attributes/LimenHealthAttribute.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/LimenAbilityComponent.h"
#include "GameFramework/Pawn.h"

void AMyAbilityAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (!InPawn || !BehaviorTreeAsset)
    {
        return;
    }

    ULimenAbilityComponent* Abilities = InPawn->FindComponentByClass<ULimenAbilityComponent>();
    if (!Abilities || !Abilities->IsReadyForGameplay())
    {
        return;
    }

    UBlackboardComponent* BlackboardComponent = nullptr;
    if (!UseBlackboard(BehaviorTreeAsset->GetBlackboardAsset(), BlackboardComponent))
    {
        return;
    }

    BlackboardComponent->SetValueAsObject(TEXT("SprintAbility"),
        Abilities->GetAbility<ULimenVariableMovementAbility>());
    BlackboardComponent->SetValueAsObject(TEXT("Health"),
        Abilities->GetAttribute<ULimenHealthAttribute>());

    RunBehaviorTree(BehaviorTreeAsset);
}
```

Set this class (or a Blueprint child with `BehaviorTreeAsset` assigned) as the pawn's **AI Controller Class**, and set **Auto Possess AI** so that both placed and spawned pawns are possessed.

### 3. Build the Tree

1. On the root composite, add the **Read Attribute Value** service:
   - `AttributeInstanceKey` = `Health`
   - `KeyToStoreValue` = `HealthFraction`
   - `ReadValueMethod` = `Fraction`
   - Enable **Call Tick on Search Start**, so that `HealthFraction` is filled before the first decorator check. An unwritten Float key reads `0`.
2. On the same composite, add **Compare Attribute Value**:
   - `AttributeInstance` = `Health`
   - `ValueToCompareAgainst` = `30` (compared with the raw value, not the fraction)
   - `ComparisonOperator` = **Less Than**
   - `ComparisonResult` = `IsHealthLow`
   - Enable **Call Tick on Search Start**.
3. On the same composite, add **Read Ability State**:
   - `AbilityInstanceKey` = `SprintAbility`
   - `KeyToStoreValue` = `IsSprinting`
4. Add a branch with a **Blackboard** decorator: `IsHealthLow` is set. Set **Observer aborts** to **Lower Priority**, and give the composite a lower-priority branch for normal behavior.
5. In that branch, add a **Simple Parallel**:
   - Main task: **Move To** your escape target.
   - Background: a Sequence of **Wait** (0.2 s), **Activate Limen Ability**, **Wait** (2 s), and **Deactivate Limen Ability**. Set both ability tasks' `AbilityInstance` to `SprintAbility`.

The first Wait gives the pawn time to start moving, because the sprint ability cannot be activated at zero velocity.

## Verification

Run the game with the Behavior Tree debugger open. At full health, `HealthFraction` shows `1.0` and `IsHealthLow` is `false`. Lower the pawn's health below 30 on the server, for example with `ModifyValueBy(-80.f)` on its health attribute: `IsHealthLow` becomes `true`, the branch runs, and `IsSprinting` becomes `true` after **Activate Limen Ability** succeeds. It returns to `false` at the next service update after **Deactivate**.

## Common Pitfalls

- **Empty keys:** tasks fail and services silently keep old values. Check that the instances were written.
- **Activating twice:** **Activate Limen Ability** succeeds without restarting an ability that is already active.
- **Aborted branches:** an abort does not deactivate the ability. Add your own deactivation path, or the sprint stays active.
- **Success is not completion:** the tasks finish immediately, regardless of delay or cooldown.
- **Comparison operator:** it has no explicit default. Always select it.
- **Sprint stamina:** when stamina runs out, the ability deactivates itself. Stamina recharges, so a later activation can succeed.
- **Late abilities:** if the component is not ready in `OnPossess`, this example does not start the tree.

## Next Steps

* [Architecture: Behavior Tree Integration](limen-ability-system-system-behavior-tree-integration.md)
* [`UBTTask_LimenActivateAbility` API Reference](limen-ability-system-api-ubt-task-limen-activate-ability.md)
* [Architecture: Abilities](limen-ability-system-system-abilities.md)
