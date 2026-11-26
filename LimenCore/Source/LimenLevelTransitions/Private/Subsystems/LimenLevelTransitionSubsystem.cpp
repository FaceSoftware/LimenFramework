// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenLevelTransitionSubsystem.h"

#include "Developer/LimenLoadingScreenSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Objects/LimenLoadingScreenBackend.h"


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
	
	if (Settings->LoadingScreenBackend.IsNull())
	{
		// Class not set
		return false;
	}
	if (Settings->LoadingScreenBackend.LoadSynchronous() == nullptr)
	{
		// Class is invalid, corrupted state, etc. Triggered by hot reload, removing classes, etc.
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

	const UClass* BackendClass = Settings->LoadingScreenBackend.LoadSynchronous();
	auto* BackendPtr = NewObject<ULimenLoadingScreenBackend>(this, BackendClass, NAME_None, RF_Transient);
	Backend = TStrongObjectPtr(BackendPtr);
	
	PSOProgressHandle = Backend->GetPSOProgressDelegate().AddUObject(this, &ThisClass::BackendPSOProgressNotify);
	
	Backend->Initialize(&LoadingScreens, &DefaultLoadingScreen);
}

void ULimenLevelTransitionSubsystem::Deinitialize()
{
	Backend->GetPSOProgressDelegate().Remove(PSOProgressHandle);
	Backend->Deinitialize();
	Backend.Reset();
	
	Super::Deinitialize();
}

bool ULimenLevelTransitionSubsystem::IsLoadingScreenActive() const
{
	return Backend->IsLoadingScreenActive();
}

int32 ULimenLevelTransitionSubsystem::GetPSOsLeft() const
{
	return Backend->GetRemainingPSOs();
}

int32 ULimenLevelTransitionSubsystem::GetTotalPSOs() const
{
	return Backend->GetTotalPSOs();
}

void ULimenLevelTransitionSubsystem::BackendPSOProgressNotify(int32 Total, int32 Remaining)
{
	OnPSOProgressUpdated.Broadcast(Total, Remaining);
}
