// Copyright FaceSoftware. All Rights Reserved.


#include "OnlineManagers/LimenSteamOnlineManager.h"

#include <steam/isteamuser.h>
#include <steam/steam_api.h>
#include "TextureResource.h"
#include "TimerManager.h"
#include "Async/Async.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CoreMisc.h"
#include "OnlineSubsystem.h"
#include "steam/isteammatchmaking.h"


ELimenLobbyType ULimenSteamOnlineManager::FromSteamLobbyType(const ELobbyType Type)
{
	switch (Type)
	{
	case k_ELobbyTypePrivate:
		return ELimenLobbyType::Private;

	case k_ELobbyTypeFriendsOnly:
		return ELimenLobbyType::FriendsOnly;

	case k_ELobbyTypePublic:
		return ELimenLobbyType::Public;

	case k_ELobbyTypeInvisible:
		return ELimenLobbyType::Invisible;

	default:
		break;
	}

	return ELimenLobbyType::Unsupported;
}

ELobbyType ULimenSteamOnlineManager::FromLimenLobbyType(const ELimenLobbyType Type)
{
	switch (Type)
	{
	case ELimenLobbyType::Private:
		return ELobbyType::k_ELobbyTypePrivate;

	case ELimenLobbyType::FriendsOnly:
		return ELobbyType::k_ELobbyTypeFriendsOnly;

	case ELimenLobbyType::Invisible:
		return ELobbyType::k_ELobbyTypeInvisible;

	case ELimenLobbyType::Public:
		return ELobbyType::k_ELobbyTypePublic;

	default:
		break;
	}

	return ELobbyType::k_ELobbyTypePrivate;
}

ULimenSteamOnlineManager::ULimenSteamOnlineManager() : Super()
{
	CurrentLobbyID.Clear();
	bIsLobbyHost = false;
}

bool ULimenSteamOnlineManager::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	if (IsRunningDedicatedServer() || IsRunningCommandlet())
	{
		return false;
	}

	// OnlineSubsystemSteam owns SteamAPI initialization, so only check that it is available.
	return IOnlineSubsystem::Get(STEAM_SUBSYSTEM) && SteamUser() && SteamMatchmaking();
}

void ULimenSteamOnlineManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bCallbacksActive = true;
	++CallbackGeneration;

	LobbyCreatedCallback.Register(this, &ThisClass::LobbyCreated);
	LobbyEnterCallback.Register(this, &ThisClass::LobbyJoined);
	LobbyInviteAcceptedCallback.Register(this, &ThisClass::LobbyInviteAccepted);
	LobbyMemberUpdatedCallback.Register(this, &ThisClass::LobbyMemberUpdated);
	MemberDataUpdatedCallback.Register(this, &ThisClass::MemberDataUpdated);
	FriendAvatarImageLoadedCallback.Register(this, &ThisClass::FriendAvatarImageLoaded);
	LobbyGameServerSetCallback.Register(this, &ThisClass::LobbyGameServerSet);	
}

void ULimenSteamOnlineManager::Deinitialize()
{
	FScopeLock Lock(&CallbackDataSection);
	bCallbacksActive = false;
	++CallbackGeneration;
	LobbyCreatedCallback.Unregister();
	LobbyEnterCallback.Unregister();
	LobbyInviteAcceptedCallback.Unregister();
	LobbyMemberUpdatedCallback.Unregister();
	MemberDataUpdatedCallback.Unregister();
	FriendAvatarImageLoadedCallback.Unregister();
	LobbyGameServerSetCallback.Unregister();
	CurrentLobbyID.Clear();
	CurrentLobbyGameServerID.Clear();
	CurrentLobbyMembersID.Empty();
	bIsLobbyHost = false;
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(TravelTimer);
	Super::Deinitialize();
}

