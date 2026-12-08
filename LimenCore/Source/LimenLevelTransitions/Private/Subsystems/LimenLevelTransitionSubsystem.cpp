// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Level transition subsystem implementation: creates the configured loading screen
 * backend liaison and forwards its PSO progress and completion events.
 */

#include "Subsystems/LimenLevelTransitionSubsystem.h"

#include "Developer/LimenLoadingScreenSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Objects/LimenLoadingScreenLiaison.h"


ULimenLevelTransitionSubsystem::ULimenLevelTransitionSubsystem() : Super()
{
}

bool ULimenLevelTransitionSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}
	
	auto* Settings = GetDefault<ULimenLoadingScreenSettings>();
	check(Settings)
	
	if (Settings->LoadingScreenLiaison.IsNull())
	{
		// Class not set
		return false;
	}
	if (Settings->LoadingScreenLiaison.LoadSynchronous() == nullptr)
	{
		// Class is invalid, corrupted state, etc. Triggered by hot reload, removing/renaming classes, etc.
		return false;
	}
	
#if WITH_EDITOR
	
	if (!Settings->bDisplayLoadingScreenInEditor)
	{
		return false;
	}
	
#endif
	
	return !IsRunningDedicatedServer() && !IsRunningCommandlet();
}

void ULimenLevelTransitionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LoadingScreens = GetDefault<ULimenLoadingScreenSettings>()->LoadingScreens;
	DefaultLoadingScreen = GetDefault<ULimenLoadingScreenSettings>()->DefaultLoadingScreen;
	
	auto* Settings = GetDefault<ULimenLoadingScreenSettings>();
	check(Settings)

	const UClass* BackendClass = Settings->LoadingScreenLiaison.LoadSynchronous();
	if (!BackendClass || BackendClass->HasAnyClassFlags(CLASS_Abstract)) { return; }
	auto* BackendPtr = NewObject<ULimenLoadingScreenLiaison>(this, BackendClass, NAME_None, RF_Transient);
	Backend = TStrongObjectPtr(BackendPtr);
	
	if (Backend.IsValid())
	{
		PSOProgressHandle = Backend->GetPSOProgressDelegate().AddUObject(this, &ThisClass::BackendPSOProgressNotify);
		LoadingCompletedHandle = Backend->GetLoadingCompletedDelegate().AddUObject(this, &ThisClass::BackendLoadingCompletedNotify);
		
		Backend->Initialize(&LoadingScreens, &DefaultLoadingScreen);
	}
}

void ULimenLevelTransitionSubsystem::Deinitialize()
{
	if (Backend.IsValid())
	{
		Backend->GetPSOProgressDelegate().Remove(PSOProgressHandle);
		Backend->GetLoadingCompletedDelegate().Remove(LoadingCompletedHandle);
		Backend->Deinitialize();
		Backend.Reset();
	}
	
	Super::Deinitialize();
}

bool ULimenLevelTransitionSubsystem::IsLoadingScreenActive() const
{
	return Backend.IsValid() && Backend->IsLoadingScreenActive();
}

int32 ULimenLevelTransitionSubsystem::GetPSOsLeft() const
{
	return Backend.IsValid() ? Backend->GetRemainingPSOs() : 0;
}

int32 ULimenLevelTransitionSubsystem::GetTotalPSOs() const
{
	return Backend.IsValid() ? Backend->GetTotalPSOs() : 0;
}

const ULimenLoadingScreenParameters* ULimenLevelTransitionSubsystem::GetCurrentLoadingScreenParameters() const
{
	return Backend.IsValid() ? Backend->GetCurrentLoadingScreenParameters() : nullptr;
}

void ULimenLevelTransitionSubsystem::BackendPSOProgressNotify(int32 Total, int32 Remaining)
{
	OnPSOProgressUpdated.Broadcast(Total, Remaining);
}

void ULimenLevelTransitionSubsystem::BackendLoadingCompletedNotify()
{
	OnLoadingCompleted.Broadcast();
}
