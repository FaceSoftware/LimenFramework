// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenModularSettingsSubsystem.h"

#include "GameFramework/Pawn.h"


/** @brief Loads setting defaults, initializes storage, and notifies settings of subsystem readiness. */
void ULimenModularSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Load default values
	LoadDefaultSettingsList();
	
#if WITH_EDITOR
	if (UseStorageInEditor())
#endif
	{
		// Parent class will initialize the actual storage.
		Super::Initialize(Collection);
	}
	
	TArray SettingsArray = GetItems<ULimenSetting>();
	for (auto* Setting : SettingsArray)
	{
		check(Setting != nullptr);
		Setting->OnSettingApplied.AddUObject(this, &ThisClass::SettingApplied);
	}
	for (auto* Setting : SettingsArray)
	{
		check(Setting != nullptr);
		Setting->NotifySubsystemInitialized(this);
	}
}

/** @brief Saves settings and tears down the subsystem storage. */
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

/** @brief Prevents this subsystem from being created on dedicated servers. */
bool ULimenModularSettingsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer)) { return false; }
	return !IsRunningDedicatedServer();
}

/** @brief Tracks a new player controller, reapplies eligible settings, and binds pawn changes. */
void ULimenModularSettingsSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);
	
	CurrentPlayerController = NewPlayerController;
	if (!CurrentPlayerController.IsValid()) { return; }
	
	for (ULimenSetting* const& Setting : GetItems<ULimenSetting>())
	{
		if (Setting->ShouldReApplyOnPlayerControllerChange())
		{
			Setting->ReapplySetting();
		}
	}
	
	OnPlayerControllerChanged.Broadcast(CurrentPlayerController.Get());
	
	CurrentPlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::PawnChanged);
	PawnChanged(nullptr, CurrentPlayerController->GetPawn().Get());
}

/** @brief Returns whether the setting class resolves to an editable setting. */
bool ULimenModularSettingsSubsystem::CanEditSetting(const TSubclassOf<ULimenSetting>& Class) const
{
	const ULimenSetting* Setting = GetItem<ULimenSetting>(Class);
	return Setting && Setting->CanEdit();
}

/** @brief Resets and applies every registered setting's default value. */
void ULimenModularSettingsSubsystem::ResetAllToDefault()
{
	for (auto*& Setting : GetItems<ULimenSetting>())
	{
		Setting->SetDefaultValue();
		Setting->ApplySetting();
	}
}

/** @brief Resets and applies the default for the specified setting class. */
void ULimenModularSettingsSubsystem::ResetSettingToDefault(const TSubclassOf<ULimenSetting>& Class)
{
	auto* const& Setting = GetItem<ULimenSetting>(Class);
	if (!Setting) { return; }
	Setting->SetDefaultValue();
	Setting->ApplySetting();
}

/** @brief Returns the setting instance associated with the specified class. */
ULimenSetting* ULimenModularSettingsSubsystem::GetSetting(const TSubclassOf<ULimenSetting> Class) const
{
	return GetItem<ULimenSetting>(Class);
}

/** @brief Tracks a newly possessed pawn and reapplies settings configured for pawn changes. */
void ULimenModularSettingsSubsystem::PawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	CurrentPawn = NewPawn;
	if (!CurrentPawn.IsValid()) { return; }
	
	for (ULimenSetting* const& Setting : GetItems<ULimenSetting>())
	{
		if (Setting->ShouldReApplyOnPawnChange())
		{
			Setting->ReapplySetting();
		}
	}
	
	OnPawnChanged.Broadcast(CurrentPawn.Get());
}

/** @brief Saves settings and broadcasts the applied-setting update. */
void ULimenModularSettingsSubsystem::SettingApplied(const ULimenSetting* UpdatedSetting)
{
	Save();
	OnSettingUpdated.Broadcast(UpdatedSetting);
}
