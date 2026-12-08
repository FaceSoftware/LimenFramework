// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenSensitivitySetting.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/LimenKeyBindSubsystem.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


#define LOCTEXT_NAMESPACE "SensitivitySetting"


class UEnhancedInputLocalPlayerSubsystem;

// Initializes sensitivity metadata, value range, and input-binding defaults.
ULimenSensitivitySetting::ULimenSensitivitySetting()
{
	DevelopmentName = TEXT("setting_sensitivity");
	Category = LOCTEXT("Category", "Mouse");
	DisplayName = LOCTEXT("DisplayName", "Mouse Sensitivity");
	Description = LOCTEXT("Description", "Multiplier for mouse movement.");
	DecimalsDisplayed = 1;

	ValueRange.Reserve(2);
	ValueRange.Push(0.f);
	ValueRange.Push(10.f);
	DefaultSettingValue = 1.f;
	
	bInputActionBoundToPlayerController = false;
}

// Resolves the key-bind subsystem used to locate the relevant input mapping.
void ULimenSensitivitySetting::SetDefaults()
{
	Super::SetDefaults();
	
	KeybindSubsystem = GetOwnerSubsystem<ULimenKeyBindSubsystem>();
	if (!KeybindSubsystem.IsValid())
	{
		KeybindSubsystem = GetOwnerSubsystem()->GetLocalPlayer()->GetSubsystem<ULimenKeyBindSubsystem>();
	}
	
	check(KeybindSubsystem.IsValid())
}

// Reapplies sensitivity when the controlled pawn changes.
bool ULimenSensitivitySetting::ShouldReApplyOnPawnChange() const
{
	// return Super::ShouldReApplyOnPawnChange();
	return true;
}

// Updates the scalar input modifier for the configured action and rebuilds mappings.
void ULimenSensitivitySetting::ApplySettingImplementation(const bool bUserRequest)
{
	Super::ApplySettingImplementation(bUserRequest);

	const UInputMappingContext* Context = bInputActionBoundToPlayerController
		                                ? KeybindSubsystem->GetPlayerInputMappingContext(
			                                GetOwnerSubsystem()->GetCurrentPlayerController())
		                                : KeybindSubsystem->GetPawnInputMappingContext(
			                                GetOwnerSubsystem()->GetCurrentPlayerControllerPawn());
	
	if (!Context) { return; }
	if (!Context->HasMappingForInputAction(BoundInputAction.Get())) { return; }

	for (auto& Mapping : Context->GetMappings())
	{
		if (Mapping.Action == BoundInputAction)
		{
			const TObjectPtr<UInputModifier>* ElementPtr = Mapping.Modifiers.FindByPredicate(
				[](const TObjectPtr<UInputModifier>& Test)
			{
				return Test->IsA<UInputModifierScalar>();
			});
			
			if (ElementPtr)
			{
				UInputModifierScalar* ScalarModifier = CastChecked<UInputModifierScalar>(ElementPtr->Get());
				ScalarModifier->Scalar = FVector(GetCurrentValue());
				
				GetOwnerSubsystem()->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->
				                     RequestRebuildControlMappings(FModifyContextOptions(),
				                                                   EInputMappingRebuildType::Rebuild);
				
				return;
			}
		}
	}
	
}

#undef LOCTEXT_NAMESPACE
