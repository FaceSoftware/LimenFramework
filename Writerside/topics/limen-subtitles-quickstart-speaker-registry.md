# Speaker Registry

## Prerequisites
- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenSubtitles"` and `"LimenThreadPool"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenSubtitles", "LimenThreadPool" });
  ```
  `LimenThreadPool` is a private dependency of `LimenSubtitles`. It is listed as a precaution because the speaker component header includes the dialogue subsystem header, which includes `Utils/TAtomicArray.h`. See [Consuming the Module](limen-subtitles-overview.md#consuming-the-module).
  <!-- TODO: verify which module provides Utils/TAtomicArray.h. lf.tree lists TAtomicArray under LimenCore, in which case LimenThreadPool is not needed here. -->
- **Required Setup:** A speaker ID that is unique in the world, and a component tag that exactly one component on the actor carries.

## Minimal C++ Integration

This example makes a radio actor that registers its audio component under the ID `Radio`.

### 1. Include the Required Headers
```cpp
#include "Components/LimenDialogueSpeakerComponent.h"
#include "Subsystems/LimenDialogueSubsystem.h"
```

### 2. Configure a speaker component

`MyRadioSpeakerComponent.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "Components/LimenDialogueSpeakerComponent.h"
#include "MyRadioSpeakerComponent.generated.h"

UCLASS()
class UMyRadioSpeakerComponent : public ULimenDialogueSpeakerComponent
{
	GENERATED_BODY()

public:
	UMyRadioSpeakerComponent()
	{
		SpeakerID = TEXT("Radio");
		DialogueAudioComponentTag = TEXT("DialogueAudio");
	}
};
```

You can also add the base component in the editor and set both properties in the Details panel.

### 3. Add it to an actor

`MyRadio.h`
```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyRadio.generated.h"

class UAudioComponent;
class UMyRadioSpeakerComponent;

UCLASS()
class AMyRadio : public AActor
{
	GENERATED_BODY()

public:
	AMyRadio();

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UAudioComponent> Audio;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMyRadioSpeakerComponent> Speaker;
};
```

`MyRadio.cpp`
```cpp
#include "MyRadio.h"

#include "Components/AudioComponent.h"
#include "MyRadioSpeakerComponent.h"

AMyRadio::AMyRadio()
{
	Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Audio"));
	Audio->ComponentTags.Add(TEXT("DialogueAudio"));
	Audio->bAutoActivate = false;
	RootComponent = Audio;

	Speaker = CreateDefaultSubobject<UMyRadioSpeakerComponent>(TEXT("Speaker"));
}
```

### 4. Look up the speaker

Call this from gameplay code, or use the same lookup inside a dialogue player with a cue's `SpeakerID`.

```cpp
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Subsystems/LimenDialogueSubsystem.h"

void PlayLineFromSpeaker(const UWorld* World, const FName SpeakerID, USoundBase* Line)
{
	const ULimenDialogueSubsystem* Dialogue = World->GetSubsystem<ULimenDialogueSubsystem>();
	if (!Dialogue) return;

	if (UAudioComponent* Audio = Cast<UAudioComponent>(Dialogue->GetSpeakerComponent(SpeakerID)))
	{
		Audio->SetSound(Line);
		Audio->Play();
	}
}
```

Inside a `UDialoguePlayerBase` subclass, get the subsystem with `GetTypedOuter<ULimenDialogueSubsystem>()`.

## Verification

Place `AMyRadio` in a level and play. The log should contain `Registered new speaker with id: Radio`, and `GetSpeakerComponent(TEXT("Radio"))` should return the radio's audio component.

## Common Pitfalls

- **Lookup returns `nullptr` with no log.** The tag is unset, misspelled, or on no component; the ID is empty; or another actor already holds the ID.
- **Two radios in one level.** Both use `Radio`, so only the first one registers. Give each instance its own `SpeakerID`.
- **Ensure on play.** More than one component on the actor carries the tag.
- **Looking up too early.** Registration happens in the component's `BeginPlay`. Another actor's `BeginPlay` may run first.
- **`check` failure in `SetSpeakerID`.** The component was already registered. For spawned actors, use deferred spawning and set the ID before finishing the spawn.
- **`GetSpeakerComponent<T>` asserts.** The registered component is not a `T`. Use `Cast` on the untyped result if the type can vary.

## Next Steps

* [Architecture: Speaker Registry](limen-subtitles-system-speaker-registry.md)
* [`ULimenDialogueSpeakerComponent` API Reference](limen-subtitles-api-ulimen-dialogue-speaker-component.md)
* [Dialogue Playback](limen-subtitles-quickstart-dialogue-playback.md)
* [Module Overview](limen-subtitles-overview.md)
