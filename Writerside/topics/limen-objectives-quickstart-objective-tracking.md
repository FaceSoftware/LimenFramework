# Objective Tracking

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "GameplayTags",
      "UMG", "Slate", "SlateCore",
      "LimenCore", "LimenSaveSystem", "LimenWidgets", "LimenObjectives"
  });
  ```
  <!-- TODO: verify whether GameplayTags is required by the LimenCore headers; LimenObjectives itself does not use it -->
- **Required Setup:** a configured objectives manager in the level with at least one objective, as described in [Objective Lifecycle](limen-objectives-quickstart-objective-lifecycle.md). For UI, a Widget Blueprint derived from `ULimenObjectiveInventory`.

<!-- TODO: verify whether ULimenGameMenuWidget (LimenWidgets) requires further module dependencies or setup -->

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "Components/LimenObjectiveComponent.h"
#include "Managers/LimenObjectivesManager.h"
#include "Widgets/LimenObjectiveInventory.h"
```

### 2. Core Usage

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class ALimenObjective;
class ULimenObjectiveComponent;

UCLASS()
class MYGAME_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMyCharacter();

	virtual void PostInitializeComponents() override;
	virtual void PossessedBy(AController* NewController) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenObjectiveComponent> ObjectiveComponent;

	UFUNCTION()
	void HandleObjectiveAdded(ALimenObjective* Objective);

	UFUNCTION()
	void HandleObjectiveUpdated(ALimenObjective* Objective);

	UFUNCTION()
	void HandleObjectiveCompleted(ALimenObjective* Objective);
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"

#include "Components/LimenObjectiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Managers/LimenObjectivesManager.h"

AMyCharacter::AMyCharacter()
{
	ObjectiveComponent = CreateDefaultSubobject<ULimenObjectiveComponent>(TEXT("ObjectiveComponent"));
}

void AMyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Subscribed here so that the listeners exist before possession.
	ObjectiveComponent->OnNewObjectiveAdded.AddUniqueDynamic(this, &ThisClass::HandleObjectiveAdded);
	ObjectiveComponent->OnObjectiveUpdated.AddUniqueDynamic(this, &ThisClass::HandleObjectiveUpdated);
	ObjectiveComponent->OnObjectiveCompleted.AddUniqueDynamic(this, &ThisClass::HandleObjectiveCompleted);
}

void AMyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	APlayerController* PlayerController = Cast<APlayerController>(NewController);
	const ALimenObjectivesManager* Manager = Cast<ALimenObjectivesManager>(
		UGameplayStatics::GetActorOfClass(this, ALimenObjectivesManager::StaticClass()));
	if (PlayerController == nullptr || Manager == nullptr)
	{
		return;
	}

	// Starts every objective. Filter this list if objectives unlock one by one.
	for (ALimenObjective* Objective : Manager->GetObjectivesInstances())
	{
		if (Objective->GetData().State == EObjectiveState::NotStarted)
		{
			// The manager calls TrackObjective for us.
			Objective->BindToPlayer(PlayerController, this);
		}
		else if (!ObjectiveComponent->IsTrackingObjective(Objective))
		{
			// Restored or previously started: reconnect and track manually.
			Objective->LoadObjectiveForPlayer(PlayerController, this, Objective->GetData());
			ObjectiveComponent->TrackObjective(Objective);
		}
	}
}

void AMyCharacter::HandleObjectiveAdded(ALimenObjective* Objective)
{
	UE_LOG(LogTemp, Log, TEXT("Tracking: %s"), *Objective->GetData().Title.ToString());
}

void AMyCharacter::HandleObjectiveUpdated(ALimenObjective* Objective)
{
	const FObjectiveData& Data = Objective->GetData();
	UE_LOG(LogTemp, Log, TEXT("Progress: %.0f/%.0f"), Data.CurrentProgress, Data.MaxProgress);
}

void AMyCharacter::HandleObjectiveCompleted(ALimenObjective* Objective)
{
	UE_LOG(LogTemp, Log, TEXT("Done: %s"), *Objective->GetData().Title.ToString());
}
```

### 3. Show the Objectives

`MyPlayerController.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

class ULimenObjectiveInventory;

UCLASS()
class MYGAME_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void ShowObjectives();

private:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<ULimenObjectiveInventory> InventoryWidgetClass;
};
```

`MyPlayerController.cpp`

```cpp
#include "MyPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Components/LimenObjectiveComponent.h"
#include "Widgets/LimenObjectiveInventory.h"

void AMyPlayerController::ShowObjectives()
{
	if (!IsLocalController() || GetPawn() == nullptr || InventoryWidgetClass == nullptr)
	{
		return;
	}

	ULimenObjectiveComponent* ObjectiveComponent = GetPawn()->FindComponentByClass<ULimenObjectiveComponent>();
	if (ULimenObjectiveInventory* Inventory = CreateWidget<ULimenObjectiveInventory>(this, InventoryWidgetClass))
	{
		Inventory->BindObjectiveComponent(ObjectiveComponent);
		Inventory->AddToViewport();
	}
}
```

<!-- TODO: verify whether ULimenGameMenuWidget should be opened through a LimenWidgets menu API instead of AddToViewport -->

In the Widget Blueprint, implement **On Objective Component Bound**: check the component is valid, loop over **Get Objectives**, add a row for each, and bind to **On New Objective Added**, **On Objective Updated**, **On Objective Completed**, **On Objectives Loaded**, and **On Objectives Untracked** to refresh the rows.

## Verification

- On first possession, the log shows one `Tracking: <title>` line per objective.
- `LogLimenObjectives` reports `Added new objective` for each.
- Changing an objective's progress logs `Progress: <current>/<max>`.
- Completing an objective logs `Done: <title>`.
- After `ShowObjectives()`, the widget lists the same objectives as `GetObjectives()`.

## Common Pitfalls

- **Expecting `OnNewObjectiveAdded` after a bulk load.** `LoadObjectives` broadcasts `OnObjectivesLoaded` instead.
- **Untrack events during a reload.** `LoadObjectives` reports every previous entry as untracked, including entries it adds again.
- **Reset and load are silent.** `ResetObjective` and `LoadObjectiveForPlayer` raise no component event. Refresh the UI yourself.
- **Subscribing late.** Delegates do not replay. Read `GetObjectives()` and subscribe.
- **Rebinding a widget.** `GetBoundObjectiveComponent` already returns the new component inside the event. Keep your own reference to the old one if you need to unbind from it.
- **Removal does not reset.** Untracking an objective does not return it to `NotStarted`.
- **Clients.** The list is not replicated.

## Next Steps

* [Architecture: Objective Tracking](limen-objectives-system-objective-tracking.md)
* [`ULimenObjectiveComponent` API Reference](limen-objectives-api-ulimen-objective-component.md)
* [Module Overview](limen-objectives-overview.md)
