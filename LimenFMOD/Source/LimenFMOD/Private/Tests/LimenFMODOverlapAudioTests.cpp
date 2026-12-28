// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenFMODRuntimeTestFixture.h"
#include "LimenFMODVolumeTestAccess.h"
#include "Components/BoxComponent.h"
#include "HAL/PlatformTime.h"

namespace LimenFMODOverlapAudioTests
{
class FOverlaps final : public IAutomationLatentCommand
{
public:
	FOverlaps(FAutomationTestBase* InTest, bool bInMultipleTriggers, int32 InCycles)
		: Test(InTest), bMultipleTriggers(bInMultipleTriggers), Cycles(InCycles) {}

	virtual ~FOverlaps() override
	{
		for (FMOD::Studio::EventInstance* Instance : Handles)
		{
			if (Instance && Instance->isValid()) { Instance->stop(FMOD_STUDIO_STOP_IMMEDIATE); }
		}
		if (Fixture.System && Fixture.System->isValid()) { Fixture.System->flushCommands(); }
	}

	virtual bool Update() override
	{
		if (Stage == 0)
		{
			if (!Fixture.Initialize(Test, true)) { return true; }
			if (!LimenFMODRuntimeTests::Check(Test, Fixture.Description->getInstanceCount(&Baseline), TEXT("Read volume resource baseline"))) { return true; }
			A = Fixture.World->SpawnActor<AActor>();
			B = Fixture.World->SpawnActor<AActor>();
			if (!Test->TestNotNull(TEXT("First trigger"), A) || !Test->TestNotNull(TEXT("Second trigger"), B)) { return true; }
			return !BeginCycle();
		}
		if (FPlatformTime::Seconds() > Deadline) { Test->AddError(FString::Printf(TEXT("Volume overlap liveness timeout stage=%d cycle=%d"), Stage, Cycle)); return true; }
		if (!LimenFMODRuntimeTests::Check(Test, Fixture.System->flushCommands(), TEXT("Flush real overlap playback"))) { return true; }
		if (Stage == 1)
		{
			if (!Playing(Low)) { return false; }
			if (bMultipleTriggers)
			{
				FLimenFMODVolumeTestAccess::Leave(Low, A);
			}
			else
			{
				FLimenFMODVolumeTestAccess::Enter(High, Low);
				FLimenFMODVolumeTestAccess::Enter(High, Low);
				Test->TestEqual(TEXT("Overlapping low volume tracked once"), FLimenFMODVolumeTestAccess::Count(High), 1);
				FLimenFMODVolumeTestAccess::Enter(High, A);
				Remember(High);
			}
			Advance(2);
			return false;
		}
		if (Stage == 2)
		{
			if (bMultipleTriggers)
			{
				FMOD::Studio::EventInstance* Instance = FLimenFMODVolumeTestAccess::Instance(Low);
				FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_STOPPED;
				if (!Instance || !Instance->isValid() || Instance->getPlaybackState(&State) != FMOD_OK || State != FMOD_STUDIO_PLAYBACK_PLAYING)
				{
					Test->AddError(TEXT("Overlapping-trigger regression: first actor leaving stopped playback while the second actor remains inside."));
					return true;
				}
				if (!Playing(Low)) { return false; }
				FLimenFMODVolumeTestAccess::Leave(Low, B);
			}
			else
			{
				if (!Playing(High) || !Stopped(Low)) { return false; }
				FLimenFMODVolumeTestAccess::Leave(High, A);
				Remember(Low);
			}
			Advance(3);
			return false;
		}
		if (Stage == 3)
		{
			if (bMultipleTriggers)
			{
				if (!Stopped(Low)) { return false; }
				FLimenFMODVolumeTestAccess::Enter(Low, A);
				Remember(Low);
			}
			else
			{
				if (!Playing(Low) || !Stopped(High)) { return false; }
				FLimenFMODVolumeTestAccess::Enter(High, A);
				Remember(High);
			}
			Advance(4);
			return false;
		}
		if (Stage == 4)
		{
			ALimenFMODAudioVolume* Active = bMultipleTriggers ? Low : High;
			if (!Playing(Active)) { return false; }
			Active->Destroy();
			if (bMultipleTriggers) { High->Destroy(); }
			else { Low->Destroy(); }
			Advance(5);
			return false;
		}
		for (FMOD::Studio::EventInstance* Instance : Handles) { if (Instance && Instance->isValid()) { return false; } }
		int Remaining = 0;
		if (!LimenFMODRuntimeTests::Check(Test, Fixture.Description->getInstanceCount(&Remaining), TEXT("Read volume resources after destruction"))) { return true; }
		Test->TestEqual(TEXT("Volume event resources return to baseline"), Remaining, Baseline);
		if (++Cycle < Cycles) { return !BeginCycle(); }
		Test->AddInfo(FString::Printf(TEXT("Completed %d real volume overlap/stop/restart/active-destruction cycles. Overlap callbacks injected; not a physics collision test."), Cycles));
		return true;
	}

private:
	bool BeginCycle()
	{
		Low = Fixture.World->SpawnActor<ALimenFMODAudioVolume>();
		High = Fixture.World->SpawnActor<ALimenFMODAudioVolume>();
		if (!Test->TestNotNull(TEXT("Low-priority volume"), Low) || !Test->TestNotNull(TEXT("High-priority volume"), High)) { return false; }
		Fixture.Owners.Add(Low);
		Fixture.Owners.Add(High);
		for (ALimenFMODAudioVolume* Volume : {Low, High})
		{
			Volume->FindComponentByClass<UBoxComponent>()->SetGenerateOverlapEvents(false);
			FLimenFMODVolumeTestAccess::SetEvent(Volume, Fixture.Event.Get());
			FLimenFMODVolumeTestAccess::Allow(Volume, AActor::StaticClass());
			Volume->DispatchBeginPlay();
		}
		FLimenFMODVolumeTestAccess::SetPriority(Low, 1);
		FLimenFMODVolumeTestAccess::SetPriority(High, 10);
		FLimenFMODVolumeTestAccess::Enter(Low, A);
		FMOD::Studio::EventInstance* First = FLimenFMODVolumeTestAccess::Instance(Low);
		Remember(Low);
		if (bMultipleTriggers)
		{
			FLimenFMODVolumeTestAccess::Enter(Low, B);
			FLimenFMODVolumeTestAccess::Enter(Low, B);
			Remember(Low);
			Test->TestTrue(TEXT("Multiple triggering entries preserve one queued event"), First == FLimenFMODVolumeTestAccess::Instance(Low));
		}
		Advance(1);
		return true;
	}

