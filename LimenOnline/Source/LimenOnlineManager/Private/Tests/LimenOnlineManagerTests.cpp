#include "OnlineManagers/LimenSteamOnlineManager.h"

#if WITH_DEV_AUTOMATION_TESTS

#include <steam/isteamuser.h>
#include "LimenOnlineManagerTestTypes.h"
#include "Async/TaskGraphInterfaces.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"
#include "Misc/CoreMisc.h"
#include "OnlineSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"

/** @brief Provides controlled access to private manager state for tests. */
struct FLimenOnlineManagerTestAccess
{
	static CSteamID Lobby(uint32 Account = 42)
	{
		return CSteamID(Account, k_EChatInstanceFlagLobby, k_EUniversePublic, k_EAccountTypeChat);
	}
	static void Seed(ULimenSteamOnlineManager& Manager)
	{
		Manager.CurrentLobbyID = Lobby();
		Manager.CurrentLobbyGameServerID = CSteamID(55, k_EUniversePublic, k_EAccountTypeIndividual);
		Manager.CurrentLobbyMembersID.Add(CSteamID(66, k_EUniversePublic, k_EAccountTypeIndividual));
		Manager.bIsLobbyHost = true;
	}
	static bool Cleared(const ULimenSteamOnlineManager& Manager)
	{
		return !Manager.CurrentLobbyID.IsValid() && !Manager.CurrentLobbyGameServerID.IsValid()
			&& Manager.CurrentLobbyMembersID.IsEmpty() && !Manager.bIsLobbyHost;
	}
	static void NullCallbacks(ULimenSteamOnlineManager& Manager)
	{
		Manager.LobbyCreated(nullptr);
		Manager.LobbyJoined(nullptr);
		Manager.LobbyInviteAccepted(nullptr);
		Manager.LobbyMemberUpdated(nullptr);
		Manager.MemberDataUpdated(nullptr);
		Manager.FriendAvatarImageLoaded(nullptr);
		Manager.LobbyGameServerSet(nullptr);
	}
	static void Member(ULimenSteamOnlineManager& Manager, CSteamID LobbyID, uint32 Change)
	{
		LobbyChatUpdate_t Event{};
		Event.m_ulSteamIDLobby = LobbyID.ConvertToUint64();
		Event.m_ulSteamIDUserChanged = CSteamID(77, k_EUniversePublic, k_EAccountTypeIndividual).ConvertToUint64();
		Event.m_rgfChatMemberStateChange = Change;
		Manager.LobbyMemberUpdated(&Event);
	}
	static int32 Members(const ULimenSteamOnlineManager& Manager) { return Manager.CurrentLobbyMembersID.Num(); }
	static void Activate(ULimenSteamOnlineManager& Manager) { Manager.bCallbacksActive = true; }
	static void Deactivate(ULimenSteamOnlineManager& Manager) { Manager.bCallbacksActive = false; }
	static void InvalidEvents(ULimenSteamOnlineManager& Manager)
	{
		LobbyEnter_t Enter{};
		Enter.m_EChatRoomEnterResponse = k_EChatRoomEnterResponseSuccess;
		Manager.LobbyJoined(&Enter);
		LobbyCreated_t Created{};
		Created.m_eResult = k_EResultFail;
		Manager.LobbyCreated(&Created);
		GameLobbyJoinRequested_t Invite{};
		Manager.LobbyInviteAccepted(&Invite);
		LobbyGameCreated_t Server{};
		Server.m_ulSteamIDLobby = Lobby(99).ConvertToUint64();
		Manager.LobbyGameServerSet(&Server);
	}
	static UTexture2D* Texture(const uint8* Data, int32 Width, int32 Height)
	{
		return ULimenSteamOnlineManager::CreateTextureFromRGBA(Data, Width, Height);
	}
};

