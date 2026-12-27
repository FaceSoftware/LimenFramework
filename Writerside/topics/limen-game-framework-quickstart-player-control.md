# Player Control

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGameFramework" });
  ```
- **Required Setup:** set your controller as `PlayerControllerClass` in your game mode constructor:
  ```cpp
  PlayerControllerClass = AMyPlayerController::StaticClass();
  ```

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "PlayerController/LimenPlayerControllerBase.h"
```

### 2. Core Usage

`MyPlayerController.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "PlayerController/LimenPlayerControllerBase.h"
#include "MyPlayerController.generated.h"

UCLASS()
class MYGAME_API AMyPlayerController : public ALimenPlayerControllerBase
{
	GENERATED_BODY()

public:
	void OpenPauseMenu();
	void FocusOn(AActor* Target);
	void ApplyLookSensitivity(const float Sensitivity);

protected:
	virtual void BeginPlay() override;
	virtual void BlendViewTargetSet(AActor* NewViewTarget) override;

private:
	void HandlePauseRequested(ALimenPlayerControllerBase* Controller, const EPauseReason Reason);
	void HandleUnPauseRequested(ALimenPlayerControllerBase* Controller);
};
```

`MyPlayerController.cpp`

```cpp
#include "MyPlayerController.h"

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// The base class only broadcasts requests; applying them is up to the project.
	OnPauseRequested.AddUObject(this, &ThisClass::HandlePauseRequested);
	OnUnPauseRequested.AddUObject(this, &ThisClass::HandleUnPauseRequested);

	if (IsLocalController())
	{
		SetGameInput();
	}
}

void AMyPlayerController::OpenPauseMenu()
{
	ToggleRequestPause(EPauseReason::PauseMenu);
}

void AMyPlayerController::FocusOn(AActor* Target)
{
	// CanSeeActor returns false for null actors.
	if (CanSeeActor(Target))
	{
		SetViewTargetWithBlend(Target, 0.5f);
	}
}

void AMyPlayerController::ApplyLookSensitivity(const float Sensitivity)
{
	SetMouseYawMultiplier(Sensitivity);
	SetMousePitchMultiplier(Sensitivity);
}

void AMyPlayerController::BlendViewTargetSet(AActor* NewViewTarget)
{
	Super::BlendViewTargetSet(NewViewTarget);
	UE_LOG(LogTemp, Log, TEXT("View blend finished"));
}

void AMyPlayerController::HandlePauseRequested(ALimenPlayerControllerBase* Controller, const EPauseReason Reason)
{
	if (Controller->SetPause(true))
	{
		SetUIInput();
	}
}

void AMyPlayerController::HandleUnPauseRequested(ALimenPlayerControllerBase* Controller)
{
	if (Controller->SetPause(false))
	{
		SetGameInput();
	}
}
```

From any other object in the world:

```cpp
if (ALimenPlayerControllerBase* Controller = ALimenPlayerControllerBase::GetLimenPlayerControllerBase(this))
{
	Controller->RequestPause(EPauseReason::Other);
}
```

## Verification

- On startup, the `LogLimenCore` category prints `Game input set`.
- Calling `OpenPauseMenu()` pauses the game, shows the cursor and logs `UI input set`. Calling it again unpauses and logs `Game input set`.
- `FocusOn` logs `View blend finished` after half a second when the target is visible.
- After `ApplyLookSensitivity(2.f)`, the same look input turns the view twice as far.

## Common Pitfalls

- **Expecting `RequestPause` to pause.** It only broadcasts.
- **Network clients.** `SetPause` needs the server's game mode. Send an RPC to the server for client-initiated pause.
- **Pause key while paused.** The input action that unpauses must be allowed to trigger while paused.
- **Widget bindings.** `BindWidgetDelegates` can run without a HUD or widgets, and `UnbindWidgetDelegates` without an earlier bind. Null-check in both.
- **Mixing input APIs.** Calling `SetInputMode(FInputModeUIOnly())` directly leaves `GetInputMode()` stale. Use the Limen functions.
- **Sensitivity persistence.** The multipliers are not saved. Reapply them when a new controller is created.
- **No HUD.** The default `HUDClass` is the abstract `ALimenBaseHUD`. Assign a concrete subclass if you need widgets.

## Next Steps

* [Architecture: Player Control](limen-game-framework-system-player-control.md)
* [`ALimenPlayerControllerBase` API Reference](limen-game-framework-api-limen-player-controller-base.md)
* [Module Overview](limen-game-framework-overview.md)
