# Level Travel

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`:
  ```json
  { "Name": "LimenCore", "Enabled": true }
  ```
* **Module Dependency:** Add `"LimenLevels"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "LimenLevels" });
  ```
* **Required Setup:** Enable the subsystem and list your maps in `Config/DefaultLimen.ini`:
  ```ini
  [/Script/LimenLevels.LimenLevelsDeveloperSettings]
  bUseSubsystem=True
  MainMenuLevel=/Game/Maps/L_MainMenu.L_MainMenu
  GameEndLevel=/Game/Maps/L_GameEnd.L_GameEnd
  +GameLevels=/Game/Maps/L_Level01.L_Level01
  +GameLevels=/Game/Maps/L_Level02.L_Level02
  ```
  Restart the editor after editing the file by hand. You can instead use **Project Settings > Game > Limen - Levels**, which saves to the same file.

## Minimal C++ Integration

The example is a level exit: when the local player walks into it, the game opens the next game level, or the game end level after the last one. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

`LevelExit.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelExit.generated.h"

class UBoxComponent;

UCLASS()
class MYGAME_API ALevelExit : public AActor
{
	GENERATED_BODY()

public:
	ALevelExit();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Trigger;
};
```

### 2. Core Usage

`LevelExit.cpp`:

```cpp
#include "LevelExit.h"

#include "Components/BoxComponent.h"
#include "Developer/LimenLevelsDeveloperSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Subsystems/LimenLevelManagerSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogLevelExit, Log, All);

ALevelExit::ALevelExit()
{
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;
}

void ALevelExit::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled() || !Pawn->IsLocallyControlled()) return;

	ULimenLevelManagerSubsystem* Levels = GetGameInstance()->GetSubsystem<ULimenLevelManagerSubsystem>();
	if (!Levels)
	{
		UE_LOG(LogLevelExit, Warning, TEXT("Level manager is disabled. Enable bUseSubsystem."));
		return;
	}

	// Strip the PIE prefix so the lookup also works in the editor.
	const FSoftObjectPath CurrentLevel(UWorld::RemovePIEPrefix(GetWorld()->GetPathName()));
	const int32 CurrentIndex = ULimenLevelsDeveloperSettings::GetGameLevelIndex(CurrentLevel);
	if (CurrentIndex == INDEX_NONE)
	{
		UE_LOG(LogLevelExit, Warning, TEXT("%s is not a game level"), *CurrentLevel.ToString());
		return;
	}

	if (Levels->IsGameLevelIndexValid(CurrentIndex + 1))
	{
		Levels->OpenGameLevel(ELevelOpenContext::Local, CurrentIndex + 1);
	}
	else
	{
		Levels->OpenGameEndLevel();
	}
}
```

This flow is for a single-player game. In a multiplayer game, run the decision on the server and use the `Server` context.

### Other Common Calls

With `Levels` acquired as above:

```cpp
// Return to the main menu, offline.
Levels->OpenMainMenu();

// Open the initialization level; false means it is unset or its package is missing.
if (!Levels->OpenInitializationLevel())
{
	Levels->OpenMainMenu();
}

// Open offline with a URL option (a leading '?' is optional).
Levels->OpenGameLevel(ELevelOpenContext::Local, 0, TEXT("Difficulty=2"));

// Host as a listen server.
Levels->OpenGameLevel(ELevelOpenContext::Server, 0, TEXT("Difficulty=2"));

// Join a server from the client. The options argument is required in C++.
Levels->ConnectToServer(TEXT("127.0.0.1:7777"), FString());

// Open with a game mode override.
Levels->OpenLevelWithGameMode(
	ULimenLevelsDeveloperSettings::GetGameLevel(0),
	ELevelOpenContext::Local,
	AGameModeBase::StaticClass());

// Restart using the last travel URL.
Levels->RedoLastLevelTravel();
```

These calls are independent examples; use one travel call at a time. The game mode example also needs `#include "GameFramework/GameModeBase.h"`.

To join a server, use `ConnectToServer`, not `ELevelOpenContext::Connect`.

### Blueprint Alternative

1. Call **Get Game Instance Subsystem** with class `LimenLevelManagerSubsystem`.
2. Check the result with **Is Valid**.
3. Call **Open Initialization Level**, **Open Main Menu**, **Open Game Level**, **Open Level**, **Open Level With Game Mode**, **Open Game End Level**, **Connect To Server**, or **Redo Last Level Travel** (category `Limen|Levels`).

## Verification

Place `ALevelExit` in `L_Level01`, size its box, press **Play**, and walk into it. The Output Log shows a `LogLoad: LoadMap:` line for `L_Level02`. Doing the same in `L_Level02` loads `L_GameEnd`.

## Common Pitfalls

* **The subsystem is `nullptr`.** `bUseSubsystem` is `false` by default.
* **Nothing happens, with no log.** The requested level is not configured, or the index passed to `OpenGameLevel` is out of range.
* **Nothing happens, with a `LogLimenLevels` warning.** You used the `Connect` context, `ConnectToServer` had an empty address or no player controller, or the initialization map package does not exist.
* **Options.** One leading `?` is removed for you. Separate additional options with `?`. See [Runtime Execution](limen-levels-system-level-travel.md#runtime-execution).
* **Code after a travel call.** Travel happens on a later tick. The current level is still loaded when the function returns.
* **Stale map references.** Only `OpenInitializationLevel` checks that the map package exists before travel.
* **Startup map differs between editor and build.** The initialization level is applied as the default map only in non-editor builds. In the editor, call `OpenInitializationLevel()` yourself if you need it.
* **Map missing in a packaged build.** Make sure every configured map is included in packaging.

## Next Steps

* [Architecture: Level Travel](limen-levels-system-level-travel.md)
* [Level Configuration](limen-levels-quickstart-level-configuration.md)
* [`ULimenLevelManagerSubsystem` API Reference](limen-levels-api-ulimen-level-manager-subsystem.md)
* [Module Overview](limen-levels-overview.md)
