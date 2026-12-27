# Input

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** Add `"LimenCore"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCore" });
  ```
  The example also needs these modules:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "UMG", "Slate", "SlateCore" });
  ```
- **Required Setup:** Only for the viewport events, set the viewport client class in `Config/DefaultEngine.ini` and restart the editor:
  ```ini
  [/Script/Engine.Engine]
  GameViewportClientClassName=/Script/LimenCore.LimenGameViewportClient
  ```

## Minimal C++ Integration

### 1. Include the Required Headers

```cpp
#include "BlueprintAsyncActions/LimenListenForKeyInput.h"
#include "Components/LimenWidgetInteractionComponent.h"
#include "Subsystems/LimenGameViewportClient.h"
```

### 2. Core Usage

`InputExampleActor.h` (replace `MYGAME_API` with your module's macro):

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputExampleActor.generated.h"

class ULimenWidgetInteractionComponent;
struct FInputKeyEventArgs;

UCLASS()
class MYGAME_API AInputExampleActor : public AActor
{
	GENERATED_BODY()

public:
	AInputExampleActor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void Click();

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULimenWidgetInteractionComponent> Pointer;

	UFUNCTION()
	void HandlePressed();

	UFUNCTION()
	void HandleWrongKey();

	UFUNCTION()
	void HandleTimeout();

	void HandleViewportKey(const FInputKeyEventArgs& Args);
};
```

`InputExampleActor.cpp`:

```cpp
#include "InputExampleActor.h"

#include "BlueprintAsyncActions/LimenListenForKeyInput.h"
#include "Components/LimenWidgetInteractionComponent.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Subsystems/LimenGameViewportClient.h"

AInputExampleActor::AInputExampleActor()
{
	Pointer = CreateDefaultSubobject<ULimenWidgetInteractionComponent>(TEXT("Pointer"));
	RootComponent = Pointer;
}

void AInputExampleActor::BeginPlay()
{
	Super::BeginPlay();

	// The component does not auto-activate.
	Pointer->Activate(true);

	if (ULimenGameViewportClient* Viewport = Cast<ULimenGameViewportClient>(GetWorld()->GetGameViewport()))
	{
		Viewport->OnKeyInput.AddUObject(this, &AInputExampleActor::HandleViewportKey);
	}

	FListenForKeyInputDelegate Pressed;
	Pressed.BindDynamic(this, &AInputExampleActor::HandlePressed);
	FListenForKeyInputDelegate Wrong;
	Wrong.BindDynamic(this, &AInputExampleActor::HandleWrongKey);
	FListenForKeyInputDelegate TimedOut;
	TimedOut.BindDynamic(this, &AInputExampleActor::HandleTimeout);

	ULimenListenForKeyInput* Action = ULimenListenForKeyInput::ListenForKeyInput(
		this, GetWorld()->GetFirstPlayerController(), EKeys::SpaceBar, 5.f, Pressed, Wrong, TimedOut);
	if (Action)
	{
		// Required from C++: the factory does not activate the action.
		Action->Activate();
	}
}

void AInputExampleActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ULimenGameViewportClient* Viewport = Cast<ULimenGameViewportClient>(GetWorld()->GetGameViewport()))
	{
		Viewport->OnKeyInput.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AInputExampleActor::Click()
{
	Pointer->PressPointerKey(EKeys::LeftMouseButton);
	Pointer->ReleasePointerKey(EKeys::LeftMouseButton);
}

void AInputExampleActor::HandlePressed()
{
	UE_LOG(LogTemp, Log, TEXT("Space pressed"));
}

void AInputExampleActor::HandleWrongKey()
{
	UE_LOG(LogTemp, Log, TEXT("Wrong key pressed"));
}

void AInputExampleActor::HandleTimeout()
{
	UE_LOG(LogTemp, Log, TEXT("Timed out"));
}

void AInputExampleActor::HandleViewportKey(const FInputKeyEventArgs& Args)
{
	if (Args.Event == IE_Pressed)
	{
		UE_LOG(LogTemp, Log, TEXT("Viewport key: %s"), *Args.Key.ToString());
	}
}
```

<note>
<p><code>ULimenInputTriggerToggle</code> is intentionally absent from this example: it is an empty class with no toggle behavior.</p>
</note>

## Verification

Place the actor in a level and start Play In Editor with the game viewport focused.

* Press Space within 5 seconds: `Space pressed` is logged once.
* Press another key first: `Wrong key pressed` is logged once.
* Press nothing: `Timed out` is logged after about 5 seconds.
* With the ini entry set, every key press that reaches the viewport logs `Viewport key: ...`.
* Call `Click()` while the component points at a world-space widget to send a left click to it.

## Common Pitfalls

* Forgetting `Activate()` on the action: no callback ever runs.
* Callbacks must be `UFUNCTION()` members, because `FListenForKeyInputDelegate` is a dynamic delegate. Lambdas cannot be bound.
* If `GetFirstPlayerController()` returns `nullptr`, the factory returns `nullptr`.
* A key held when the wait starts completes it immediately, including when you start a new wait from a callback.
* The `Cast` to `ULimenGameViewportClient` fails if the ini entry is missing, and there is no viewport on a dedicated server.
* Not activating `ULimenWidgetInteractionComponent`: pointer calls have no effect. <!-- TODO: verify against the engine version that the virtual Slate user is only created on activation. -->
* Missing `UMG` or `InputCore` in your `.Build.cs` causes include or link errors, since `LimenCore` depends on them privately.

## Next Steps

* [Architecture: Input](limen-core-system-input.md)
