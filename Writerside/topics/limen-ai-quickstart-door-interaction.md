# Door Interaction

## Prerequisites

- **Plugin:** Enable `Limen` in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your game module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenAI", "LimenInteraction", "AIModule", "GameplayTasks", "Core", "CoreUObject", "Engine" });
  ```
  <!-- TODO: the LimenInteraction module as provider of ULimenProximityInteractionComponent is taken from the documentation tree and was not verified against its sources -->
- **Required Setup:**
  - An AI pawn with a `ULimenProximityInteractionComponent`.
  - A door derived from `ALimenDoorBase` that the component can detect.
  - A Blackboard asset with an Object key named `Door`, base class `Actor`.
  - A Behavior Tree asset that uses that Blackboard.
  - A **Nav Mesh Bounds Volume** if the tree moves the AI to the door.

<!-- TODO: verify the collision and range setup that ULimenProximityInteractionComponent needs to detect a door -->

## Minimal C++ Integration

The example assumes a game module named `MyGame`. It creates a character that can use doors and a controller that runs the tree.

### 1. Include the Required Headers

The tasks are placed in the Behavior Tree editor. C++ needs their headers only to subclass or reference them:

```cpp
#include "BTTasks/FindClosestDoor.h"
#include "BTTasks/OpenDoor.h"
```

The pawn needs the interaction component header:

```cpp
#include "Components/Interaction/LimenProximityInteractionComponent.h"
```

### 2. Core Usage

`MyDoorAIController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "MyDoorAIController.generated.h"

UCLASS()
class MYGAME_API AMyDoorAIController : public AAIController
{
    GENERATED_BODY()

protected:
    virtual void OnPossess(APawn* InPawn) override;

private:
    UPROPERTY(EditDefaultsOnly, Category = "AI")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
```

`MyDoorAIController.cpp`:

```cpp
#include "MyDoorAIController.h"

#include "BehaviorTree/BehaviorTree.h"

void AMyDoorAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (BehaviorTreeAsset)
    {
        RunBehaviorTree(BehaviorTreeAsset);
    }
}
```

`MyDoorUserCharacter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyDoorUserCharacter.generated.h"

class ULimenProximityInteractionComponent;

UCLASS()
class MYGAME_API AMyDoorUserCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AMyDoorUserCharacter();

private:
    UPROPERTY(VisibleAnywhere, Category = "Interaction")
    TObjectPtr<ULimenProximityInteractionComponent> ProximityInteraction;
};
```

`MyDoorUserCharacter.cpp`:

```cpp
#include "MyDoorUserCharacter.h"

#include "Components/Interaction/LimenProximityInteractionComponent.h"
#include "MyDoorAIController.h"

AMyDoorUserCharacter::AMyDoorUserCharacter()
{
    ProximityInteraction = CreateDefaultSubobject<ULimenProximityInteractionComponent>(TEXT("ProximityInteraction"));

    AIControllerClass = AMyDoorAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}
```

To assign the tree, create a Blueprint of `AMyDoorAIController`, set `BehaviorTreeAsset`, and use that Blueprint as the character Blueprint's **AI Controller Class**.

### 3. Build the Behavior Tree

```text
Root
└─ Sequence
   ├─ Find Closest Door     DoorActor = Door
   ├─ Move To               Blackboard Key = Door
   ├─ Open Door             DoorActor = Door
   └─ Wait
```

## Verification

1. Place the character near a closed door, within the interaction component's range.
2. Start Play In Editor and watch the Behavior Tree.
3. `Find Closest Door` succeeds and the `Door` key shows the door actor.
4. The character moves to the door and `Open Door` opens it.

On the next loop, `Open Door` fails because the door is already open. This is expected.

## Common Pitfalls

* **Wrong interaction component.** The pawn needs the proximity component. Another `ULimenInteractionComponent` found first makes the search fail.
* **Component on the controller.** The task looks only at the possessed pawn.
* **Door out of range.** The task searches only the actors currently in the component's range. It does not search the level. Use your own logic to bring the AI near a door.
* **Stale key.** If the search fails because the blackboard, pawn, or component is missing, `Door` keeps its old value.
* **Success does not mean open.** `Open Door` succeeds as soon as it calls the door. It does not wait and does not check whether the door accepted the request.
* **Already open doors.** `Find Closest Door` can select one, and `Open Door` then fails.
* **No distance check.** `Open Door` acts on whatever door the key holds, however far away. Keep the move step before it.

## Next Steps

* [Architecture: Door Interaction](limen-ai-system-door-interaction.md)
* [`UFindClosestDoor` API Reference](limen-ai-api-ufind-closest-door.md)
* [Module Overview](limen-ai-overview.md)