void ULimenSteamOnlineManager::SetLobbyGameServerP2P()
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !CurrentLobbyID.IsValid()) return;

	ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking();
	if (!MatchmakingInterface) return;

	ISteamUser* UserInterface = SteamUser();
	if (!UserInterface) return;

	MatchmakingInterface->SetLobbyGameServer(CurrentLobbyID, 0, 0, UserInterface->GetSteamID());
}

void ULimenSteamOnlineManager::ConnectToGameServer()
{
	FScopeLock Lock(&CallbackDataSection);

	if (!bCallbacksActive || !CurrentLobbyID.IsValid() || !CurrentLobbyGameServerID.IsValid()) return;

	if (!GetWorld() || !GetWorld()->GetFirstPlayerController()) return;

	// A P2P host is the game server itself and must not travel to itself.
	ISteamUser* UserInterface = SteamUser();
	if (!UserInterface || CurrentLobbyGameServerID == UserInterface->GetSteamID()) return;

	const FString SteamURL = FString::Printf(TEXT("Steam.%llu"), CurrentLobbyGameServerID.ConvertToUint64());
	GetWorld()->GetTimerManager().ClearTimer(TravelTimer);
	GetWorld()->GetFirstPlayerController()->ClientTravel(SteamURL, TRAVEL_Absolute);
}

void ULimenSteamOnlineManager::CreateLobby(const ELimenLobbyType Type, const int32 MaxMembers)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || MaxMembers <= 0 || MaxMembers > 250
		|| Type < ELimenLobbyType::Private || Type > ELimenLobbyType::Invisible) return;

	ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking();
	if (!MatchmakingInterface) return;

	MatchmakingInterface->CreateLobby(FromLimenLobbyType(Type), MaxMembers);
}

void ULimenSteamOnlineManager::LeaveLobby()
{
	FScopeLock Lock(&CallbackDataSection);

	if (bCallbacksActive && CurrentLobbyID.IsValid())
	{
		if (ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking())
		{
			MatchmakingInterface->LeaveLobby(CurrentLobbyID);
		}
	}
	++CallbackGeneration;
	CurrentLobbyID.Clear();
	CurrentLobbyGameServerID.Clear();
	CurrentLobbyMembersID.Empty();
	bIsLobbyHost = false;
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(TravelTimer);
}

bool ULimenSteamOnlineManager::IsInLobby()
{
	FScopeLock Lock(&CallbackDataSection);

	return CSteamID(CurrentLobbyID).IsValid();
}

bool ULimenSteamOnlineManager::IsLobbyHost()
{
	FScopeLock Lock(&CallbackDataSection);
	return bIsLobbyHost;
}

TArray<FLimenOnlineUser> ULimenSteamOnlineManager::GetLobbyParticipants()
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !CurrentLobbyID.IsValid()) return {};

	ISteamFriends* FriendsInterface = SteamFriends();
	if (!FriendsInterface) return TArray<FLimenOnlineUser>();

	ISteamUtils* Utils = SteamUtils();
	if (!Utils) return TArray<FLimenOnlineUser>();
	
	TArray<FLimenOnlineUser> LobbyMembers;

	for (const CSteamID& Member : CurrentLobbyMembersID)
	{
		FLimenOnlineUser Temp;
		Temp.Nickname = FriendsInterface->GetFriendPersonaName(Member);

		// 0 means no avatar and -1 means still loading; callers can query again after OnMemberAvatarLoaded.
		const int32 AvatarHandle = FriendsInterface->GetLargeFriendAvatar(Member);
		uint32 Width = 0;
		uint32 Height = 0;
		if (AvatarHandle > 0 && Utils->GetImageSize(AvatarHandle, &Width, &Height))
		{
			TArray<uint8> Image;
			Image.SetNumUninitialized(Width * Height * 4); // 4 bytes per pixel (RGBA)
			if (Utils->GetImageRGBA(AvatarHandle, Image.GetData(), Image.Num()))
			{
				Temp.Avatar = CreateTextureFromRGBA(Image.GetData(), Width, Height);
			}
		}

		LobbyMembers.Push(Temp);
	}

	return LobbyMembers;
}

