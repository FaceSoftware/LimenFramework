# Gameplay Managers

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGameFramework", "LimenCore", "GameplayTags" });
  ```
- **Required Setup:** make your game mode subclass active, either per map in **World Settings** or globally in `DefaultEngine.ini`:
  ```ini
  [/Script/EngineSettings.GameMapsSettings]
  GlobalDefaultGameMode=/Script/MyGame.MyGameMode
  ```

## Minimal C++ Integration

Replace `MYGAME_API` and `MyGame` with your module's names.

### 1. Include the Required Headers

```cpp
#include "GameMode/LimenGameModeBase.h"
#include "Actors/LimenGameplayManager.h"
```

### 2. Core Usage

`MyScoreManager.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "MyScoreManager.generated.h"

UCLASS()
class MYGAME_API AMyScoreManager : public ALimenGameplayManager
{
	GENERATED_BODY()

public:
	void AddScore(const int32 Amount) { Score += Amount; }

private:
	int32 Score = 0;
};
```

<!-- TODO: verify ALimenGameplayManager (LimenCore) has no pure virtual members a subclass must implement -->

`MyGameMode.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameMode/LimenGameModeBase.h"
#include "MyGameMode.generated.h"

UCLASS()
class MYGAME_API AMyGameMode : public ALimenGameModeBase
{
	GENERATED_BODY()

public:
	explicit AMyGameMode(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void BeginPlay() override;
	virtual void TickPlayerState(APlayerState* InPlayerState, float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandlePauseChanged(bool bIsPaused);
};
```

`MyGameMode.cpp`

```cpp
#include "MyGameMode.h"

#include "MyScoreManager.h"

AMyGameMode::AMyGameMode(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	// Needed for TickPlayerState to be driven.
	PrimaryActorTick.bCanEverTick = true;

	ManagersClassList.Add(TSoftClassPtr<ALimenGameplayManager>(AMyScoreManager::StaticClass()));
}

void AMyGameMode::BeginPlay()
{
	Super::BeginPlay();

	OnGamePauseStateChanged.AddUniqueDynamic(this, &ThisClass::HandlePauseChanged);

	if (AMyScoreManager* ScoreManager = GetManager<AMyScoreManager>())
	{
		ScoreManager->AddScore(10);
		UE_LOG(LogTemp, Log, TEXT("Score manager found: %s"), *ScoreManager->GetName());
	}
}

void AMyGameMode::TickPlayerState(APlayerState* InPlayerState, float DeltaSeconds)
{
	Super::TickPlayerState(InPlayerState, DeltaSeconds);
	// Per-player, per-frame server logic.
}

void AMyGameMode::HandlePauseChanged(const bool bIsPaused)
{
	UE_LOG(LogTemp, Log, TEXT("Paused: %d"), bIsPaused);
}
```

Registering an actor with managers from any server-side actor:

```cpp
#include "Engine/World.h"
#include "GameMode/LimenGameModeBase.h"
#include "MyScoreManager.h"

void AMyPickup::BeginPlay()
{
	Super::BeginPlay();

	// PickupTag is an FGameplayTag property declared on AMyPickup.
	if (ALimenGameModeBase* GameMode = GetWorld()->GetAuthGameMode<ALimenGameModeBase>())
	{
		GameMode->RegisterActorWithManager<AMyScoreManager>(this, PickupTag);
	}
}
```

## Verification

- The log shows `Score manager found: ...` when the map starts.
- No `ensure` messages such as `Null manager class` or `Failed to spawn Manager of class ...` appear.
- Pausing the game logs `Paused: 1`, and unpausing logs `Paused: 0`.

## Common Pitfalls

- **Calling on a client.** `GetAuthGameMode` returns `nullptr` on clients.
- **Ticking disabled.** Without `bCanEverTick = true`, do not expect `TickPlayerState` to run.
- **Too early.** `GetLimenGameState()` asserts if called during `InitGame`, before the game state exists.
- **Destroying managers.** Destroyed managers are skipped by lookup, reset and registration, and are not respawned. Check `GetManager` results for `nullptr`.
- **Duplicate classes.** Only one manager per class is tracked, so do not both place and configure the same class.
- **Using `InitialLevelStreamingComplete`.** It runs inside `InitGame`, before the game state exists and before actors `BeginPlay`, and only when `bFullyFlushLevelStreamingAtStart` is `true`.
- **No HUD.** The default `HUDClass` is the abstract `ALimenBaseHUD`. Assign a concrete subclass if the game needs a HUD.

## Next Steps

* [Architecture: Gameplay Managers](limen-game-framework-system-gameplay-managers.md)
* [`ALimenGameModeBase` API Reference](limen-game-framework-api-limen-game-mode-base.md)
* [Module Overview](limen-game-framework-overview.md)
