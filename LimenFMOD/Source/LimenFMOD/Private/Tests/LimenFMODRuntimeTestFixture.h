// Copyright Face Software. All Rights Reserved.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LimenFMODAudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "FMODEvent.h"
#include "FMODStudioModule.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/StrongObjectPtr.h"
#include "fmod_errors.h"
#include "fmod_studio.hpp"

namespace LimenFMODRuntimeTests
{
/** Checks an FMOD result and records its readable error on the automation test. */
inline bool Check(FAutomationTestBase* Test, FMOD_RESULT Result, const TCHAR* Operation)
{
	if (Result == FMOD_OK) { return true; }
	Test->AddError(FString::Printf(TEXT("%s: %s"), Operation, UTF8_TO_TCHAR(FMOD_ErrorString(Result))));
	return false;
}

/** Parses the configured sustained-event GUID, reporting invalid input to the test. */
inline bool EventGuid(FAutomationTestBase* Test, FGuid& Guid)
{
	FString Text = TEXT("ACFEE1AB-3096-452F-A91B-1C17504E4BBB");
	FParse::Value(FCommandLine::Get(), TEXT("LimenAudioEventGuid="), Text);
	if (FGuid::Parse(Text, Guid) && Guid.IsValid()) { return true; }
	Test->AddError(TEXT("Invalid -LimenAudioEventGuid; supply the GUID of a sustained event in loaded runtime banks."));
	return false;
}

/** Owns transient Unreal and FMOD objects used by runtime integration tests. */
struct FFixture
{
	/** Transient game world used to exercise runtime components. */
	TStrongObjectPtr<UWorld> World;
	/** Transient FMOD event asset used by the fixture. */
	TStrongObjectPtr<UFMODEvent> Event;
	/** Runtime FMOD Studio system. */
	FMOD::Studio::System* System = nullptr;
	/** Runtime description resolved from the configured event GUID. */
	FMOD::Studio::EventDescription* Description = nullptr;
	/** Spawned owners tracked for teardown. */
	TArray<TWeakObjectPtr<AActor>> Owners;

	/** Releases spawned actors and the transient world. */
	~FFixture()
	{
		for (const TWeakObjectPtr<AActor>& WeakOwner : Owners)
		{
			AActor* Owner = WeakOwner.Get();
			if (IsValid(Owner))
			{
				if (Owner->HasActorBegunPlay()) { Owner->RouteEndPlay(EEndPlayReason::Destroyed); }
				Owner->Destroy();
			}
		}
		if (System && System->isValid()) { System->flushCommands(); }
		if (World.IsValid())
		{
			World->DestroyWorld(false);
			if (GEngine) { GEngine->DestroyWorldContext(World.Get()); }
		}
	}

	/** Initializes engine and FMOD prerequisites and optionally resolves a sustained event. */
	bool Initialize(FAutomationTestBase* Test, bool bRequireEvent)
	{
		if (!GEngine || !IFMODStudioModule::IsAvailable())
		{
			Test->AddError(TEXT("Requires engine and FMODStudio module."));
			return false;
		}
		auto& Module = IFMODStudioModule::Get();
		System = Module.GetStudioSystem(EFMODSystemContext::Runtime);
		if (!Module.UseSound() || !System || !System->isValid())
		{
			Test->AddError(TEXT("Requires audio-enabled -game/PIE and valid FMOD Runtime; not -nosound or dedicated server."));
			return false;
		}
		if (bRequireEvent)
		{
			Event.Reset(NewObject<UFMODEvent>(GetTransientPackage()));
			if (!EventGuid(Test, Event->AssetGuid)) { return false; }
			Description = Module.GetEventDescription(Event.Get(), EFMODSystemContext::Runtime);
			if (!Description || !Description->isValid())
			{
				Test->AddError(TEXT("Transient event GUID is absent from runtime banks. Default requires Master + BA_Level_AcousticSync_01; no synthetic playback fallback."));
				return false;
			}
			bool bOneshot = true;
			if (!Check(Test, Description->isOneshot(&bOneshot), TEXT("Read loop metadata")) ||
				!Test->TestFalse(TEXT("Fixture supports sustained playback"), bOneshot)) { return false; }
		}
		return CreateWorld(Test);
	}

	/** Creates and initializes the transient game world. */
	bool CreateWorld(FAutomationTestBase* Test)
	{
		World.Reset(UWorld::CreateWorld(EWorldType::Game, false));
		if (!Test->TestNotNull(TEXT("Transient FMOD world"), World.Get())) { return false; }
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World.Get());
		World->InitializeActorsForPlay(FURL());
		return true;
	}

	/** Spawns a Limen ambient sound and assigns the requested FMOD event. */
	ULimenFMODAudioComponent* AddEmitter(FAutomationTestBase* Test, UFMODEvent* InEvent)
	{
		auto* Owner = World->SpawnActor<ALimenFMODAmbientSound>();
		if (!Test->TestNotNull(TEXT("Transient emitter owner"), Owner)) { return nullptr; }
		Owners.Add(Owner);
		auto* Component = Owner->FindComponentByClass<ULimenFMODAudioComponent>();
		if (!Test->TestNotNull(TEXT("Real Limen component"), Component)) { return nullptr; }
		Component->SetEvent(InEvent);
		Owner->DispatchBeginPlay();
		return Component;
	}
};
}

#endif