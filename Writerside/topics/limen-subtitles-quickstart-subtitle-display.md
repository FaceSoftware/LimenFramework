# Subtitle Display

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add these modules to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSubtitles", "LimenWidgets", "UMG" });
  ```
- **Required Setup:** A Data Table whose row struct is `FLimenDialogueCue` or derived from it. Order the rows by time, give each an `EndTime` greater than its `StartTime`, and do not let rows overlap.

## Create the Widgets

### Subtitle widget

1. Create a Widget Blueprint with `LimenSubtitle` as its parent, for example `WBP_Subtitle`.
2. Add text blocks for the speaker name and the line.
3. Implement **Subtitle Cue Set**: assign `SpeakerDisplayName` and `SubtitleText`, and apply `SpeakerTextColor` and `SubtitleTextColor`.

### Display widget

1. Create a Widget Blueprint with `LimenSubtitleDisplay` as its parent, for example `WBP_SubtitleDisplay`.
2. Add a container where subtitles should stack, such as a Vertical Box.
3. Implement **Add To Screen**: add the new subtitle as a child of the container.
4. Implement **Remove From Screen**: call **Remove from Parent** on the subtitle.

### Use them for dialogue sessions

Select both classes under **Project Settings > Game > Limen Subtitles**, or edit `Config/DefaultLimen.ini`:

```ini
[/Script/LimenSubtitles.LimenSubtitlesDeveloperSettings]
SubtitleDisplayWidgetClass=/Game/UI/WBP_SubtitleDisplay.WBP_SubtitleDisplay_C
SubtitleWidgetClass=/Game/UI/WBP_Subtitle.WBP_Subtitle_C
```

After this, [Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md) shows subtitles with no further code.

## Minimal C++ Integration

The following shows timed subtitles **without** a dialogue session. It creates its own display, so use it instead of the automatic flow, not at the same time.

### 1. Include the Required Headers
```cpp
#include "UMG/LimenSubtitle.h"
#include "UMG/LimenSubtitleDisplay.h"
```

### 2. Core Usage

`MySubtitleActor.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MySubtitleActor.generated.h"

class UDataTable;
class ULimenSubtitle;
class ULimenSubtitleDisplay;

UCLASS()
class AMySubtitleActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UDataTable> DialogueTable;

	UPROPERTY(EditAnywhere)
	TSubclassOf<ULimenSubtitleDisplay> DisplayClass;

	UPROPERTY(EditAnywhere)
	TSubclassOf<ULimenSubtitle> SubtitleClass;

private:
	UPROPERTY()
	TObjectPtr<ULimenSubtitleDisplay> Display;

	UPROPERTY()
	TObjectPtr<ULimenSubtitle> Subtitle;
};
```

`MySubtitleActor.cpp`
```cpp
#include "MySubtitleActor.h"

#include "Blueprint/UserWidget.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "UMG/LimenSubtitle.h"
#include "UMG/LimenSubtitleDisplay.h"

void AMySubtitleActor::BeginPlay()
{
	Super::BeginPlay();

	if (!DialogueTable || !DisplayClass || !SubtitleClass) return;

	Display = CreateWidget<ULimenSubtitleDisplay>(GetWorld(), DisplayClass);
	Subtitle = CreateWidget<ULimenSubtitle>(GetWorld(), SubtitleClass);
	if (!Display || !Subtitle) return;

	Display->ShowWidget();

	Subtitle->OnSubtitleFinish.AddWeakLambda(this, [](ULimenSubtitle*)
	{
		UE_LOG(LogTemp, Log, TEXT("Subtitle sequence finished."));
	});

	// The data must be set before the widget is added.
	Subtitle->SetSubtitleData(DialogueTable);
	Display->AddSubtitle(Subtitle);
}

void AMySubtitleActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Display)
	{
		if (Subtitle) Display->RemoveSubtitle(Subtitle);
		Display->RemoveFromParent();
	}

	Super::EndPlay(EndPlayReason);
}
```

This example does not check the table's row struct. The dialogue subsystem does that for sessions; here it is your responsibility.

## Verification

Assign a table and both widget classes, then play. Each row should appear at its `StartTime` and disappear at its `EndTime`, and `Subtitle sequence finished.` should be logged after the last row.

## Common Pitfalls

- **Nothing appears.** **Add To Screen** is not implemented, a widget class is unset, or `SetSubtitleData` was not called before `AddSubtitle`.
- **Cues drift later than the table says.** Two rows overlap, or rows are out of time order. Rows play in table order, one at a time.
- **A cue is never visible.** Its `EndTime` is not greater than its `StartTime`, for example because both were left at their default of `0`.
- **Using the abstract classes directly.** `ULimenSubtitle` and `ULimenSubtitleDisplay` cannot be instantiated. Use your Widget Blueprints.
- **`GetSortedSubtitles` includes hidden entries.** A widget stays listed while it waits for its first cue or sits between two cues.
- **Times seem late.** In the automatic flow, cue times start counting after `SubtitlesDelay`.
- **Reusing a subtitle widget.** Create a new one for each `AddSubtitle` call. A second call with the same instance binds the finish handler twice.

## Next Steps

* [Architecture: Subtitle Display](limen-subtitles-system-subtitle-display.md)
* [`ULimenSubtitleDisplay` API Reference](limen-subtitles-api-ulimen-subtitle-display.md)
* [`ULimenSubtitle` API Reference](limen-subtitles-api-ulimen-subtitle.md)
* [Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [Module Overview](limen-subtitles-overview.md)
