# Movement &amp; Targeting

## Prerequisites

- **Plugin:** Enable `Limen` in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your game module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAI", "AIModule", "GameplayTasks", "Core", "CoreUObject", "Engine" });
  ```
- **Required Setup:**
  - A **Nav Mesh Bounds Volume** covering the play area.
  - A character that the AI controller can move.
  - A Blackboard asset with these keys:

    | Key | Type |
    | :--- | :--- |
    | `TargetActor` | Object, base class `Actor` |
    | `TargetLocation` | Vector |

  - A Behavior Tree asset that uses that Blackboard.

## Minimal C++ Integration

The example assumes a game module named `MyGame`. The controller runs the tree and stores the first player pawn as the target. The `LimenAI` nodes are used as they are.

### 1. Include the Required Headers

The nodes are placed in the Behavior Tree editor. C++ needs a node header only to subclass or reference the class:

```cpp
#include "BTTasks/ChasePlayer.h"
#include "BTTasks/MoveAwayFromActor.h"
#include "BTService/BTService_GetActorLocation.h"
#include "BTService/LimenBTService_SetFocus.h"
```

### 2. Core Usage

`MyChaserController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MyChaserController.generated.h"

UCLASS()
class MYGAME_API AMyChaserController : public AAIController
{
    GENERATED_BODY()

protected:
    virtual void OnPossess(APawn* InPawn) override;

private:
    UPROPERTY(EditDefaultsOnly, Category = "AI")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
```

`MyChaserController.cpp`:

```cpp
#include "MyChaserController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"

void AMyChaserController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (BehaviorTreeAsset && RunBehaviorTree(BehaviorTreeAsset))
    {
        GetBlackboardComponent()->SetValueAsObject(TEXT("TargetActor"), UGameplayStatics::GetPlayerPawn(this, 0));
    }
}
```

### 3. Build the Behavior Tree

```text
Root
└─ Selector
   ├─ Sequence            [Decorator: your own "should flee" condition]
   │  ├─ Move Away From Actor      TargetActor = TargetActor, Radius = 5000
   │  └─ Wait
   └─ Sequence            [Decorator: TargetActor is set, Observer aborts: Both]
      │  [Service: Get Actor Location   Target = TargetActor, OutLocation = TargetLocation]
      │  [Service: Set gameplay focus   Blackboard Key = TargetActor]
      └─ Chase Player  PlayerId = 0
```

`Chase Player` reads `PlayerId`, not the blackboard. The services and the retreat task read `TargetActor`.

## Verification

1. Set the character's **AI Controller Class** to a Blueprint of `AMyChaserController` and assign `BehaviorTreeAsset`.
2. Press **P** in the level viewport to check that the navigation mesh is present.
3. Start Play In Editor and open the Behavior Tree. The chase branch is active, the character follows and faces the player, and `TargetLocation` updates in the blackboard view.
4. `Chase Player` stays active while the character moves and finishes when the move ends.

## Common Pitfalls

* **Short retreats.** The destination is random and can be close to the pawn. `Radius` is not a minimum retreat distance.
* **Expecting the retreat task to wait.** It returns `Succeeded` as soon as the request is accepted. Follow it with a wait.
* **Target set before the player exists.** If `GetPlayerPawn` returns `nullptr` during `OnPossess`, `TargetActor` stays empty. Set it again later, for example from your perception handler.
* **Mismatched players.** `PlayerId` and the `TargetActor` key are independent. Keep them pointing at the same player.
* **No navigation data.** `Move Away From Actor` returns `Failed`.
* **Unset keys.** Assign every blackboard key in the node details.

## Next Steps

* [Architecture: Movement &amp; Targeting](limen-ai-system-movement-and-targeting.md)
* [`UChasePlayer` API Reference](limen-ai-api-uchase-player.md)
* [Module Overview](limen-ai-overview.md)
