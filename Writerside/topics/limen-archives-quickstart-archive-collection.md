# Archive Collection

## Prerequisites
- **Plugin:** `LimenInteraction` enabled in your `.uproject` or `.uplugin`. It depends on `LimenCore` and `Niagara`.
- **Module Dependency:** Add `"LimenArchives"` to your module's `.Build.cs`, with the modules that the example uses directly:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "UMG",
      "LimenArchives", "LimenStorage", "LimenWidgets"
  });
  ```
- **Required Setup:** None. There are no Gameplay Tags, project settings, or data assets.

## Minimal C++ Integration

The example defines one journal entry and a reader widget, then collects and opens the entry from an actor. It assumes these files are in your game module.

### 1. Include the Required Headers
```cpp
#include "Archives/LimenArchive.h"
#include "Subsystems/LimenArchiveSubsystem.h"
#include "UMG/LimenArchiveDisplayWidget.h"
```

### 2. Core Usage

#### Define the entry and the widget

`MyArchiveTypes.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Archives/LimenArchive.h"
#include "UMG/LimenArchiveDisplayWidget.h"
#include "MyArchiveTypes.generated.h"

UCLASS(Blueprintable)
class UMyExplorerJournal : public ULimenArchive
{
	GENERATED_BODY()

public:
	UMyExplorerJournal()
	{
		DevelopmentName = TEXT("archive_explorer_journal");
		Category = NSLOCTEXT("MyGame", "JournalCategory", "Journals");
		DisplayName = NSLOCTEXT("MyGame", "JournalName", "Explorer's Journal");
		Paragraphs = {
			NSLOCTEXT("MyGame", "JournalParagraph1", "Day one. The door would not open."),
			NSLOCTEXT("MyGame", "JournalParagraph2", "Day two. I found the key.")
		};
	}
};

UCLASS()
class UMyArchiveWidget : public ULimenArchiveDisplayWidget
{
	GENERATED_BODY()

public:
	// Archive is protected in the base class and has no setter.
	void SetArchive(ULimenArchive* InArchive) { Archive = InArchive; }
};
```

#### Collect and read the entry

`MyArchiveReader.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyArchiveReader.generated.h"

class ULimenArchive;
class ULimenArchiveSubsystem;

UCLASS()
class AMyArchiveReader : public AActor
{
	GENERATED_BODY()

public:
	AMyArchiveReader();

	UFUNCTION(BlueprintCallable, Category="My Game|Archives")
	void CollectJournal();

	UFUNCTION(BlueprintCallable, Category="My Game|Archives")
	void OpenJournal(APlayerController* PlayerController);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere)
	TSubclassOf<ULimenArchive> JournalClass;

private:
	ULimenArchiveSubsystem* GetArchives() const;

	UFUNCTION()
	void HandleArchiveAdded(ULimenArchive* Archive);
};
```

`MyArchiveReader.cpp`:

```cpp
#include "MyArchiveReader.h"

#include "Blueprint/UserWidget.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "MyArchiveTypes.h"
#include "Subsystems/LimenArchiveSubsystem.h"

AMyArchiveReader::AMyArchiveReader()
{
	JournalClass = UMyExplorerJournal::StaticClass();
}

void AMyArchiveReader::BeginPlay()
{
	Super::BeginPlay();

	if (ULimenArchiveSubsystem* Archives = GetArchives())
	{
		Archives->OnArchiveAdded.AddUniqueDynamic(this, &ThisClass::HandleArchiveAdded);
	}
}

void AMyArchiveReader::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULimenArchiveSubsystem* Archives = GetArchives())
	{
		Archives->OnArchiveAdded.RemoveDynamic(this, &ThisClass::HandleArchiveAdded);
	}

	Super::EndPlay(EndPlayReason);
}

ULimenArchiveSubsystem* AMyArchiveReader::GetArchives() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<ULimenArchiveSubsystem>() : nullptr;
}

void AMyArchiveReader::CollectJournal()
{
	ULimenArchiveSubsystem* Archives = GetArchives();
	if (!Archives || !JournalClass || JournalClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return;
	}

	// AddArchive only rejects the same object, so check by class here.
	if (!Archives->GetItem(JournalClass))
	{
		Archives->AddArchive(NewObject<ULimenArchive>(Archives, JournalClass));
	}
}

