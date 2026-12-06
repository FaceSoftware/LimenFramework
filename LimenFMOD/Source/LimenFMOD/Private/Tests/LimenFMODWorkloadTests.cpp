// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenFMODRuntimeTestFixture.h"
#include "HAL/PlatformTime.h"
#include "fmod.hpp"

namespace LimenFMODWorkloads
{
class FEmitters final : public IAutomationLatentCommand
{
public:
	FEmitters(FAutomationTestBase* InTest, int32 InCount, int32 InCycles)
		: Test(InTest), Count(InCount), Cycles(InCycles) {}
	virtual ~FEmitters() override
	{
		for (FMOD::Studio::EventInstance* Instance : RetainedHandles)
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
			if (!Check(Fixture.System->flushCommands(), TEXT("Flush before baseline")) ||
				!Check(Fixture.Description->getInstanceCount(&BaselineInstances), TEXT("Read baseline instances"))) { return true; }
			for (int32 Index = 0; Index < Count; ++Index)
			{
				ULimenFMODAudioComponent* Component = Fixture.AddEmitter(Test, Fixture.Event.Get());
				if (!Component) { return true; }
				Components.Add(Component);
			}
			Start();
			Advance(1);
			return false;
		}
		if (FPlatformTime::Seconds() > Deadline)
		{
			Test->AddError(FString::Printf(TEXT("Emitter workload liveness timeout: stage=%d cycle=%d count=%d (not a performance budget)"), Stage, Cycle, Count));
			return true;
		}
		if (!Fixture.System || !Fixture.System->isValid()) { Test->AddError(TEXT("Runtime disappeared")); return true; }
		const double FlushStart = FPlatformTime::Seconds();
		if (!Check(Fixture.System->flushCommands(), TEXT("Process native event commands"))) { return true; }
		FlushMs += (FPlatformTime::Seconds() - FlushStart) * 1000.0;
		++FlushSamples;

		if (Stage == 1 || Stage == 4)
		{
			bool bAllAdvanced = true;
			for (int32 Index = 0; Index < Components.Num(); ++Index)
			{
				FMOD::Studio::EventInstance* Instance = Components[Index]->StudioInstance;
				if (!Instance || !Instance->isValid()) { Test->AddError(TEXT("Emitter failed to retain a native instance")); return true; }
				FMOD_STUDIO_PLAYBACK_STATE Playback = FMOD_STUDIO_PLAYBACK_STOPPED;
				if (!Check(Instance->getPlaybackState(&Playback), TEXT("Read playback state"))) { return true; }
				if (Playback != FMOD_STUDIO_PLAYBACK_PLAYING) { bAllAdvanced = false; continue; }
				int Timeline = 0;
				if (!Check(Instance->getTimelinePosition(&Timeline), TEXT("Read native timeline"))) { return true; }
				if (InitialTimelines[Index] == INDEX_NONE)
				{
					InitialTimelines[Index] = Timeline;
					const double StartMs = (FPlatformTime::Seconds() - StartTimes[Index]) * 1000.0;
					StartLatencyMs += StartMs;
					MaxStartLatencyMs = FMath::Max(MaxStartLatencyMs, StartMs);
					++StartSamples;
					bAllAdvanced = false;
				}
				else if (Timeline <= InitialTimelines[Index]) { bAllAdvanced = false; }
			}
			if (!bAllAdvanced) { return false; }
			if (Stage == 1) { Advance(2); return false; }
			for (ULimenFMODAudioComponent* Component : Components)
			{
				RetainedHandles.Add(Component->StudioInstance);
				Component->GetOwner()->Destroy();
				Test->TestNull(TEXT("Destroying active owner releases component handle"), Component->StudioInstance);
			}
			Advance(5);
			return false;
		}
		if (Stage == 2)
		{
			const double TickStart = FPlatformTime::Seconds();
			for (ULimenFMODAudioComponent* Component : Components) { Component->TickComponent(1.f / 60.f, LEVELTICK_All, nullptr); }
			TickMs += (FPlatformTime::Seconds() - TickStart) * 1000.0;
			++TickSamples;
			if (++Samples < (Cycles == 1 ? 60 : 2)) { return false; }
			if (!ReportResources()) { return true; }
			for (ULimenFMODAudioComponent* Component : Components) { Component->Stop(); }
			Advance(3);
			return false;
		}
		if (Stage == 3)
		{
			for (ULimenFMODAudioComponent* Component : Components)
			{
				if (!Component->StudioInstance || !Component->StudioInstance->isValid()) { continue; }
				FMOD_STUDIO_PLAYBACK_STATE Playback;
				if (!Check(Component->StudioInstance->getPlaybackState(&Playback), TEXT("Read stopped state"))) { return true; }
				if (Playback != FMOD_STUDIO_PLAYBACK_STOPPED) { return false; }
			}
			Start();
			Advance(4);
			return false;
		}
		for (FMOD::Studio::EventInstance* Instance : RetainedHandles)
		{
			if (Instance && Instance->isValid()) { return false; }
		}
		int Remaining = 0;
		if (!Check(Fixture.Description->getInstanceCount(&Remaining), TEXT("Read post-destruction instances"))) { return true; }
		Test->TestEqual(TEXT("Owned event resources return to baseline"), Remaining, BaselineInstances);
		if (++Cycle < Cycles)
		{
			Components.Reset();
			RetainedHandles.Reset();
			Fixture.Owners.Reset();
			for (int32 Index = 0; Index < Count; ++Index)
			{
				auto* Component = Fixture.AddEmitter(Test, Fixture.Event.Get());
				if (!Component) { return true; }
				Components.Add(Component);
			}
			Samples = 0;
			Start();
			Advance(1);
			return false;
		}
		Test->AddInfo(FString::Printf(TEXT("emitters=%d cycles=%d starts=%d mean_observed_start_ms=%.3f max_observed_start_ms=%.3f component_tick_samples=%d mean_batch_tick_ms=%.3f flush_samples=%d mean_flush_ms=%.3f"),
			Count, Cycles, StartSamples, StartLatencyMs / StartSamples, MaxStartLatencyMs, TickSamples, TickMs / TickSamples, FlushSamples, FlushMs / FlushSamples));
		Test->AddInfo(TEXT("Baseline only; start latency is game-thread polling resolution, not hardware output latency. Component ticks and flushCommands measured separately; no extra Studio update or synthetic audio system."));
		return true;
	}

private:
	bool Check(FMOD_RESULT Result, const TCHAR* Operation) { return LimenFMODRuntimeTests::Check(Test, Result, Operation); }