/** @brief Verifies lobby-type conversion and fallback behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineConversionsTest, "Limen.Online.Manager.Conversions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineConversionsTest::RunTest(const FString& Parameters)
{
	for (ELimenLobbyType Type : {ELimenLobbyType::Private, ELimenLobbyType::FriendsOnly,
		ELimenLobbyType::Public, ELimenLobbyType::Invisible})
	{
		TestTrue(TEXT("Supported lobby type round trip"),
			ULimenSteamOnlineManager::FromSteamLobbyType(ULimenSteamOnlineManager::FromLimenLobbyType(Type)) == Type);
	}
	TestTrue(TEXT("Unknown Steam type is unsupported"),
		ULimenSteamOnlineManager::FromSteamLobbyType(static_cast<ELobbyType>(255)) == ELimenLobbyType::Unsupported);
	TestTrue(TEXT("Unsupported input has safe private fallback"),
		ULimenSteamOnlineManager::FromLimenLobbyType(ELimenLobbyType::Unsupported) == k_ELobbyTypePrivate);
	TestTrue(TEXT("Unknown input has safe private fallback"),
		ULimenSteamOnlineManager::FromLimenLobbyType(static_cast<ELimenLobbyType>(255)) == k_ELobbyTypePrivate);
	return true;
}

/** @brief Verifies the manager's offline lifecycle and state cleanup. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineOfflineTest, "Limen.Online.Manager.OfflineLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineOfflineTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSteamOnlineManager> Manager(NewObject<ULimenSteamOnlineManager>(Instance.Get()));
	const bool bSteamUsable = !IsRunningDedicatedServer() && !IsRunningCommandlet()
		&& IOnlineSubsystem::Get(STEAM_SUBSYSTEM) && SteamUser() && SteamMatchmaking();
	TestEqual(TEXT("Auto-creation follows Steam availability"), Manager->ShouldCreateSubsystem(Instance.Get()), bSteamUsable);
	TestFalse(TEXT("Starts outside lobby"), Manager->IsInLobby());
	TestFalse(TEXT("Starts non-host"), Manager->IsLobbyHost());
	TestTrue(TEXT("Offline participant query is empty"), Manager->GetLobbyParticipants().IsEmpty());
	Manager->ConnectToGameServer();
	Manager->SetLobbyGameServerP2P();
	FLimenOnlineManagerTestAccess::NullCallbacks(*Manager);
	TestTrue(TEXT("Null callbacks preserve empty state"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
	FLimenOnlineManagerTestAccess::Seed(*Manager);
	Manager->LeaveLobby();
	TestTrue(TEXT("Offline leave clears all local lobby state"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
	Manager->LeaveLobby();
	FLimenOnlineManagerTestAccess::Seed(*Manager);
	Manager->Deinitialize();
	TestTrue(TEXT("Deinitialization clears all local lobby state"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
	Manager->Deinitialize();
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
	TestTrue(TEXT("Late callbacks cannot repopulate torn-down manager"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
	return true;
}

/** @brief Verifies invalid avatar image inputs are handled safely. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineImageInputsTest, "Limen.Online.Manager.InvalidAvatarInputs",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineImageInputsTest::RunTest(const FString& Parameters)
{
	const uint8 Pixel[4] = {0, 0, 0, 255};
	TestNull(TEXT("Null pixel data rejected"), FLimenOnlineManagerTestAccess::Texture(nullptr, 1, 1));
	TestNull(TEXT("Zero width rejected"), FLimenOnlineManagerTestAccess::Texture(Pixel, 0, 1));
	TestNull(TEXT("Negative height rejected"), FLimenOnlineManagerTestAccess::Texture(Pixel, 1, -1));
	TestNull(TEXT("Overflow dimensions rejected before allocation"), FLimenOnlineManagerTestAccess::Texture(Pixel, MAX_int32, MAX_int32));
	return true;
}

/** @brief Verifies manager callback lifecycle and state handling. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineCallbacksTest, "Limen.Online.Manager.CallbackLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineCallbacksTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSteamOnlineManager> Manager(NewObject<ULimenSteamOnlineManager>(Instance.Get()));
	TStrongObjectPtr<ULimenOnlineManagerTestReceiver> Receiver(NewObject<ULimenOnlineManagerTestReceiver>());
	Manager->OnLobbyMemberUpdated.AddDynamic(Receiver.Get(), &ULimenOnlineManagerTestReceiver::Notify);
	FLimenOnlineManagerTestAccess::Activate(*Manager);
	FLimenOnlineManagerTestAccess::NullCallbacks(*Manager);
	FLimenOnlineManagerTestAccess::InvalidEvents(*Manager);
	TestTrue(TEXT("Malformed callbacks preserve empty lobby"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
	FLimenOnlineManagerTestAccess::Seed(*Manager);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(99), k_EChatMemberStateChangeEntered);
	TestEqual(TEXT("Different lobby update ignored"), FLimenOnlineManagerTestAccess::Members(*Manager), 1);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
	TestEqual(TEXT("Duplicate member is unique"), FLimenOnlineManagerTestAccess::Members(*Manager), 2);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestEqual(TEXT("Valid member notifications delivered"), Receiver->Notifications, 2);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeDisconnected);
	TestEqual(TEXT("Disconnected member removed"), FLimenOnlineManagerTestAccess::Members(*Manager), 1);
	FLimenOnlineManagerTestAccess::Deactivate(*Manager);
	Manager->LeaveLobby();
	FLimenOnlineManagerTestAccess::Activate(*Manager);
	FLimenOnlineManagerTestAccess::Seed(*Manager);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestEqual(TEXT("Queued callback from previous lobby generation suppressed"), Receiver->Notifications, 2);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeLeft);
	Manager->Deinitialize();
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestEqual(TEXT("Queued callback suppressed after teardown"), Receiver->Notifications, 2);
	FLimenOnlineManagerTestAccess::Activate(*Manager);
	FLimenOnlineManagerTestAccess::Seed(*Manager);
	FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
	TWeakObjectPtr<ULimenSteamOnlineManager> WeakManager(Manager.Get());
	Manager.Reset();
	CollectGarbage(RF_NoFlags);
	TestFalse(TEXT("Manager actually collected before dispatch"), WeakManager.IsValid());
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestEqual(TEXT("Collected callback owner is not invoked"), Receiver->Notifications, 2);
	return true;
}

/** @brief Stress-tests callback generation guards and teardown behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineManagerStressTest, "LimenStress.Online.Manager.GenerationAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

bool FLimenOnlineManagerStressTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> Instance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenOnlineManagerTestReceiver> Receiver(NewObject<ULimenOnlineManagerTestReceiver>());
	TArray<TWeakObjectPtr<ULimenSteamOnlineManager>> Retired;
	for (int32 Round = 0; Round < 128; ++Round)
	{
		TStrongObjectPtr<ULimenSteamOnlineManager> Manager(NewObject<ULimenSteamOnlineManager>(Instance.Get()));
		Manager->OnLobbyMemberUpdated.AddDynamic(Receiver.Get(), &ULimenOnlineManagerTestReceiver::Notify);
		FLimenOnlineManagerTestAccess::Activate(*Manager);
		FLimenOnlineManagerTestAccess::Seed(*Manager);
		for (int32 Event = 0; Event < 32; ++Event)
		{
			FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
		}
		TestEqual(TEXT("Callback burst does not duplicate member storage"), FLimenOnlineManagerTestAccess::Members(*Manager), 2);
		FLimenOnlineManagerTestAccess::Deactivate(*Manager);
		Manager->LeaveLobby();
		FLimenOnlineManagerTestAccess::Activate(*Manager);
		FLimenOnlineManagerTestAccess::Seed(*Manager);
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestEqual(TEXT("Previous generation burst is suppressed"), Receiver->Notifications, 0);
		FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeLeft);
		Manager->Deinitialize();
		Manager->Deinitialize();
		FLimenOnlineManagerTestAccess::Member(*Manager, FLimenOnlineManagerTestAccess::Lobby(), k_EChatMemberStateChangeEntered);
		TestTrue(TEXT("Repeated teardown and late event leave bounded empty state"), FLimenOnlineManagerTestAccess::Cleared(*Manager));
		Retired.Add(Manager.Get());
		Manager.Reset();
		if (Round % 8 == 7)
		{
			CollectGarbage(RF_NoFlags);
			for (const auto& Weak : Retired) { TestFalse(TEXT("Retired manager is collectible before queued callback dispatch"), Weak.IsValid()); }
			Retired.Reset();
		}
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
		TestEqual(TEXT("No stale callbacks escape teardown"), Receiver->Notifications, 0);
	}
	AddInfo(TEXT("Manager stress: 128 generations; 32 queued member events per generation; GC every 8 retired managers; no external Steam calls validated."));
	return true;
}

#endif