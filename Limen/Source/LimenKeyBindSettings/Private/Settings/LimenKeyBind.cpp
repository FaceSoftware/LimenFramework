// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Settings/LimenKeyBind.h"

#include "InputMappingContext.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Developer/LimenKeyBindDeveloperSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MappableKeySettings/LimenPlayerMappableKeySettings.h"
#include "Subsystems/LimenKeyBindSubsystem.h"


FSaveableEnhancedActionKeyMapping::FSaveableEnhancedActionKeyMapping(const FEnhancedActionKeyMapping& InKeyMapping)
	: Super(InKeyMapping)
{
}

bool FSaveableEnhancedActionKeyMapping::Serialize(FArchive& Ar)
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
	
	return true;
}

ULimenKeyBind::ULimenKeyBind()
{
	DevelopmentName = TEXT("");
	Category = FText::FromString(TEXT("KeybindCategory"));
	DisplayName = FText::FromString(TEXT("KeybindSetting"));
	Description = FText::FromString(TEXT("This is a keybind setting."));
	bCanEdit = false;
	ActionKeyMappingPtr = nullptr;
	SavedInputHandlingType = EInputActionHandlingType::NotApplicable;
}

void ULimenKeyBind::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	AppliedKeyMapping.Serialize(Ar);
}

void ULimenKeyBind::SetDefaults()
{
	Super::SetDefaults();

	if (DefaultSelection.Action != nullptr) { return; }
	
	bool bFound = false;
	for (auto& InputMappingContextSoftPtr : GetDefault<ULimenKeyBindDeveloperSettings>()->GetAllInputMappingContexts())
	{
		if (InputMappingContextSoftPtr.IsNull())
		{
			continue;
		}

		for (const TStrongObjectPtr MappingContextPtr(InputMappingContextSoftPtr.LoadSynchronous()); auto& Mapping : MappingContextPtr->GetMappings())
		{
			if (Mapping.Action != DefaultSelection.Action)
			{
				continue;
			}

			bFound = true;
			DefaultSelection = Mapping;
			break;
		}

		if (bFound) { break; }
	}
	
	checkf(bFound, TEXT("Unbound input action!"));
}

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

	ActionKeyMappingPtr = InActionKeyMapping;
	DefaultSelection = *InActionKeyMapping;
	
	Super::InitializeSetting(InOwnerSubsystem);
}

bool ULimenKeyBind::SetNewValue(const FEnhancedActionKeyMapping& NewValue)
{
	if (!CanEdit() || IsValueValid(NewValue))
	{
		ULimenCoreStatics::LimenLog(this, FString::Printf(TEXT("Error setting '%s' value"), *GetDisplayName().ToString()), ELogType::Error);
		return false;
	}	
	
	CurrentKeyMapping = FSaveableEnhancedActionKeyMapping(NewValue);
	
	const ULimenPlayerMappableKeySettings* Settings = CurrentKeyMapping.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings != nullptr && Settings->bCanOverrideActionHandlingType)
	{
		SavedInputHandlingType = Settings->InputHandlingType;
	}
	
	OnSettingUpdated.Broadcast(this);
	return true;
}

bool ULimenKeyBind::IsValueValid(const FEnhancedActionKeyMapping& Test)
{
	return Test.Key != EKeys::Invalid;
}

const TArray<FEnhancedActionKeyMapping>& ULimenKeyBind::GetSettingValues() const
{
	static const TArray<FEnhancedActionKeyMapping> DummyData;
	return DummyData;
}

FEnhancedActionKeyMapping ULimenKeyBind::GetCurrentValue() const
{
	return CurrentKeyMapping;
}

FEnhancedActionKeyMapping ULimenKeyBind::GetAppliedValue() const
{
	return AppliedKeyMapping;
}

void ULimenKeyBind::PostDataLoaded()
{
	CurrentKeyMapping = AppliedKeyMapping;
	
	ULimenPlayerMappableKeySettings* Settings = CurrentKeyMapping.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings != nullptr && Settings->bCanOverrideActionHandlingType)
	{
		Settings->InputHandlingType = SavedInputHandlingType;
	}
	
	Super::PostDataLoaded();
}

void ULimenKeyBind::SetInputActionHandlingType(const EInputActionHandlingType NewType)
{
	ULimenPlayerMappableKeySettings* Settings = CurrentKeyMapping.GetPlayerMappableKeySettings<ULimenPlayerMappableKeySettings>();
	if (Settings == nullptr || Settings->InputHandlingType == NewType || !Settings->bCanOverrideActionHandlingType)
	{
		return;
	}

	Settings->InputHandlingType = NewType;
	SavedInputHandlingType = Settings->InputHandlingType;
}

void ULimenKeyBind::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	*ActionKeyMappingPtr = CurrentKeyMapping;
	AppliedKeyMapping = FSaveableEnhancedActionKeyMapping(CurrentKeyMapping);
	OnSettingApplied.Broadcast(this);
}

void ULimenKeyBind::SetDefaultValueImplementation()
{
	// Super::SetDefaultValueImplementation();
	CurrentKeyMapping = FSaveableEnhancedActionKeyMapping(DefaultSelection);
}