void ULimenSteamOnlineManager::LobbyCreated(LobbyCreated_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CSteamID(pParam->m_ulSteamIDLobby).IsValid()) return;

	if (pParam->m_eResult != EResult::k_EResultOK)
	{
		// Failed to create
		return;
	}

	const CSteamID NewLobbyID(pParam->m_ulSteamIDLobby);
	if (CurrentLobbyID != NewLobbyID)
	{
		if (CurrentLobbyID.IsValid())
		{
			if (ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking())
			{
				MatchmakingInterface->LeaveLobby(CurrentLobbyID);
			}
		}
		++CallbackGeneration;
		CurrentLobbyGameServerID.Clear();
		CurrentLobbyMembersID.Empty();
	}
	CurrentLobbyID = NewLobbyID;
	bIsLobbyHost = true;
	QueueNotification(&ThisClass::OnLobbyCreated);
}

void ULimenSteamOnlineManager::LobbyJoined(LobbyEnter_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CSteamID(pParam->m_ulSteamIDLobby).IsValid()) return;

	if (pParam->m_EChatRoomEnterResponse != k_EChatRoomEnterResponseSuccess)
	{
		// Failed to join
		return;
	}

	ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking();
	if (!MatchmakingInterface) return;

	if (CurrentLobbyID != CSteamID(pParam->m_ulSteamIDLobby))
	{
		if (CurrentLobbyID.IsValid())
		{
			MatchmakingInterface->LeaveLobby(CurrentLobbyID);
		}
		++CallbackGeneration;
		CurrentLobbyGameServerID.Clear();
		bIsLobbyHost = false;
	}
	CurrentLobbyID = CSteamID(pParam->m_ulSteamIDLobby);
	CurrentLobbyMembersID.Empty();
	const int32 LobbyMembers = MatchmakingInterface->GetNumLobbyMembers(CurrentLobbyID);
	for (int i = 0; i < LobbyMembers; ++i)
	{
		const CSteamID Member = MatchmakingInterface->GetLobbyMemberByIndex(CurrentLobbyID, i);
		CurrentLobbyMembersID.AddUnique(Member);
	}

	// The game server may have been set before we joined, in which case no LobbyGameCreated_t arrives.
	uint32 ServerIP = 0;
	uint16 ServerPort = 0;
	CSteamID ServerID;
	const bool bHasGameServer = MatchmakingInterface->GetLobbyGameServer(CurrentLobbyID, &ServerIP, &ServerPort, &ServerID)
		&& ServerID.IsValid();
	if (bHasGameServer)
	{
		CurrentLobbyGameServerID = ServerID;
	}

	QueueNotification(&ThisClass::OnLobbyJoined);
	if (bHasGameServer)
	{
		QueueNotification(&ThisClass::OnLobbyGameServerSet);
	}
}

void ULimenSteamOnlineManager::LobbyInviteAccepted(GameLobbyJoinRequested_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);

	if (!bCallbacksActive || !pParam || !pParam->m_steamIDLobby.IsValid()) return;

	const uint64 LobbyID = pParam->m_steamIDLobby.ConvertToUint64();
	const uint64 Generation = CallbackGeneration;
	const TWeakObjectPtr<ULimenSteamOnlineManager> WeakThis(this);

	AsyncTask(ENamedThreads::GameThread, [WeakThis, LobbyID, Generation]
	{
		ULimenSteamOnlineManager* Manager = WeakThis.Get();
		if (!Manager || !Manager->bCallbacksActive || Manager->CallbackGeneration != Generation) return;
		ISteamMatchmaking* MatchmakingInterface = SteamMatchmaking();
		if (!MatchmakingInterface) return;

		MatchmakingInterface->JoinLobby(CSteamID(LobbyID));
	});
}
	

