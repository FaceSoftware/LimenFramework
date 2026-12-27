# Dialogue Playback

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenSubtitles"` and `"LimenThreadPool"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSubtitles", "LimenThreadPool" });
  ```
  `LimenThreadPool` is a private dependency of `LimenSubtitles`. It is listed as a precaution because `LimenDialogueSubsystem.h` includes `Utils/TAtomicArray.h`. See [Consuming the Module](limen-subtitles-overview.md#consuming-the-module).
  <!-- TODO: verify which module provides Utils/TAtomicArray.h. lf.tree lists TAtomicArray under LimenCore, in which case LimenThreadPool is not needed here. -->
- **Required Setup:**
  - A Data Table whose row struct is `FLimenDialogueCue` or derived from it. Order the rows by time, give each an `EndTime` greater than its `StartTime`, and do not let rows overlap.
  - A dialogue player class selected in Project Settings (step 4).
  - For on-screen text, the two widgets from the [Subtitle Display quick start](limen-subtitles-quickstart-subtitle-display.md). Without them, sessions still run.

## Minimal C++ Integration

### 1. Include the Required Headers
```cpp
#include "DialoguePlayer/DialoguePlayerBase.h"
#include "Structs/SubtitleCoreStructs.h"
#include "Subsystems/LimenDialogueSubsystem.h"
```

### 2. Write a dialogue player

This player produces no sound. It finishes the session shortly after the last cue, which is enough to test subtitles and callbacks. Replace the timer with your audio logic.

`MyDialoguePlayer.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "DialoguePlayer/DialoguePlayerBase.h"
#include "Engine/TimerHandle.h"
#include "MyDialoguePlayer.generated.h"

UCLASS()
class UMyDialoguePlayer : public UDialoguePlayerBase
{
	GENERATED_BODY()

public:
	virtual void PlayDialogue(const UDataTable* InDialogueData) override;
	virtual void StopDialogue() override;

private:
	void HandlePlaybackEnd();

	FTimerHandle FinishTimer;
};
```

`MyDialoguePlayer.cpp`
```cpp
#include "MyDialoguePlayer.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Structs/SubtitleCoreStructs.h"
#include "Subsystems/LimenDialogueSubsystem.h"
#include "TimerManager.h"

void UMyDialoguePlayer::PlayDialogue(const UDataTable* InDialogueData)
{
	Super::PlayDialogue(InDialogueData);

	TArray<FLimenDialogueCue*> Cues;
	InDialogueData->GetAllRows(TEXT("UMyDialoguePlayer"), Cues);

	float Duration = 0.f;
	for (const FLimenDialogueCue* Cue : Cues)
	{
		Duration = FMath::Max(Duration, Cue->EndTime);
	}

	const ULimenDialogueSubsystem* Subsystem = GetTypedOuter<ULimenDialogueSubsystem>();
	if (!Subsystem || !Subsystem->GetWorld())
	{
		FinishPlayDialogue();
		return;
	}

	// The margin lets the last cue end on its own before the session finishes.
	Subsystem->GetWorld()->GetTimerManager().SetTimer(FinishTimer, this, &ThisClass::HandlePlaybackEnd, Duration + 0.1f, false);
}

void UMyDialoguePlayer::StopDialogue()
{
	const ULimenDialogueSubsystem* Subsystem = GetTypedOuter<ULimenDialogueSubsystem>();
	if (Subsystem && Subsystem->GetWorld())
	{
		Subsystem->GetWorld()->GetTimerManager().ClearTimer(FinishTimer);
	}

	Super::StopDialogue();
}

void UMyDialoguePlayer::HandlePlaybackEnd()
{
	FinishPlayDialogue();
}
```

### 3. Start and stop dialogue

`MyDialogueActor.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyDialogueActor.generated.h"

class UDataTable;

UCLASS()
class AMyDialogueActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UDataTable> DialogueTable;

private:
	UFUNCTION()
	void HandleAnyDialogueEnd(const UDataTable* DialogueData);

	FGuid DialogueId;
};
```

`MyDialogueActor.cpp`
```cpp
#include "MyDialogueActor.h"

#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "Subsystems/LimenDialogueSubsystem.h"

void AMyDialogueActor::BeginPlay()
{
	Super::BeginPlay();

	ULimenDialogueSubsystem* Dialogue = GetWorld()->GetSubsystem<ULimenDialogueSubsystem>();
	if (!Dialogue) return;

	Dialogue->OnDialogueEnd.AddDynamic(this, &ThisClass::HandleAnyDialogueEnd);

	TWeakObjectPtr<AMyDialogueActor> WeakThis(this);
	DialogueId = Dialogue->PlayDialogue(DialogueTable, [WeakThis]
	{
		if (WeakThis.IsValid())
		{
			UE_LOG(LogTemp, Log, TEXT("My dialogue finished."));
		}
	});

	if (!DialogueId.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("Dialogue did not start. Check the table and DialoguePlayerClass."));
	}
}

void AMyDialogueActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULimenDialogueSubsystem* Dialogue = GetWorld()->GetSubsystem<ULimenDialogueSubsystem>())
	{
		Dialogue->OnDialogueEnd.RemoveDynamic(this, &ThisClass::HandleAnyDialogueEnd);
		Dialogue->StopDialogue(DialogueId);
	}

	Super::EndPlay(EndPlayReason);
}

void AMyDialogueActor::HandleAnyDialogueEnd(const UDataTable* DialogueData)
{
	UE_LOG(LogTemp, Log, TEXT("A dialogue ended: %s"), *GetNameSafe(DialogueData));
}
```

### 4. Select the player

Set **Project Settings > Game > Limen Subtitles > Dialogue Player Class**, or edit `Config/DefaultLimen.ini`:

```ini
[/Script/LimenSubtitles.LimenSubtitlesDeveloperSettings]
DialoguePlayerClass=/Script/MyGame.MyDialoguePlayer
```

Replace `MyGame` with the name of the module that declares the class. The new value is picked up by the next world that is loaded.

## Verification

Place `AMyDialogueActor` in a level, assign a table, and play. The Output Log should show:

1. `Instanced new dialogue player. Currently there are 1 total instances.` in `LogLimen`.
2. After the last cue, `A dialogue ended: <TableName>`.
3. Then `My dialogue finished.`

## Common Pitfalls

- **Nothing happens and nothing is logged.** `DialoguePlayerClass` is unset or abstract.
- **`Invalid subtitle struct.`** The table is unassigned or uses the wrong row struct.
- **The session never ends.** Your player did not call `FinishPlayDialogue()`.
- **The session cannot be finished.** Your `PlayDialogue` override did not call `Super::PlayDialogue`, so `FinishPlayDialogue()` does nothing.
- **Subtitles are cut short.** The player finished before the last cue. Cue times are measured from the subtitle start, so if `SubtitlesDelay` is larger than `DialogueDelay`, the player must run longer by the difference. Overlapping rows and long tables also push the last cue later than the largest `EndTime`.
- **The callback runs when you stop a session.** `StopDialogue` counts as completion.
- **The callback does not run at level exit.** Subsystem teardown discards callbacks.

## Next Steps

* [Architecture: Dialogue Playback](limen-subtitles-system-dialogue-playback.md)
* [`ULimenDialogueSubsystem` API Reference](limen-subtitles-api-ulimen-dialogue-subsystem.md)
* [`UDialoguePlayerBase` API Reference](limen-subtitles-api-udialogue-player-base.md)
* [Speaker Registry](limen-subtitles-quickstart-speaker-registry.md)
* [Module Overview](limen-subtitles-overview.md)
