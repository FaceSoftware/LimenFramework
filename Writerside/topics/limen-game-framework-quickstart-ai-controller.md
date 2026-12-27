# AI Controller

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGameFramework", "AIModule" });
  ```
- **Required Setup:**
  - A Behavior Tree asset (with a Blackboard) assigned to `BehaviorTreeAsset` on a Blueprint subclass of the controller.
  - A pawn whose `AIControllerClass` is that subclass.
  - For forgetting stale targets, enable **Forget Stale Actors** in the project's AI System settings.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "AIController/LimenAIControllerBase.h"
```

### 2. Core Usage

`MyAIController.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "AIController/LimenAIControllerBase.h"
#include "MyAIController.generated.h"

class UAISenseConfig_Sight;
class UBehaviorTree;

UCLASS()
class MYGAME_API AMyAIController : public ALimenAIControllerBase
{
	GENERATED_BODY()

public:
	explicit AMyAIController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	bool IsAwareOf(const AActor* Actor) const;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo) override;

	UPROPERTY(EditDefaultsOnly, Category="AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

private:
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;
};
```

`MyAIController.cpp`

```cpp
#include "MyAIController.h"

#include "BehaviorTree/BehaviorTree.h"
#include "Perception/AISenseConfig_Sight.h"

AMyAIController::AMyAIController(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 1500.f;
	SightConfig->LoseSightRadius = 2000.f;
	SightConfig->PeripheralVisionAngleDegrees = 60.f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	Perception->ConfigureSense(*SightConfig);
	Perception->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AMyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// The base class creates the components but does not start a tree.
	if (BehaviorTreeAsset)
	{
		RunBehaviorTree(BehaviorTreeAsset);
	}
}

void AMyAIController::TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo)
{
	Super::TargetPerceptionInfoUpdated(UpdateInfo);

	if (UpdateInfo.Stimulus.WasSuccessfullySensed())
	{
		SetFocus(UpdateInfo.Target.Get());
	}
	else if (GetFocusActor() == UpdateInfo.Target.Get())
	{
		ClearFocus(EAIFocusPriority::Gameplay);
	}
}

bool AMyAIController::IsAwareOf(const AActor* Actor) const
{
	// True for both currently sensed and remembered actors.
	return GetActorStimuli(Actor) != nullptr;
}
```

On the AI pawn's constructor:

```cpp
AIControllerClass = AMyAIController::StaticClass();
AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
```

Pausing and resuming the tree, for example during a cutscene:

```cpp
AIController->PauseBrainLogic(TEXT("Cutscene"));
AIController->ResumeBrainLogic(TEXT("Cutscene"));
```

## Verification

- The behavior tree shows as running in the Behavior Tree debugger after possession.
- The AI turns to face a player who walks into its sight cone and releases focus when sight is lost.
- The Gameplay Debugger's perception view lists the sensed actors.

## Common Pitfalls

- **Nothing happens.** No tree is run and no sense is configured by default.
- **Overrides without `Super`.** The stimulus caches stop updating.
- **`UFUNCTION` on overrides.** Do not repeat it on the overridden perception functions.
- **Stale "most recent" data.** `GetMostRecentActiveStimulus()` remains set after the target is lost.
- **`GetActorStimuliChecked`.** It asserts for unknown actors. Prefer `GetActorStimuli`.

## Next Steps

* [Architecture: AI Controller](limen-game-framework-system-ai-controller.md)
* [`ALimenAIControllerBase` API Reference](limen-game-framework-api-limen-ai-controller-base.md)
* [Module Overview](limen-game-framework-overview.md)
