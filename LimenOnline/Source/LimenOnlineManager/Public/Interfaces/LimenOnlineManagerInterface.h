// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "LimenOnlineManagerInterface.generated.h"

class UTexture2D;


/** @brief Lobby participant information exposed to gameplay and Blueprints. */
USTRUCT(BlueprintType)
struct FLimenOnlineUser
{
	GENERATED_BODY()

	/** @brief Participant's display nickname. */
	UPROPERTY(BlueprintReadOnly)
	FString Nickname;
	/** @brief Participant's avatar texture, when available. */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTexture2D> Avatar;
};

/** @brief Visibility and access policy options for a lobby. */
UENUM()
enum class ELimenLobbyType : uint8
{
	/** Lobby visibility is not supported or could not be mapped. */
	Unsupported,
	/** Lobby is private and not discoverable by other users. */
	Private,
	/** Lobby is visible only to friends. */
	FriendsOnly,
	/** Lobby is publicly discoverable. */
	Public,
	/** Lobby is hidden from discovery. */
	Invisible,
};


/** @brief Dynamic multicast event for lobby state changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLimenLobbyDelegate);

/** @brief Unreal reflection wrapper for the online manager interface. */
UINTERFACE(NotBlueprintable)
class ULimenOnlineManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/** @brief Contract for creating and querying online lobbies. */
class LIMENONLINEMANAGER_API ILimenOnlineManagerInterface
{
	GENERATED_BODY()

public:
	/** @brief Requests creation of a lobby.
	 * @param Type Lobby visibility policy.
	 * @param MaxMembers Maximum number of lobby members.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void CreateLobby(ELimenLobbyType Type, int32 MaxMembers) = 0;
	/** @brief Leaves the current lobby, if any. */
	UFUNCTION(BlueprintCallable)
	virtual void LeaveLobby() = 0;
	/** @brief Checks whether the local user is currently in a lobby.
	 * @return True when the local user belongs to a lobby.
	 */
	UFUNCTION(BlueprintCallable)
	virtual bool IsInLobby() = 0;
	/** @brief Gets participants in the current lobby.
	 * @return Participant records; empty when there are no available participants.
	 */
	UFUNCTION(BlueprintCallable)
	virtual TArray<FLimenOnlineUser> GetLobbyParticipants() = 0;
};
