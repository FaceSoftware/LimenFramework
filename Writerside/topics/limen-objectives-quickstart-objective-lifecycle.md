# Objective Lifecycle

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "GameplayTags",
      "LimenCore", "LimenSaveSystem", "LimenObjectives"
  });
  ```
  <!-- TODO: verify whether GameplayTags is required by the LimenCore headers; LimenObjectives itself does not use it -->
- **Required Setup:**
  1. Create a Blueprint subclass of `ALimenObjectivesManager`.
  2. In its class defaults, add your objective classes to **Limen > Setup > Objectives Class List**.
  3. Place **one** instance of that Blueprint in the level. Do not place the objectives themselves.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "Managers/LimenObjective.h"
#include "Managers/LimenObjectivesManager.h"
```

### 2. Core Usage

`MyFindKeysObjective.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Managers/LimenObjective.h"
#include "MyFindKeysObjective.generated.h"

UCLASS()
class MYGAME_API AMyFindKeysObjective : public ALimenObjective
{
	GENERATED_BODY()

public:
	AMyFindKeysObjective();

	/** Call this from your key pickup. */
	void NotifyKeyFound();

protected:
	virtual void ObjectiveStarted_Implementation(APlayerController* PlayerController, APawn* Pawn) override;
	virtual void ObjectiveDataChanged_Implementation(const FObjectiveData& NewData) override;
	virtual void ObjectiveCompleted_Implementation(APlayerController* PlayerController, APawn* Pawn) override;

private:
	static constexpr float RequiredKeys = 3.f;
};
```

`MyFindKeysObjective.cpp`

```cpp
#include "MyFindKeysObjective.h"

AMyFindKeysObjective::AMyFindKeysObjective()
{
	// Must be unique across all objectives: it identifies the save record.
	UniqueName = TEXT("FindKeys");
	Title = NSLOCTEXT("MyGame", "FindKeysTitle", "Find the keys");
	Description = NSLOCTEXT("MyGame", "FindKeysDescription", "Search the house for three keys.");
}

void AMyFindKeysObjective::NotifyKeyFound()
{
	// Neither progress nor completion requires a started objective, so check here.
	if (GetData().State != EObjectiveState::InProgress)
	{
		return;
	}

	const float FoundKeys = GetData().CurrentProgress + 1.f;
	SetObjectiveProgress(FoundKeys, RequiredKeys);

	// Reaching the maximum does not complete the objective by itself.
	if (FoundKeys >= RequiredKeys)
	{
		CompleteObjective();
	}
}

void AMyFindKeysObjective::ObjectiveStarted_Implementation(APlayerController* PlayerController, APawn* Pawn)
{
	SetObjectiveProgress(0.f, RequiredKeys);
}

void AMyFindKeysObjective::ObjectiveDataChanged_Implementation(const FObjectiveData& NewData)
{
	UE_LOG(LogTemp, Log, TEXT("Keys: %.0f/%.0f"), NewData.CurrentProgress, NewData.MaxProgress);
}

void AMyFindKeysObjective::ObjectiveCompleted_Implementation(APlayerController* PlayerController, APawn* Pawn)
{
	UE_LOG(LogTemp, Log, TEXT("Completed: %s"), *GetData().Title.ToString());
}
```

Add `MyFindKeysObjective` to the manager Blueprint's list.

Start it once a player controller possesses a pawn.

`MyCharacter.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

UCLASS()
class MYGAME_API AMyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	virtual void PossessedBy(AController* NewController) override;
};
```

`MyCharacter.cpp`

```cpp
#include "MyCharacter.h"

#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Managers/LimenObjectivesManager.h"
#include "MyFindKeysObjective.h"

void AMyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	APlayerController* PlayerController = Cast<APlayerController>(NewController);
	if (PlayerController == nullptr)
	{
		return;
	}

	const ALimenObjectivesManager* Manager = Cast<ALimenObjectivesManager>(
		UGameplayStatics::GetActorOfClass(this, ALimenObjectivesManager::StaticClass()));
	if (Manager == nullptr)
	{
		return;
	}

	// The class overload matches the exact class. The template overload does not compile for subclasses.
	AMyFindKeysObjective* Objective =
		Cast<AMyFindKeysObjective>(Manager->FindObjective(AMyFindKeysObjective::StaticClass()));
	if (Objective != nullptr)
	{
		// Does nothing if the objective has already started.
		Objective->BindToPlayer(PlayerController, this);
	}
}
```

To list the objective for the character, add a `ULimenObjectiveComponent` as shown in [Objective Tracking](limen-objectives-quickstart-objective-tracking.md).

### 3. Reconnect After Loading or Respawning

After your save code has restored the objective's `SaveGame` data, or after the player receives a new pawn, `BindToPlayer` ignores started objectives. Use `LoadObjectiveForPlayer` instead:

```cpp
if (Objective->GetData().State != EObjectiveState::NotStarted)
{
	Objective->LoadObjectiveForPlayer(PlayerController, PlayerController->GetPawn(), Objective->GetData());
}
```

This does not call `ObjectiveStarted` and does not add the objective to a component. Set up any runtime listeners of your objective in response to `OnObjectiveLoaded` as well.

For capturing the data, see [Object Serialization](limen-save-system-quickstart-object-serialization.md).

## Verification

- The log shows `Keys: 0/3` when the character is first possessed.
- Each `NotifyKeyFound()` call logs the new count.
- The third call also logs `Completed: Find the keys`, and `IsCompleted()` returns `true`.
- Further calls log nothing.

## Common Pitfalls

- **Template lookup.** `FindObjective<AMyFindKeysObjective>()` fails to compile. Use the class overload and `Cast`.
  <!-- BUG: ALimenObjectivesManager::FindObjective<ObjectiveClass>() returns ALimenObjective* as ObjectiveClass* without a cast, so it fails to compile when instantiated with a subclass -->
- **Blueprint subclass in the list.** The class overload matches exactly. If you list a Blueprint child of your objective, search for that class, or loop over `GetObjectivesInstances()` and `Cast`.
- **Null pawn.** A managed objective started without a pawn is `InProgress` but untracked, and a warning is logged.
- **Empty list.** The list is only editable in Blueprint class defaults. A plain `ALimenObjectivesManager` creates nothing.
- **Too early.** Before the manager has initialized, it has no instances.
- **Waiting for auto-completion.** `SetObjectiveProgress` never completes an objective.
- **Shared `UniqueName`.** Every subclass that does not set it uses `DefaultObjectiveName`.

## Next Steps

* [Architecture: Objective Lifecycle](limen-objectives-system-objective-lifecycle.md)
* [`ALimenObjective` API Reference](limen-objectives-api-alimen-objective.md)
* [Objective Tracking](limen-objectives-quickstart-objective-tracking.md)
