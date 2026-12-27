# Player Registry

## Prerequisites

- **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`.
- **Module Dependency:** add these modules to your target's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenGameFramework", "LimenCore", "NetCore" });
  ```
- **Required Setup:** use `ALimenGameModeBase` or a subclass, so that players are added to and removed from the registry.

## Minimal C++ Integration

Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "GameMode/LimenLobbyGameMode.h"
#include "GameState/LimenGameStateBase.h"
#include "GameState/LimenLobbyGameState.h"
#include "PlayerState/LimenPlayerStateBase.h"
```

### 2. Core Usage

`MyLobbyGameMode.h` pairs the lobby game mode with the lobby game state:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameMode/LimenLobbyGameMode.h"
#include "MyLobbyGameMode.generated.h"

UCLASS()
class MYGAME_API AMyLobbyGameMode : public ALimenLobbyGameMode
{
	GENERATED_BODY()

public:
	AMyLobbyGameMode();
};
```

`MyLobbyGameMode.cpp`

```cpp
#include "MyLobbyGameMode.h"

#include "GameState/LimenLobbyGameState.h"

AMyLobbyGameMode::AMyLobbyGameMode()
{
	GameStateClass = ALimenLobbyGameState::StaticClass();
}
```

`MyRosterActor.h`

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyRosterActor.generated.h"

UCLASS()
class MYGAME_API AMyRosterActor : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandlePlayerListChanged(const TArray<APlayerState*>& PlayersList);
};
```

`MyRosterActor.cpp`

```cpp
#include "MyRosterActor.h"

#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameState/LimenGameStateBase.h"
#include "PlayerState/LimenPlayerStateBase.h"

void AMyRosterActor::BeginPlay()
{
	Super::BeginPlay();

	if (ALimenGameStateBase* GameState = GetWorld()->GetGameState<ALimenGameStateBase>())
	{
		GameState->OnPlayerListChanged.AddUniqueDynamic(this, &ThisClass::HandlePlayerListChanged);
		// Players may already be registered, so read the current list once.
		HandlePlayerListChanged(GameState->GetPlayerList());
	}
}

void AMyRosterActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ALimenGameStateBase* GameState = GetWorld()->GetGameState<ALimenGameStateBase>())
	{
		GameState->OnPlayerListChanged.RemoveDynamic(this, &ThisClass::HandlePlayerListChanged);
	}

	Super::EndPlay(EndPlayReason);
}

void AMyRosterActor::HandlePlayerListChanged(const TArray<APlayerState*>& PlayersList)
{
	UE_LOG(LogTemp, Log, TEXT("Registered players: %d"), PlayersList.Num());

	for (const APlayerState* PlayerState : PlayersList)
	{
		if (!PlayerState) { continue; }

		const ALimenPlayerStateBase* LimenState = Cast<ALimenPlayerStateBase>(PlayerState);
		const bool bIsLocal = LimenState && LimenState->IsLocalPlayerState();
		UE_LOG(LogTemp, Log, TEXT("  %s (local: %d)"), *PlayerState->GetPlayerName(), bIsLocal);
	}
}
```

## Verification

- Start Play In Editor with two players as a listen server. The log reports `Registered players: 2` once both have joined.
- Disconnecting a client lowers the count.
- Run the `Limen.GameFramework.PlayerRegistry` automation tests to check membership behavior.

## Common Pitfalls

- **Game state not ready on clients.** At `BeginPlay` the client's game state is normally present, but if you subscribe from objects created earlier (such as widgets), `GetGameState` can return `nullptr`. Retry later.
- **Null elements.** Always check each pointer in the list.
- **Client-side mutation.** Call `AddPlayerToPlayerList` and `RemovePlayerFromPlayerList` only on the server.
- **Looking up the new player in `OnPostLogin`.** The registry has not been updated yet at that point.

## Next Steps

* [Architecture: Player Registry](limen-game-framework-system-player-registry.md)
* [`ALimenGameStateBase` API Reference](limen-game-framework-api-limen-game-state-base.md)
* [Module Overview](limen-game-framework-overview.md)