void ULimenSteamOnlineManager::LobbyMemberUpdated(LobbyChatUpdate_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CurrentLobbyID.IsValid()
		|| CSteamID(pParam->m_ulSteamIDLobby) != CurrentLobbyID
		|| !CSteamID(pParam->m_ulSteamIDUserChanged).IsValid()) return;

	if (pParam->m_rgfChatMemberStateChange & k_EChatMemberStateChangeEntered)
	{
		// New user joined
		CurrentLobbyMembersID.AddUnique(pParam->m_ulSteamIDUserChanged);
	}
	if (pParam->m_rgfChatMemberStateChange & k_EChatMemberStateChangeLeft)
	{
		// User left
		CurrentLobbyMembersID.Remove(pParam->m_ulSteamIDUserChanged);
	}
	if (pParam->m_rgfChatMemberStateChange & k_EChatMemberStateChangeDisconnected)
	{
		// User disconnected
		CurrentLobbyMembersID.Remove(pParam->m_ulSteamIDUserChanged);
	}
	if (pParam->m_rgfChatMemberStateChange & k_EChatMemberStateChangeKicked)
	{
		// User kicked
		CurrentLobbyMembersID.Remove(pParam->m_ulSteamIDUserChanged);
	}
	if (pParam->m_rgfChatMemberStateChange & k_EChatMemberStateChangeBanned)
	{
		// User banned
		CurrentLobbyMembersID.Remove(pParam->m_ulSteamIDUserChanged);
	}

	QueueNotification(&ThisClass::OnLobbyMemberUpdated);
}

void ULimenSteamOnlineManager::MemberDataUpdated(PersonaStateChange_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CurrentLobbyMembersID.Contains(CSteamID(pParam->m_ulSteamID))) return;

	QueueNotification(&ThisClass::OnMemberDataUpdated);
}

void ULimenSteamOnlineManager::FriendAvatarImageLoaded(AvatarImageLoaded_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CurrentLobbyMembersID.Contains(pParam->m_steamID)) return;

	QueueNotification(&ThisClass::OnMemberAvatarLoaded);
}

void ULimenSteamOnlineManager::LobbyGameServerSet(LobbyGameCreated_t* pParam)
{
	FScopeLock Lock(&CallbackDataSection);
	if (!bCallbacksActive || !pParam || !CurrentLobbyID.IsValid()
		|| CSteamID(pParam->m_ulSteamIDLobby) != CurrentLobbyID
		|| !CSteamID(pParam->m_ulSteamIDGameServer).IsValid()) return;

	CurrentLobbyGameServerID = CSteamID(pParam->m_ulSteamIDGameServer);

	QueueNotification(&ThisClass::OnLobbyGameServerSet);
}

void ULimenSteamOnlineManager::QueueNotification(FLimenLobbyDelegate ULimenSteamOnlineManager::* Delegate)
{
	const TWeakObjectPtr<ULimenSteamOnlineManager> WeakThis(this);
	const uint64 Generation = CallbackGeneration;
	const CSteamID Lobby = CurrentLobbyID;
	AsyncTask(ENamedThreads::GameThread, [WeakThis, Generation, Lobby, Delegate]
	{
		ULimenSteamOnlineManager* Manager = WeakThis.Get();
		if (!Manager || !Manager->bCallbacksActive || Manager->CallbackGeneration != Generation
			|| Manager->CurrentLobbyID != Lobby) return;
		(Manager->*Delegate).Broadcast();
	});
}

UTexture2D* ULimenSteamOnlineManager::CreateTextureFromRGBA(const uint8* ImageData, int32 Width, int32 Height)
{
	if (!ImageData || Width <= 0 || Height <= 0 || Width > 16384 || Height > 16384
		|| static_cast<int64>(Width) * Height * 4 > MAX_int32) return nullptr;
	UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_R8G8B8A8);
	if (!Texture) return nullptr;

	// Lock the texture for writing
	FTexture2DMipMap& Mip = Texture->GetPlatformData()->Mips[0];
	void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(Data, ImageData, Width * Height * 4); // 4 bytes per pixel (RGBA)
	Mip.BulkData.Unlock();

	// Update the texture on the rendering thread
	Texture->UpdateResource();

	return Texture;
}
