// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenModularSettingsSubsystem.h"

#include "GameFramework/Pawn.h"


void ULimenModularSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Load default values
	LoadDefaultSettingsList();

	for (auto* Setting : GetItems<ULimenSetting>())
	{
		check(Setting != nullptr);
		Setting->OnSettingUpdated.AddUObject(this, &ThisClass::SettingUpdated);
		Setting->NotifySubsystemInitialized(this);
	}
	
#if WITH_EDITOR
	if (UseStorageInEditor())
#endif
	{
		// Parent class will initialize the actual storage.
		Super::Initialize(Collection);
	}
}

void ULimenModularSettingsSubsystem::Deinitialize()
{
	FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
	Save();
	
#if WITH_EDITOR
	if (UseStorageInEditor())
#endif
	{
		Super::Deinitialize();
	}
}

bool ULimenModularSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	return !IsRunningDedicatedServer();
}

void ULimenModularSettingsSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);
	
	CurrentPlayerController = NewPlayerController;
	if (!CurrentPlayerController.IsValid()) { return; }
	
	for (ULimenSetting* const& Setting : GetItems<ULimenSetting>())
	{
		if (Setting->ShouldReApplyOnPlayerControllerChange())
		{
			Setting->ApplySetting();
		}
	}
	
	OnPlayerControllerChanged.Broadcast(CurrentPlayerController.Get());
	
	CurrentPlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::PawnChanged);
	PawnChanged(nullptr, CurrentPlayerController->GetPawn().Get());
}

bool ULimenModularSettingsSubsystem::CanEditSetting(const TSubclassOf<ULimenSetting>& Class) const
{
	const ULimenSetting* Setting = GetItem<ULimenSetting>(Class);
	return Setting && Setting->CanEdit();
}

void ULimenModularSettingsSubsystem::ResetAllToDefault()
{
	for (auto*& Setting : GetItems<ULimenSetting>())
	{
		Setting->SetDefaultValue();
		Setting->ApplySetting();
	}
}

void ULimenModularSettingsSubsystem::ResetSettingToDefault(const TSubclassOf<ULimenSetting>& Class)
{
	auto* const& Setting = GetItem<ULimenSetting>(Class);
	Setting->SetDefaultValue();
	Setting->ApplySetting();
}

ULimenSetting* ULimenModularSettingsSubsystem::GetSetting(const TSubclassOf<ULimenSetting> Class) const
{
	return GetItem<ULimenSetting>(Class);
}

void ULimenModularSettingsSubsystem::PawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	CurrentPawn = NewPawn;
	if (!CurrentPawn.IsValid()) { return; }
	
	for (ULimenSetting* const& Setting : GetItems<ULimenSetting>())
	{
		if (Setting->ShouldReApplyOnPawnChange())
		{
			Setting->ApplySetting();
		}
	}
	
	OnPawnChanged.Broadcast(CurrentPawn.Get());
}

void ULimenModularSettingsSubsystem::SettingUpdated(const ULimenSetting* UpdatedSetting)
{
	Save();
	OnSettingUpdated.Broadcast(UpdatedSetting);
}
