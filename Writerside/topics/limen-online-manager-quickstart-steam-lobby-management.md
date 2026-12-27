# Steam Lobby Management

## Prerequisites

* **Plugin:** `LimenOnline` enabled in your `.uproject` or `.uplugin`:

  ```json
  {
      "Name": "LimenOnline",
      "Enabled": true
  }
  ```

  Its declared plugin dependencies (`LimenCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `SteamSockets`) must also be available.

* **Module Dependency:** Add `"LimenOnlineManager"` to your module's `.Build.cs`:

  ```csharp
  PublicDependencyModuleNames.AddRange(new string[]
  {
      "Core", "CoreUObject", "Engine", "LimenOnlineManager"
  });
  ```

  `LimenOnlineManager` forwards `Steamworks` as a public dependency.

* **Required Setup:**
    * A running, logged-in Steam client. Without it the subsystem is not created.
    * Steam configured for the project. The module reads no INI entries, Gameplay Tags, or Data Assets itself. A typical engine setup in `DefaultEngine.ini` is:

      ```ini
      [OnlineSubsystem]
      DefaultPlatformService=Steam

      [OnlineSubsystemSteam]
      bEnabled=true
      SteamDevAppId=480

      [/Script/Engine.GameEngine]
      !NetDriverDefinitions=ClearArray
      +NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="/Script/SteamSockets.SteamSocketsNetDriver",DriverClassNameFallback="/Script/OnlineSubsystemUtils.IpNetDriver")
      ```

      `480` is Valve's test application ID; replace it with your own for release.

<!-- TODO: verify the engine INI settings against the target engine version; they are not defined or read by LimenOnlineManager. -->

## Minimal C++ Integration

The example hosts a friends-only lobby, lists participants, publishes a listen server, and sends joining clients to it. The code is checked against the public headers, but has not been compiled or run against a live Steam client.

You do not need to subclass or register anything: the engine creates `ULimenSteamOnlineManager` when Steam is available.

### 1. Include the Required Headers

`MyLobbyPlayerController.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/LimenOnlineManagerInterface.h"
#include "MyLobbyPlayerController.generated.h"

class ULimenSteamOnlineManager;

UCLASS()
class AMyLobbyPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UFUNCTION(Exec)
    void HostLobby();

    UFUNCTION(Exec)
    void StartMatch();

    UFUNCTION(Exec)
    void QuitLobby();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    UFUNCTION()
    void HandleLobbyChanged();

    UFUNCTION()
    void HandleGameServerSet();

    ULimenSteamOnlineManager* GetOnlineManager() const;

    // Holding the records in a UPROPERTY keeps the avatar textures alive.
    UPROPERTY(Transient)
    TArray<FLimenOnlineUser> Participants;
};
```

### 2. Core Usage

`MyLobbyPlayerController.cpp`:

```cpp
#include "MyLobbyPlayerController.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "OnlineManagers/LimenSteamOnlineManager.h"

ULimenSteamOnlineManager* AMyLobbyPlayerController::GetOnlineManager() const
{
    const UGameInstance* GameInstance = GetGameInstance();
    return GameInstance ? GameInstance->GetSubsystem<ULimenSteamOnlineManager>() : nullptr;
}

void AMyLobbyPlayerController::BeginPlay()
{
    Super::BeginPlay();

    ULimenSteamOnlineManager* Online = GetOnlineManager();
    if (!IsLocalController() || !Online)
    {
        return;
    }

    Online->OnLobbyCreated.AddUniqueDynamic(this, &ThisClass::HandleLobbyChanged);
    Online->OnLobbyJoined.AddUniqueDynamic(this, &ThisClass::HandleLobbyChanged);
    Online->OnLobbyMemberUpdated.AddUniqueDynamic(this, &ThisClass::HandleLobbyChanged);
    Online->OnMemberDataUpdated.AddUniqueDynamic(this, &ThisClass::HandleLobbyChanged);
    Online->OnMemberAvatarLoaded.AddUniqueDynamic(this, &ThisClass::HandleLobbyChanged);
    Online->OnLobbyGameServerSet.AddUniqueDynamic(this, &ThisClass::HandleGameServerSet);

    // Events that fired before this controller existed are not replayed.
    if (Online->IsInLobby())
    {
        HandleLobbyChanged();
    }

    // After travelling to the match map, publish the host once it is listening.
    if (GetNetMode() == NM_ListenServer && Online->IsLobbyHost())
    {
        Online->SetLobbyGameServerP2P();
    }
}

void AMyLobbyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (ULimenSteamOnlineManager* Online = GetOnlineManager())
    {
        Online->OnLobbyCreated.RemoveAll(this);
        Online->OnLobbyJoined.RemoveAll(this);
        Online->OnLobbyMemberUpdated.RemoveAll(this);
        Online->OnMemberDataUpdated.RemoveAll(this);
        Online->OnMemberAvatarLoaded.RemoveAll(this);
        Online->OnLobbyGameServerSet.RemoveAll(this);
    }

    Super::EndPlay(EndPlayReason);
}

void AMyLobbyPlayerController::HostLobby()
{
    ULimenSteamOnlineManager* Online = GetOnlineManager();
    if (Online && !Online->IsInLobby())
    {
        Online->CreateLobby(ELimenLobbyType::FriendsOnly, 4);
    }
}

void AMyLobbyPlayerController::StartMatch()
{
    ULimenSteamOnlineManager* Online = GetOnlineManager();
    if (Online && Online->IsLobbyHost())
    {
        // Replace with your match map.
        GetWorld()->ServerTravel(TEXT("/Game/Maps/Arena?listen"));
    }
}

void AMyLobbyPlayerController::QuitLobby()
{
    if (ULimenSteamOnlineManager* Online = GetOnlineManager())
    {
        Online->LeaveLobby();
        Participants.Empty(); // LeaveLobby broadcasts no event.
    }
}

void AMyLobbyPlayerController::HandleLobbyChanged()
{
    ULimenSteamOnlineManager* Online = GetOnlineManager();
    if (!Online)
    {
        return;
    }

    Participants = Online->GetLobbyParticipants();
    UE_LOG(LogTemp, Log, TEXT("Lobby participants: %d"), Participants.Num());

    for (const FLimenOnlineUser& User : Participants)
    {
        UE_LOG(LogTemp, Log, TEXT("  %s (avatar: %s)"), *User.Nickname,
            User.Avatar ? TEXT("loaded") : TEXT("none yet"));
    }
}

void AMyLobbyPlayerController::HandleGameServerSet()
{
    ULimenSteamOnlineManager* Online = GetOnlineManager();

    // Each call to ConnectToGameServer travels, so skip clients that are already connected.
    if (Online && !Online->IsLobbyHost() && GetNetMode() == NM_Standalone)
    {
        Online->ConnectToGameServer();
    }
}
```

Use `AMyLobbyPlayerController` as the player controller class in the Game Mode of both the menu and match maps. There is no function to join a lobby from code: friends join by accepting a Steam invite, or through the Steam friends list while their game is running.

## Verification

1. Launch a standalone or packaged build with Steam running.
2. Run `HostLobby` in the console. The log should show `Lobby participants:` with your Steam name once Steam reports lobby entry.
3. Have a friend on a second machine and Steam account join. Both logs should list two participants. Avatars that are still loading appear after `OnMemberAvatarLoaded`.
4. Run `StartMatch` on the host. The friend should travel to the host's map.
5. Run `QuitLobby`. `IsInLobby()` should return `false`.

The offline logic can be checked without Steam lobbies by running the automation tests with the filter `Limen.Online.Manager`.

## Common Pitfalls

* **`nullptr` subsystem.** It is not created on dedicated servers, in commandlets, or when Steam is unavailable. Always null-check it.
* **Testing in Play In Editor.** Use standalone or packaged builds for Steam testing.
* **Silent failures.** Invalid arguments, a missing Steam interface, and Steam errors produce no log, return code, or delegate.
* **Empty list in `OnLobbyCreated`.** Members are filled when `OnLobbyJoined` arrives, so handle both events.
* **Disappearing avatars.** Textures are new on every query and are garbage collected unless something references them.
* **Reconnect loops.** Do not call `ConnectToGameServer` from a client that is already connected.
* **Leaving too early.** `LeaveLobby()` does not cancel a creation or join that is still pending.
* **Being removed.** A kicked or banned local user still reports `IsInLobby() == true`. Detect this in your game and call `LeaveLobby()`.
* **Shutting down.** Teardown clears local state only. Call `LeaveLobby()` before quitting to leave the Steam lobby explicitly.
* **Subclassing the manager.** A subclass is created in addition to the base class, giving you two sets of Steam callbacks.

See [Limitations](limen-online-manager-system-steam-lobby-management.md#limitations-edge-cases) for the full list.

## Next Steps

* [Architecture: Steam Lobby Management](limen-online-manager-system-steam-lobby-management.md)
* [`ULimenSteamOnlineManager` API Reference](limen-online-manager-api-u-limen-steam-online-manager.md)
* [Module Overview](limen-online-manager-overview.md)
