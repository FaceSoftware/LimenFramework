// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/BoxComponent.h"
#include "Components/LimenFMODAudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FMODEvent.h"
#include "FMODStudioModule.h"
#include "HAL/PlatformTime.h"
#include "LimenFMODVolumeTestAccess.h"
#include "LimenFMODRuntimeTestFixture.h"
#include "UObject/StrongObjectPtr.h"
#include "fmod_errors.h"
#include "fmod_studio.hpp"

namespace LimenFMODAudioIntegration
{
class FPlaybackLifecycleCommand final : public IAutomationLatentCommand
{
public:
	FPlaybackLifecycleCommand(FAutomationTestBase* InTest, bool bInVolume)
		: Test(InTest), bVolume(bInVolume)
	{
	}

	virtual ~FPlaybackLifecycleCommand() override
	{
		if (bRestoreGlobal && System && System->isValid())
		{
			System->setParameterByID(Parameter.id, OriginalParameter, true);
		}
		if (World.IsValid())
		{
			if (Owner && Owner->HasActorBegunPlay()) Owner->RouteEndPlay(EEndPlayReason::Destroyed);
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World.Get());
		}
		// Also clean up overwritten volume handles if the duplicate-playback regression returns.
		for (FMOD::Studio::EventInstance* Owned : Instances)
		{
			if (Owned && Owned->isValid())
			{
				Owned->stop(FMOD_STUDIO_STOP_IMMEDIATE);
			}
		}
		if (System && System->isValid()) System->flushCommands();
	}

