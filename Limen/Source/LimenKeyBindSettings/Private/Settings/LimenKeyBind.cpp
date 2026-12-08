// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenKeyBind.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Developer/LimenKeyBindDeveloperSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "MappableKeySettings/LimenPlayerMappableKeySettings.h"
#include "Subsystems/LimenKeyBindSubsystem.h"


// Copies a key mapping into the serializable mapping wrapper.
FSaveableEnhancedActionKeyMapping::FSaveableEnhancedActionKeyMapping(const FEnhancedActionKeyMapping& InKeyMapping)
	: Super(InKeyMapping)
{
}

// Serializes the key as a name so it can be restored independently of FKey internals.
void FSaveableEnhancedActionKeyMapping::Serialize(FArchive& Ar)
{
	if (Ar.IsSaving())
	{
		FName TempValue = Key.GetFName();
		Ar << TempValue;
	}
	else if (Ar.IsLoading())
	{
		FName TempName;
		Ar << TempName;
		Key = FKey(TempName);
	}
}

// Initializes key-binding setting metadata and mapping rebuild defaults.
ULimenKeyBind::ULimenKeyBind()
{
	DevelopmentName = TEXT("");
	Category = FText::FromString(TEXT("KeybindCategory"));
	DisplayName = FText::FromString(TEXT("KeybindSetting"));
	Description = FText::FromString(TEXT("This is a keybind setting."));
	bCanEdit = false;
	ActiveKeyMappingPtr = nullptr;
	SavedInputHandlingType = EInputActionHandlingType::NotApplicable;
	RebuiltMappingContextType = EInputMappingRebuildType::RebuildWithFlush;
}

// Serializes the applied mapping alongside the base setting data.
void ULimenKeyBind::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	AppliedKeyMappingCopy.Serialize(Ar);
}

// Finds and stores the configured default mapping for this input action.
void ULimenKeyBind::SetDefaults()
{
	Super::SetDefaults();

	if (DefaultKeyMappingCopy.Action != nullptr) { return; }
	
	bool bFound = false;
	for (auto& InputMappingContextSoftPtr : GetDefault<ULimenKeyBindDeveloperSettings>()->GetAllInputMappingContexts())
	{
		if (InputMappingContextSoftPtr.IsNull())
		{
			continue;
		}

		for (const TStrongObjectPtr MappingContextPtr(InputMappingContextSoftPtr.LoadSynchronous()); auto& Mapping : MappingContextPtr->GetMappings())
		{
			if (Mapping.Action != DefaultKeyMappingCopy.Action)
			{
				continue;
			}

			bFound = true;
			DefaultKeyMappingCopy = Mapping;
			break;
		}

		if (bFound) { break; }
	}
	
	checkf(bFound, TEXT("Unbound input action!"));
}

// Combines base editability with the mappable-key-specific edit flag.
bool ULimenKeyBind::CanEdit() const
{
	return Super::CanEdit() && bCanEdit;
}

// Initializes setting metadata and links the setting to its live input mapping.
void ULimenKeyBind::InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem, FEnhancedActionKeyMapping* InActionKeyMapping)
{
	check(InActionKeyMapping->IsPlayerMappable())
	
	const auto* MappableKeySettings = InActionKeyMapping->GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (!MappableKeySettings) return;
	
	DevelopmentName = InActionKeyMapping->GetMappingName();
	DisplayName = InActionKeyMapping->GetDisplayName();
	Category = InActionKeyMapping->GetDisplayCategory();
	Description = MappableKeySettings != nullptr ? MappableKeySettings->Description : FText::FromString(TEXT(""));
	bCanEdit = MappableKeySettings->bEditableInGame;
	if (MappableKeySettings->bCanOverrideActionHandlingType)
	{
		SavedInputHandlingType = MappableKeySettings->InputHandlingType;
	}

	ActiveKeyMappingPtr = InActionKeyMapping;
	DefaultKeyMappingCopy = *InActionKeyMapping;
	
	Super::InitializeSetting(InOwnerSubsystem);
}

// Validates and stores a proposed key mapping, notifying listeners when accepted.
bool ULimenKeyBind::SetNewValue(const FEnhancedActionKeyMapping& NewValue)
{
	if (!CanEdit() || !IsValueValid(NewValue))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error changing '%s' keybind value"), *GetDisplayName().ToString()), ELogType::Error);
		return false;
	}	
	
	CurrentKeyMappingCopy = FSaveableEnhancedActionKeyMapping(NewValue);
	
	const ULimenPlayerMappableKeySettings* Settings = CurrentKeyMappingCopy.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings != nullptr && Settings->bCanOverrideActionHandlingType)
	{
		SavedInputHandlingType = Settings->InputHandlingType;
	}
	
	OnSettingUpdated.Broadcast(this);
	return true;
}

// Rejects mappings that use the invalid key sentinel.
bool ULimenKeyBind::IsValueValid(const FEnhancedActionKeyMapping& Test)
{
	return Test.Key != EKeys::Invalid;
}

// Returns an empty list because key mappings are edited as complete mapping values.
const TArray<FEnhancedActionKeyMapping>& ULimenKeyBind::GetSettingValues() const &
{
	static const TArray<FEnhancedActionKeyMapping> DummyData;
	return DummyData;
}

// Returns the currently selected mapping copy.
FEnhancedActionKeyMapping ULimenKeyBind::GetCurrentValue() const
{
	return CurrentKeyMappingCopy;
}

// Returns the mapping copy most recently applied to the live input mapping.
FEnhancedActionKeyMapping ULimenKeyBind::GetAppliedValue() const
{
	return AppliedKeyMappingCopy;
}

// Restores the saved mapping and overridable input-handling type after loading.
void ULimenKeyBind::PostDataLoaded()
{
	CurrentKeyMappingCopy = AppliedKeyMappingCopy;
	
	ULimenPlayerMappableKeySettings* Settings = CurrentKeyMappingCopy.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings != nullptr && Settings->bCanOverrideActionHandlingType)
	{
		Settings->InputHandlingType = SavedInputHandlingType;
	}
	
	Super::PostDataLoaded();
}

// Updates the selected mapping's handling type when the mapping permits overrides.
void ULimenKeyBind::SetInputActionHandlingType(const EInputActionHandlingType NewType)
{
	ULimenPlayerMappableKeySettings* Settings = CurrentKeyMappingCopy.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings == nullptr || Settings->InputHandlingType == NewType || !Settings->bCanOverrideActionHandlingType)
	{
		return;
	}

	Settings->InputHandlingType = NewType;
	SavedInputHandlingType = Settings->InputHandlingType;
}

// Copies the selected mapping into the live mapping and requests input rebuild.
void ULimenKeyBind::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	*ActiveKeyMappingPtr = CurrentKeyMappingCopy;
	
	auto* Subsystem = GetOwnerSubsystem()->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	check(Subsystem)
	
	Subsystem->RequestRebuildControlMappings(RebuiltMappingContextOptions, RebuiltMappingContextType);
}

// Snapshots the current live mapping as the applied value.
void ULimenKeyBind::StoreAppliedValueFromCurrentValue()
{
	// Super::StoreAppliedValueFromCurrentValue();
	
	AppliedKeyMappingCopy = FSaveableEnhancedActionKeyMapping(*ActiveKeyMappingPtr);
}

// Replaces the selected mapping with its configured default copy.
void ULimenKeyBind::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentKeyMappingCopy = FSaveableEnhancedActionKeyMapping(DefaultKeyMappingCopy);
}