	void Start()
	{
		StartTimes.Reset();
		InitialTimelines.Init(INDEX_NONE, Count);
		for (ULimenFMODAudioComponent* Component : Components)
		{
			StartTimes.Add(FPlatformTime::Seconds());
			Component->Play();
			RetainedHandles.AddUnique(Component->StudioInstance);
		}
	}

	void Advance(int32 InStage) { Stage = InStage; Deadline = FPlatformTime::Seconds() + 20.0; }

	bool ReportResources()
	{
		int Instances = 0;
		if (!Check(Fixture.Description->getInstanceCount(&Instances), TEXT("Read live native resources"))) { return false; }
		Test->TestEqual(TEXT("Exactly one native event per requested emitter"), Instances, BaselineInstances + Count);
		FMOD_STUDIO_CPU_USAGE StudioCPU = {};
		FMOD_CPU_USAGE CoreCPU = {};
		if (!Check(Fixture.System->getCPUUsage(&StudioCPU, &CoreCPU), TEXT("Read native update/DSP usage"))) { return false; }
		int CurrentBytes = 0;
		int PeakBytes = 0;
		const FMOD_RESULT MemoryResult = FMOD::Memory_GetStats(&CurrentBytes, &PeakBytes, false);
		Test->AddInfo(FString::Printf(TEXT("emitters=%d cycle=%d event_instances=%d studio_update_cpu_percent=%.3f core_dsp_cpu_percent=%.3f process_fmod_alloc_bytes=%d process_fmod_peak_bytes=%d memory_result=%s (global metrics include other runtime audio)"),
			Count, Cycle, Instances, StudioCPU.update, CoreCPU.dsp, CurrentBytes, PeakBytes, UTF8_TO_TCHAR(FMOD_ErrorString(MemoryResult))));
		return true;
	}

	FAutomationTestBase* Test;
	int32 Count;
	int32 Cycles;
	LimenFMODRuntimeTests::FFixture Fixture;
	TArray<ULimenFMODAudioComponent*> Components;
	TArray<FMOD::Studio::EventInstance*> RetainedHandles;
	TArray<double> StartTimes;
	TArray<int32> InitialTimelines;
	int BaselineInstances = 0;
	int32 Cycle = 0;
	int32 Stage = 0;
	int32 Samples = 0;
	int32 StartSamples = 0;
	int32 TickSamples = 0;
	int32 FlushSamples = 0;
	double Deadline = 0.0;
	double StartLatencyMs = 0.0;
	double MaxStartLatencyMs = 0.0;
	double TickMs = 0.0;
	double FlushMs = 0.0;
};
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FLimenFMODEmitterScalingTest, "LimenIntegration.AudioPerformance.FMOD.Emitters",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::PerfFilter)

void FLimenFMODEmitterScalingTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	for (int32 Count : {1, 16, 64, 128}) { Names.Add(FString::Printf(TEXT("Count%d"), Count)); Commands.Add(FString::FromInt(Count)); }
}

bool FLimenFMODEmitterScalingTest::RunTest(const FString& Parameters)
{
	if (FCString::Atoi(*Parameters) == 128)
	{
		// Cold runtime bookkeeping growth is optional: warmed reruns need not grow again.
		AddExpectedMessage(TEXT("fmod_dsp_joblist.cpp(158) - DSP JobList expanding job from 1024 entries to 2048 entries."), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1, false);
	}
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODWorkloads::FEmitters(this, FCString::Atoi(*Parameters), 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODEmitterStressTest, "LimenIntegration.AudioStress.FMOD.PlayStopRestartDestroy",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::StressFilter)

bool FLimenFMODEmitterStressTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(LimenFMODWorkloads::FEmitters(this, 16, 32));
	return true;
}

#endif