	void Remember(ALimenFMODAudioVolume* Volume) { Handles.AddUnique(FLimenFMODVolumeTestAccess::Instance(Volume)); }
	void Advance(int32 InStage) { Stage = InStage; InitialTimeline = INDEX_NONE; Deadline = FPlatformTime::Seconds() + 20.0; }
	bool Playing(ALimenFMODAudioVolume* Volume)
	{
		FMOD::Studio::EventInstance* Instance = FLimenFMODVolumeTestAccess::Instance(Volume);
		FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_STOPPED;
		if (!Instance || !Instance->isValid() || Instance->getPlaybackState(&State) != FMOD_OK || State != FMOD_STUDIO_PLAYBACK_PLAYING) { return false; }
		int Timeline = 0;
		if (Instance->getTimelinePosition(&Timeline) != FMOD_OK) { return false; }
		if (InitialTimeline == INDEX_NONE) { InitialTimeline = Timeline; return false; }
		return Timeline > InitialTimeline;
	}
	bool Stopped(ALimenFMODAudioVolume* Volume)
	{
		FMOD::Studio::EventInstance* Instance = FLimenFMODVolumeTestAccess::Instance(Volume);
		if (!Instance || !Instance->isValid()) { return true; }
		FMOD_STUDIO_PLAYBACK_STATE State = FMOD_STUDIO_PLAYBACK_PLAYING;
		return Instance->getPlaybackState(&State) == FMOD_OK && State == FMOD_STUDIO_PLAYBACK_STOPPED;
	}

	FAutomationTestBase* Test;
	bool bMultipleTriggers;
	int32 Cycles;
	LimenFMODRuntimeTests::FFixture Fixture;
	ALimenFMODAudioVolume* Low = nullptr;
	ALimenFMODAudioVolume* High = nullptr;
	AActor* A = nullptr;
	AActor* B = nullptr;
	TArray<FMOD::Studio::EventInstance*> Handles;
	int Baseline = 0;
	int InitialTimeline = INDEX_NONE;
	int32 Stage = 0;
	int32 Cycle = 0;
	double Deadline = 0.0;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODMultipleTriggerAudioTest, "LimenIntegration.Audio.FMOD.Volumes.MultipleTriggers",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenFMODMultipleTriggerAudioTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODOverlapAudioTests::FOverlaps(this, true, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODPriorityAudioTest, "LimenIntegration.Audio.FMOD.Volumes.PriorityPlayback",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenFMODPriorityAudioTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODOverlapAudioTests::FOverlaps(this, false, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODVolumeAudioStressTest, "LimenIntegration.AudioStress.FMOD.VolumeOverlapCycles",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::StressFilter)

bool FLimenFMODVolumeAudioStressTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODOverlapAudioTests::FOverlaps(this, false, 32));
	return true;
}

#endif