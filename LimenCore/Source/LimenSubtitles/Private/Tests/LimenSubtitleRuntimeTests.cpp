// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenSubtitleRuntimeTestTypes.h"
#include "Components/LimenDialogueSpeakerComponent.h"
#include "Components/SceneComponent.h"
#include "Developer/LimenSubtitlesDeveloperSettings.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "Structs/SubtitleCoreStructs.h"
#include "Subsystems/LimenDialogueSubsystem.h"
#include "TimerManager.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Creates a transient world and dialogue subsystem with isolated test settings. */
	struct FSubtitleRuntimeWorld
	{
		/** Keeps the global frame counter scoped to this fixture. */
		TGuardValue<uint64> FrameCounterScope{GFrameCounter, GFrameCounter};
		/** Subtitle settings modified and restored by this fixture. */
		ULimenSubtitlesDeveloperSettings* Settings = GetMutableDefault<ULimenSubtitlesDeveloperSettings>();
		/** Previous dialogue delay setting. */
		float OldDialogueDelay = Settings->DialogueDelay;
		/** Previous subtitle delay setting. */
		float OldSubtitlesDelay = Settings->SubtitlesDelay;
		/** Previous configured dialogue player class. */
		TSubclassOf<UDialoguePlayerBase> OldPlayer = Settings->DialoguePlayerClass;
		/** Previous configured subtitle widget class. */
		TSubclassOf<ULimenSubtitle> OldSubtitle = Settings->SubtitleWidgetClass;
		/** Previous configured subtitle display class. */
		TSubclassOf<ULimenSubtitleDisplay> OldDisplay = Settings->SubtitleDisplayWidgetClass;
		/** Transient world owned by the fixture. */
		UWorld* World;
		/** Dialogue subsystem created for the transient world. */
		ULimenDialogueSubsystem* Subsystem;
		/** Dialogue cue table used by fixture playback. */
		UDataTable* Data;
		/** Initializes the transient world and optional immediate player configuration. */
		FSubtitleRuntimeWorld(float Delay = 0.f, bool bImmediate = false)
		{
			Settings->DialogueDelay = Delay;
			Settings->SubtitlesDelay = 0.f;
			Settings->DialoguePlayerClass = bImmediate ? ULimenSubtitleImmediateRuntimePlayer::StaticClass() : ULimenSubtitleRuntimePlayer::StaticClass();
			Settings->SubtitleWidgetClass = nullptr;
			Settings->SubtitleDisplayWidgetClass = nullptr;
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			Subsystem = World->GetSubsystem<ULimenDialogueSubsystem>();
			Data = NewObject<UDataTable>(World);
			Data->RowStruct = FLimenDialogueCue::StaticStruct();
			Advance(0.f);
		}
		/** Destroys the world and restores all modified developer settings. */
		~FSubtitleRuntimeWorld()
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
			Settings->DialogueDelay = OldDialogueDelay;
			Settings->SubtitlesDelay = OldSubtitlesDelay;
			Settings->DialoguePlayerClass = OldPlayer;
			Settings->SubtitleWidgetClass = OldSubtitle;
			Settings->SubtitleDisplayWidgetClass = OldDisplay;
		}
		/** Advances the fixture world timer by the requested duration. */
		void Advance(float Seconds) { ++GFrameCounter; World->GetTimerManager().Tick(Seconds); }
		/** Finds the runtime test player with the given playback identifier. */
		ULimenSubtitleRuntimePlayer* Find(const FGuid& Id)
		{
			for (TObjectIterator<ULimenSubtitleRuntimePlayer> It; It; ++It)
			{
				if (It->GetOuter() == Subsystem && It->GetPlayerId() == Id) { return *It; }
			}
			return nullptr;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDialoguePlayerLifecycleTest, "Limen.Core.Subtitles.PlayerFinishAndStopEvents",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies player finish and stop events are emitted exactly once per session. */
bool FLimenDialoguePlayerLifecycleTest::RunTest(const FString& Parameters)
{
	auto* Player = NewObject<ULimenSubtitleRuntimePlayer>();
	Player->SubscribeToFinishEvent(Player, &ULimenSubtitleRuntimePlayer::RecordFinish);
	Player->FinishPlayDialogue();
	TestEqual(TEXT("Idle finish emits no event"), Player->Finishes, 0);
	auto* Data = NewObject<UDataTable>();
	Player->PlayDialogue(Data);
	Player->FinishPlayDialogue();
	Player->FinishPlayDialogue();
	TestEqual(TEXT("Completion is exactly once"), Player->Finishes, 1);
	Player->PlayDialogue(Data);
	Player->StopDialogue();
	Player->StopDialogue();
	TestEqual(TEXT("Stop finishes the next session exactly once"), Player->Finishes, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDialogueTimingTest, "Limen.Core.Subtitles.DelayedPlaybackStopAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies delayed playback, cancellation, and subsystem teardown behavior. */
bool FLimenDialogueTimingTest::RunTest(const FString& Parameters)
{
	FSubtitleRuntimeWorld Fixture(0.2f);
	const FGuid Id = Fixture.Subsystem->PlayDialogue(Fixture.Data);
	auto* Player = Fixture.Find(Id);
	if (!TestNotNull(TEXT("Valid data creates a player"), Player)) { return false; }
	TestEqual(TEXT("Dialogue delay is not replaced by subtitle delay"), Player->Starts, 0);
	Fixture.Advance(0.1f);
	TestEqual(TEXT("No early start"), Player->Starts, 0);
	Fixture.Advance(0.11f);
	TestEqual(TEXT("Dialogue starts after configured delay"), Player->Starts, 1);
	Fixture.Advance(0.5f);
	TestEqual(TEXT("Playback timer is one shot"), Player->Starts, 1);
	Fixture.Subsystem->StopDialogue(Id);
	Fixture.Subsystem->StopDialogue(Id);
	const FGuid PendingId = Fixture.Subsystem->PlayDialogue(Fixture.Data);
	auto* Pending = Fixture.Find(PendingId);
	Fixture.Subsystem->StopDialogue(PendingId);
	Fixture.Advance(0.3f);
	if (TestNotNull(TEXT("Pending player existed"), Pending)) { TestEqual(TEXT("Stop cancels delayed start"), Pending->Starts, 0); }
	int32 TeardownCallbacks = 0;
	const TSharedRef<int32> CallbackOwnership = MakeShared<int32>(0);
	const FGuid TeardownId = Fixture.Subsystem->PlayDialogue(Fixture.Data, [&TeardownCallbacks, CallbackOwnership] { ++TeardownCallbacks; });
	auto* Teardown = Fixture.Find(TeardownId);
	Fixture.Subsystem->Deinitialize();
	Fixture.Advance(0.3f);
	if (TestNotNull(TEXT("Teardown player existed"), Teardown)) { TestEqual(TEXT("Teardown cancels delayed start"), Teardown->Starts, 0); }
	TestEqual(TEXT("Teardown does not fire completion callbacks"), TeardownCallbacks, 0);
	TestEqual(TEXT("Teardown releases callback captures"), CallbackOwnership.GetSharedReferenceCount(), 1);
	TestFalse(TEXT("Deinitialized subsystem rejects playback"), Fixture.Subsystem->PlayDialogue(Fixture.Data).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDialogueCallbackTest, "Limen.Core.Subtitles.ConcurrentCompletionCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies completion callbacks for concurrent dialogue sessions. */
bool FLimenDialogueCallbackTest::RunTest(const FString& Parameters)
{
	FSubtitleRuntimeWorld Fixture;
	int32 First = 0, Second = 0;
	const FGuid FirstId = Fixture.Subsystem->PlayDialogue(Fixture.Data, [&First] { ++First; });
	const FGuid SecondId = Fixture.Subsystem->PlayDialogue(Fixture.Data, [&Second] { ++Second; });
	auto* FirstPlayer = Fixture.Find(FirstId);
	auto* SecondPlayer = Fixture.Find(SecondId);
	if (!TestNotNull(TEXT("First player"), FirstPlayer) || !TestNotNull(TEXT("Second player"), SecondPlayer)) { return false; }
	SecondPlayer->FinishPlayDialogue();
	TestEqual(TEXT("Second completion does not invoke first callback for same table"), First, 0);
	TestEqual(TEXT("Second callback invoked"), Second, 1);
	FirstPlayer->FinishPlayDialogue();
	FirstPlayer->FinishPlayDialogue();
	TestEqual(TEXT("First callback exactly once"), First, 1);
	TestEqual(TEXT("Second callback still exactly once"), Second, 1);
	{
		FSubtitleRuntimeWorld ImmediateFixture(0.f, true);
		int32 Immediate = 0;
		const FGuid ImmediateId = ImmediateFixture.Subsystem->PlayDialogue(ImmediateFixture.Data, [&Immediate] { ++Immediate; });
		TestTrue(TEXT("Synchronous completion retains valid session ID"), ImmediateId.IsValid());
		TestEqual(TEXT("Synchronous completion callback is not lost"), Immediate, 1);
		ImmediateFixture.Subsystem->StopDialogue(ImmediateId);
		TestEqual(TEXT("Stopping completed session does not repeat callback"), Immediate, 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDialogueMissingDataTest, "Limen.Core.Subtitles.MissingDataAndPlayerClass",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies invalid dialogue data and unavailable player classes are handled. */
bool FLimenDialogueMissingDataTest::RunTest(const FString& Parameters)
{
	FSubtitleRuntimeWorld Fixture;
	AddExpectedError(TEXT("Invalid subtitle struct."), EAutomationExpectedErrorFlags::Contains, 3);
	TestFalse(TEXT("Null table rejected"), Fixture.Subsystem->PlayDialogue(nullptr).IsValid());
	auto* Invalid = NewObject<UDataTable>(Fixture.World);
	TestFalse(TEXT("Missing row struct rejected"), Fixture.Subsystem->PlayDialogue(Invalid).IsValid());
	Invalid->RowStruct = FTableRowBase::StaticStruct();
	TestFalse(TEXT("Wrong row struct rejected"), Fixture.Subsystem->PlayDialogue(Invalid).IsValid());
	auto* Unconfigured = NewObject<ULimenDialogueSubsystem>(Fixture.World);
	TestFalse(TEXT("Missing player class rejected"), Unconfigured->PlayDialogue(Fixture.Data).IsValid());
	Fixture.Subsystem->StopDialogue(FGuid::NewGuid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDialogueSpeakerLifecycleTest, "Limen.Core.Subtitles.SpeakerRegistrationLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** Verifies dialogue speaker registration and unregistration lifecycle. */
bool FLimenDialogueSpeakerLifecycleTest::RunTest(const FString& Parameters)
{
	FSubtitleRuntimeWorld Fixture;
	auto* Owner = Fixture.World->SpawnActor<AActor>();
	auto* Audio = NewObject<USceneComponent>(Owner);
	Audio->ComponentTags.Add(TEXT("Dialogue"));
	Owner->AddInstanceComponent(Audio);
	Audio->RegisterComponent();
	auto* Speaker = NewObject<ULimenDialogueSpeakerComponent>(Owner);
	FindFProperty<FNameProperty>(Speaker->GetClass(), TEXT("DialogueAudioComponentTag"))->SetPropertyValue_InContainer(Speaker, TEXT("Dialogue"));
	Speaker->SetSpeakerID(TEXT("Speaker"));
	Owner->AddInstanceComponent(Speaker);
	Speaker->RegisterComponent();
	Owner->DispatchBeginPlay();
	TestTrue(TEXT("BeginPlay registers tagged audio"), Fixture.Subsystem->GetSpeakerComponent(TEXT("Speaker")) == Audio);
	TestFalse(TEXT("Duplicate speaker rejected without replacing original"), Fixture.Subsystem->RegisterSpeaker(TEXT("Speaker"), Speaker));
	TestFalse(TEXT("Null audio rejected"), Fixture.Subsystem->RegisterSpeaker(TEXT("Missing"), nullptr));
	Owner->Destroy();
	TestNull(TEXT("EndPlay unregisters speaker even while audio object remains alive"), Fixture.Subsystem->GetSpeakerComponent(TEXT("Speaker")));
	auto* ReplacementOwner = Fixture.World->SpawnActor<AActor>();
	TestTrue(TEXT("ID reusable after teardown"), Fixture.Subsystem->RegisterSpeaker(TEXT("Speaker"), NewObject<USceneComponent>(ReplacementOwner)));
	Fixture.Subsystem->UnregisterAllSpeakers();
	TestNull(TEXT("Unregister all clears lookup"), Fixture.Subsystem->GetSpeakerComponent(TEXT("Speaker")));
	return true;
}

#endif