	virtual bool Update() override
	{
		if (Stage == 0) return !Initialize();
		if (!System || !System->isValid()) return Fail(TEXT("FMOD runtime disappeared during playback"));
		if (!Check(System->flushCommands(), TEXT("Flush runtime commands"))) return true;
		if (FPlatformTime::Seconds() > Deadline)
		{
			return Fail(FString::Printf(TEXT("Timed out waiting for real audio lifecycle stage %d"), Stage));
		}

		if (Stage == 1 || Stage == 3)
		{
			FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_STOPPED;
			if (!Instance || !Instance->isValid()) return Fail(TEXT("Playback did not retain a valid FMOD event instance"));
			if (!Check(Instance->getPlaybackState(&State), TEXT("Query playback state"))) return true;
			if (State != FMOD_STUDIO_PLAYBACK_PLAYING) return false;
			int Timeline = 0;
			if (!Check(Instance->getTimelinePosition(&Timeline), TEXT("Query real event timeline"))) return true;
			if (InitialTimeline == INDEX_NONE)
			{
				InitialTimeline = Timeline;
				return false;
			}
			if (Timeline <= InitialTimeline) return false;
			Test->AddInfo(TEXT("Runtime event reports PLAYING and its timeline advanced."));
			if (Stage == 1)
			{
				if (bVolume)
				{
					FLimenFMODVolumeTestAccess::Enter(Volume, Trigger);
					FMOD::Studio::EventInstance* Repeated = FLimenFMODVolumeTestAccess::Instance(Volume);
					Instances.AddUnique(Repeated);
					if (!Test->TestTrue(TEXT("Repeated triggering overlap preserves the playing instance"), Repeated == Instance)) return true;
					FLimenFMODVolumeTestAccess::Leave(Volume, Trigger);
				}
				else
				{
					if (!VerifyParameters()) return true;
					Component->Stop();
				}
				Advance(2);
			}
			else
			{
				Owner->RouteEndPlay(EEndPlayReason::Destroyed);
				Test->TestFalse(TEXT("Owner has ended play"), Owner->HasActorBegunPlay());
				if (Component) Test->TestNull(TEXT("Component EndPlay releases its native handle"), Component->StudioInstance);
				Advance(4);
			}
			return false;
		}

		if (Stage == 2)
		{
			if (Instance && Instance->isValid())
			{
				FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_PLAYING;
				if (!Check(Instance->getPlaybackState(&State), TEXT("Query stopped event"))) return true;
				if (State != FMOD_STUDIO_PLAYBACK_STOPPED) return false;
			}
			Test->AddInfo(TEXT("Explicit stop completed."));
			Start();
			Advance(3);
			return false;
		}

		if (Instance && Instance->isValid()) return false;
		Test->AddInfo(TEXT("Restarted event was stopped and released by owner EndPlay."));
		return true;
	}

private:
	bool Initialize()
	{
		if (!GEngine || !IFMODStudioModule::IsAvailable())
		{
			Fail(TEXT("Requires an initialized engine and FMODStudio module; no dependency skips are allowed"));
			return false;
		}
		IFMODStudioModule& Module = IFMODStudioModule::Get();
		System = Module.GetStudioSystem(EFMODSystemContext::Runtime);
		if (!Module.UseSound() || !System || !System->isValid())
		{
			Fail(TEXT("Requires audio-enabled -game or PIE with a real FMOD Runtime system. Do not use -nosound or a dedicated server."));
			return false;
		}
		if (!Module.AreBanksLoaded())
		{
			Fail(TEXT("FMOD runtime banks are not loaded; stage Content/FMOD/Desktop and enable normal bank loading"));
			return false;
		}
		EventFixture.Reset(NewObject<UFMODEvent>());
		if (!LimenFMODRuntimeTests::EventGuid(Test, EventFixture->AssetGuid)) return false;
		UFMODEvent* Event = EventFixture.Get();
		FMOD::Studio::EventDescription* Description = Module.GetEventDescription(Event, EFMODSystemContext::Runtime);
		if (!Description || !Description->isValid())
		{
			Fail(TEXT("Real event is absent from runtime banks; requires Master and BA_Level_AcousticSync_01 banks"));
			return false;
		}
		bool bOneshot = true;
		if (!Check(Description->isOneshot(&bOneshot), TEXT("Query event loop metadata"))
			|| !Test->TestFalse(TEXT("Fixture event supports sustained lifecycle checks"), bOneshot)) return false;
		if (!bVolume && !FindParameter(Description)) return false;
		World.Reset(UWorld::CreateWorld(EWorldType::Game, false));
		if (!Test->TestNotNull(TEXT("Audio test world"), World.Get())) return false;
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World.Get());
		World->InitializeActorsForPlay(FURL());
		if (bVolume)
		{
			Volume = World->SpawnActor<ALimenFMODAudioVolume>();
			Owner = Volume;
			Trigger = World->SpawnActor<AActor>();
			if (!Test->TestNotNull(TEXT("Volume"), Volume) || !Test->TestNotNull(TEXT("Trigger"), Trigger)) return false;
			Volume->FindComponentByClass<UBoxComponent>()->SetGenerateOverlapEvents(false);
			FLimenFMODVolumeTestAccess::SetEvent(Volume, Event);
		}
		else
		{
			Owner = World->SpawnActor<ALimenFMODAmbientSound>();
			if (!Test->TestNotNull(TEXT("Ambient owner"), Owner)) return false;
			Component = Owner->FindComponentByClass<ULimenFMODAudioComponent>();
			if (!Test->TestNotNull(TEXT("Limen audio component"), Component)) return false;
			Component->SetEvent(Event);
		}
		Owner->DispatchBeginPlay();
		Start();
		Advance(1);
		return true;
	}

	bool FindParameter(FMOD::Studio::EventDescription* Description)
	{
		int Count = 0;
		if (!Check(Description->getParameterDescriptionCount(&Count), TEXT("Read authored parameters"))) return false;
		for (int Index = 0; Index < Count; ++Index)
		{
			if (!Check(Description->getParameterDescriptionByIndex(Index, &Parameter), TEXT("Read parameter metadata"))) return false;
			if (Parameter.type == FMOD_STUDIO_PARAMETER_GAME_CONTROLLED
				&& !(Parameter.flags & (FMOD_STUDIO_PARAMETER_READONLY | FMOD_STUDIO_PARAMETER_AUTOMATIC))
				&& Parameter.maximum > Parameter.minimum)
			{
				Test->AddInfo(FString::Printf(TEXT("Authored writable parameter: %s (%s)"), UTF8_TO_TCHAR(Parameter.name),
					(Parameter.flags & FMOD_STUDIO_PARAMETER_GLOBAL) ? TEXT("global; restored after test") : TEXT("local component parameter")));
				return true;
			}
		}
		Fail(TEXT("Real ambience event has no writable authored parameter; parameter coverage cannot be skipped"));
		return false;
	}

	bool VerifyParameters()
	{
		const bool bGlobal = (Parameter.flags & FMOD_STUDIO_PARAMETER_GLOBAL) != 0;
		if (bGlobal)
		{
			if (!Check(System->getParameterByID(Parameter.id, &OriginalParameter), TEXT("Save global parameter"))) return false;
			bRestoreGlobal = true;
		}
		for (float Value : {Parameter.minimum, Parameter.maximum})
		{
			if (bGlobal)
			{
				if (!Check(System->setParameterByID(Parameter.id, Value, true), TEXT("Set authored global parameter"))) return false;
			}
			else
			{
				Component->SetParameter(FName(UTF8_TO_TCHAR(Parameter.name)), Value);
			}
			if (!Check(System->flushCommands(), TEXT("Flush parameter change"))) return false;
			float Actual = 0.f;
			const FMOD_RESULT Result = bGlobal ? System->getParameterByID(Parameter.id, &Actual)
				: Instance->getParameterByID(Parameter.id, &Actual);
			if (!Check(Result, TEXT("Read parameter from native runtime, not the component cache"))
				|| !Test->TestTrue(TEXT("Authored parameter round-trips both range endpoints"), FMath::IsNearlyEqual(Actual, Value))) return false;
		}
		return true;
	}

	void Start()
	{
		if (bVolume)
		{
			FLimenFMODVolumeTestAccess::Enter(Volume, Trigger);
			Instance = FLimenFMODVolumeTestAccess::Instance(Volume);
			Instances.AddUnique(Instance);
			FLimenFMODVolumeTestAccess::Enter(Volume, Trigger);
			FMOD::Studio::EventInstance* Repeated = FLimenFMODVolumeTestAccess::Instance(Volume);
			Instances.AddUnique(Repeated);
			Test->TestTrue(TEXT("Same-tick repeated overlap preserves the queued instance"), Repeated == Instance);
		}
		else
		{
			Component->Play();
			Instance = Component->StudioInstance;
		}
		Instances.AddUnique(Instance);
	}

	void Advance(int InStage)
	{
		Stage = InStage;
		InitialTimeline = INDEX_NONE;
		Deadline = FPlatformTime::Seconds() + 20.0;
	}

	bool Check(FMOD_RESULT Result, const TCHAR* Operation)
	{
		if (Result == FMOD_OK) return true;
		Fail(FString::Printf(TEXT("%s: %s"), Operation, UTF8_TO_TCHAR(FMOD_ErrorString(Result))));
		return false;
	}

	bool Fail(const FString& Message)
	{
		Test->AddError(Message);
		return true;
	}

	FAutomationTestBase* Test;
	bool bVolume;
	TStrongObjectPtr<UWorld> World;
	AActor* Owner = nullptr;
	AActor* Trigger = nullptr;
	ALimenFMODAudioVolume* Volume = nullptr;
	ULimenFMODAudioComponent* Component = nullptr;
	FMOD::Studio::System* System = nullptr;
	FMOD::Studio::EventInstance* Instance = nullptr;
	TArray<FMOD::Studio::EventInstance*> Instances;
	FMOD_STUDIO_PARAMETER_DESCRIPTION Parameter = {};
	float OriginalParameter = 0.f;
	bool bRestoreGlobal = false;
	int Stage = 0;
	TStrongObjectPtr<UFMODEvent> EventFixture;
	int InitialTimeline = INDEX_NONE;
	double Deadline = 0.0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODComponentAudioIntegrationTest, "LimenIntegration.Audio.FMOD.ComponentLifecycle",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenFMODComponentAudioIntegrationTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODAudioIntegration::FPlaybackLifecycleCommand(this, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeAudioIntegrationTest, "LimenIntegration.Audio.FMOD.VolumeLifecycle",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenFMODVolumeAudioIntegrationTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODAudioIntegration::FPlaybackLifecycleCommand(this, true));
	return true;
}

#endif