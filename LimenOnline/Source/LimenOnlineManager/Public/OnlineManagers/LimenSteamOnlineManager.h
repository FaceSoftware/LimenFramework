// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include <steam/isteammatchmaking.h>
#include <steam/steam_api_common.h>
#include "CoreMinimal.h"
#include "Interfaces/LimenOnlineManagerInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimerManager.h"
#include "LimenSteamOnlineManager.generated.h"

class FOnlineSessionSearchResult;
enum ELobbyType;


/** @brief Steam-backed game-instance subsystem for online lobby operations.
 * @warning Work in progress: this class may be broken and/or partially implemented.
 */
UCLASS()
class LIMENONLINEMANAGER_API ULimenSteamOnlineManager : public UGameInstanceSubsystem, public ILimenOnlineManagerInterface
{
	GENERATED_BODY()

public:
	/** @brief Converts a Steam lobby visibility value to the Limen enum.
	 * @param Type Steam lobby type.
	 * @return Corresponding Limen lobby type, or Unsupported when unmapped.
	 */
	static ELimenLobbyType FromSteamLobbyType(ELobbyType Type);
	/** @brief Converts a Limen lobby visibility value to the Steam enum.
	 * @param Type Limen lobby type.
	 * @return Corresponding Steam lobby type.
	 */
	static ELobbyType FromLimenLobbyType(ELimenLobbyType Type);


	/** @brief Broadcast after Steam reports that lobby creation completed. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnLobbyCreated;
	/** @brief Broadcast after the local user joins a lobby. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnLobbyJoined;
	/** @brief Broadcast after a lobby game server is assigned. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnLobbyGameServerSet;
	/** @brief Broadcast when lobby membership changes. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnLobbyMemberUpdated;
	/** @brief Broadcast when lobby member metadata changes. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnMemberDataUpdated;
	/** @brief Broadcast when a member avatar has loaded. */
	UPROPERTY(BlueprintAssignable)
	FLimenLobbyDelegate OnMemberAvatarLoaded;

	/** @brief Constructs the Steam online manager subsystem. */
	ULimenSteamOnlineManager();
	/** @brief Determines whether this subsystem should be created.
	 * @param Outer Owning object considered for subsystem creation.
	 * @return True when Steam online services can be used.
	 */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** @brief Registers and initializes Steam callbacks. @param Collection Subsystem dependency collection. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Unregisters callbacks and releases lobby state. */
	virtual void Deinitialize() override;

	/** @brief Configures the lobby to use peer-to-peer game-server routing. */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual void SetLobbyGameServerP2P();
	/** @brief Connects to the game server assigned to the current lobby. */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual void ConnectToGameServer();
	/** @brief Creates a Steam lobby with the requested policy and capacity.
	 * @param Type Lobby visibility policy.
	 * @param MaxMembers Maximum lobby membership.
	 */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual void CreateLobby(ELimenLobbyType Type, int32 MaxMembers) override;
	/** @brief Leaves the current Steam lobby. */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual void LeaveLobby() override;
	/** @brief Checks whether the local user is in a Steam lobby.
	 * @return True if a lobby is active.
	 */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual bool IsInLobby() override;
	/** @brief Checks whether the local user owns the current lobby.
	 * @return True if the local user is the lobby host.
	 */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual bool IsLobbyHost();
	/** @brief Retrieves participants in the current lobby.
	 * @return Available lobby participant records.
	 */
	UFUNCTION(BlueprintCallable, Category = "Online Manager|Steam")
	virtual TArray<FLimenOnlineUser> GetLobbyParticipants() override;

private:
	friend struct FLimenOnlineManagerTestAccess;
	/** @brief Session setting key used to store the Steam lobby identifier. */
	inline static const FName SessionIDKey = TEXT("SessionSteamID");

	/** @brief Identifier of the currently joined lobby. */
	CSteamID CurrentLobbyID;
	/** @brief Identifier of the lobby's assigned game server. */
	CSteamID CurrentLobbyGameServerID;
	/** @brief Steam identifiers of the current lobby members. */
	TArray<CSteamID> CurrentLobbyMembersID;
	/** @brief Whether the local user owns the current lobby. */
	bool bIsLobbyHost;
	/** @brief Whether Steam callbacks are currently registered. */
	bool bCallbacksActive = false;
	/** @brief Generation counter used to reject stale callback work. */
	uint64 CallbackGeneration = 0;
	/** @brief Travel timer handle, cleared before travel and on lobby teardown. */
	FTimerHandle TravelTimer;
	/** @brief Schedules a lobby notification on the appropriate thread. */
	void QueueNotification(FLimenLobbyDelegate ULimenSteamOnlineManager::* Delegate);

	/** @brief Synchronizes access to callback-shared state. */
	FCriticalSection CallbackDataSection;
	/** @brief Steam callback for lobby creation completion. */
	STEAM_CALLBACK_MANUAL(ThisClass, LobbyCreated, LobbyCreated_t, LobbyCreatedCallback);
	/** @brief Steam callback for lobby entry completion. */
	STEAM_CALLBACK_MANUAL(ThisClass, LobbyJoined, LobbyEnter_t, LobbyEnterCallback);
	/** @brief Steam callback for accepting a lobby invite. */
	STEAM_CALLBACK_MANUAL(ThisClass, LobbyInviteAccepted, GameLobbyJoinRequested_t, LobbyInviteAcceptedCallback);
	/** @brief Steam callback for lobby membership changes. */
	STEAM_CALLBACK_MANUAL(ThisClass, LobbyMemberUpdated, LobbyChatUpdate_t, LobbyMemberUpdatedCallback);
	/** @brief Steam callback for member persona or metadata changes. */
	STEAM_CALLBACK_MANUAL(ThisClass, MemberDataUpdated, PersonaStateChange_t, MemberDataUpdatedCallback);
	/** @brief Steam callback for a friend's avatar becoming available. */
	STEAM_CALLBACK_MANUAL(ThisClass, FriendAvatarImageLoaded, AvatarImageLoaded_t, FriendAvatarImageLoadedCallback);
	/** @brief Steam callback for game-server assignment. */
	STEAM_CALLBACK_MANUAL(ThisClass, LobbyGameServerSet, LobbyGameCreated_t, LobbyGameServerSetCallback);
	
	/** @brief Creates a texture from Steam-provided RGBA image data. */
	static UTexture2D* CreateTextureFromRGBA(const uint8* ImageData, int32 Width, int32 Height);
};