void AMyArchiveReader::OpenJournal(APlayerController* PlayerController)
{
	ULimenArchiveSubsystem* Archives = GetArchives();
	if (!Archives || !JournalClass || !PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	// Use the stored instance: it carries the read state and is bound to saving.
	ULimenArchive* Journal = Cast<ULimenArchive>(Archives->GetItem(JournalClass));
	if (!Journal)
	{
		return;
	}

	const TSubclassOf<ULimenArchiveDisplayWidget> WidgetClass = Journal->GetDisplayWidgetClass();
	UMyArchiveWidget* Widget = WidgetClass
		? Cast<UMyArchiveWidget>(CreateWidget<ULimenArchiveDisplayWidget>(PlayerController, WidgetClass))
		: nullptr;

	if (Widget)
	{
		Widget->SetArchive(Journal);
		Widget->AddToViewport();
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("%s"), *Journal->GetFullText().ToString());
	}

	Journal->SetHasBeenRead();
}

void AMyArchiveReader::HandleArchiveAdded(ULimenArchive* Archive)
{
	UE_LOG(LogTemp, Log, TEXT("Archive added: %s"), *Archive->GetDisplayName().ToString());
}
```

To show a real screen, create a Widget Blueprint derived from `UMyArchiveWidget`, then a Blueprint child of `UMyExplorerJournal` that sets **Display Widget Class** to it. Assign that child to `JournalClass` on the reader. `Archive` is set before `AddToViewport`, so read it in **Construct**, not **On Initialized**.

### 3. List collected archives in Blueprint (optional)

The collection queries are C++ only. This function library exposes the list.

`MyArchiveLibrary.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MyArchiveLibrary.generated.h"

class ULimenArchive;

UCLASS()
class UMyArchiveLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="My Game|Archives", meta=(WorldContext="WorldContextObject"))
	static TArray<ULimenArchive*> GetCollectedArchives(const UObject* WorldContextObject);
};
```

`MyArchiveLibrary.cpp`:

```cpp
#include "MyArchiveLibrary.h"

#include "Archives/LimenArchive.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystems/LimenArchiveSubsystem.h"

TArray<ULimenArchive*> UMyArchiveLibrary::GetCollectedArchives(const UObject* WorldContextObject)
{
	const UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContextObject);
	const ULimenArchiveSubsystem* Archives = GameInstance ? GameInstance->GetSubsystem<ULimenArchiveSubsystem>() : nullptr;

	return Archives ? Archives->GetItems<ULimenArchive>() : TArray<ULimenArchive*>();
}
```

## Verification

1. Place `AMyArchiveReader` in a level and start Play In Editor.
2. Call `CollectJournal`. The log shows `Archive added: Explorer's Journal`.
3. Call `OpenJournal` with the local player controller. The widget appears, or the paragraphs are logged.
4. Stop and start the session. `HasSavedData()` on the subsystem returns `true`, and `OpenJournal` works without collecting again. The restored entry reports `HasBeenRead() == true`.

The data is in the `ArchivesData` slot, which on desktop is normally under `Saved/SaveGames/`. Delete it to test a first run again.

## Common Pitfalls

* **Waiting for `OnArchiveAdded` to fill a menu.** Restored entries do not broadcast it. Query the collection when the menu opens.
* **Marking an unregistered object as read.** `SetHasBeenRead()` is only saved for entries in the collection.
* **Adding a new instance every time.** `AddArchive` accepts a second instance of the same class. Check with `GetItem` first.
* **Expecting the widget to mark the entry read.** Your code must call `SetHasBeenRead()`.
* **Setting text on an instance.** Only `SaveGame` properties are restored. Put content in class defaults.
* **Renaming archive classes.** Without a redirector the saved entry is skipped and then dropped by the next save.
* **Trailing blank lines.** `GetFullText()` ends with two newlines.

## Next Steps
* [Architecture: Archive Collection](limen-archives-system-archive-collection.md)
* [`ULimenArchiveSubsystem` API Reference](limen-archives-api-ulimen-archive-subsystem.md)
* [`ULimenArchive` API Reference](limen-archives-api-ulimen-archive.md)
* [Quick Start for the pickup actor](limen-archives-quickstart-archive-pickup.md)
* [Module Overview](limen-archives-overview.md)
