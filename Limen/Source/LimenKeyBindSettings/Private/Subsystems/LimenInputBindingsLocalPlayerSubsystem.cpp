// Copyright FaceSoftware. All rights reserved.


#include "Subsystems/LimenInputBindingsLocalPlayerSubsystem.h"

#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Subsystems/LimenKeyBindSubsystem.h"


// Initializes priorities for pawn and player-controller mapping contexts.
ULimenInputBindingsLocalPlayerSubsystem::ULimenInputBindingsLocalPlayerSubsystem()
{
	PawnMappingContextPriority = 0;
	PlayerControllerMappingContextPriority = 1;
}

// Tracks the new controller and updates its associated input bindings.
void ULimenInputBindingsLocalPlayerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);

	OldPlayerController = CurrentPlayerController;
	CurrentPlayerController = NewPlayerController;

	// Stale and null weak pointers compare equal, so a null controller always cleans up.
	if (!NewPlayerController || OldPlayerController != CurrentPlayerController)
	{
		if (OldPlayerController.IsValid())
		{
			OldPlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::PossessedPawnChanged);
		}

		UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
		if (InputSystem && ControllerMappingContext.IsValid())
		{
			InputSystem->RemoveMappingContext(ControllerMappingContext.Get());
		}
		ControllerMappingContext.Reset();

		if (!NewPlayerController)
		{
			NewPawnNotify(nullptr);
		}
	}

	UpdateControllerBindings(CurrentPlayerController.Get());
}

// Adds the current pawn's mapping context to the enhanced-input subsystem.
void ULimenInputBindingsLocalPlayerSubsystem::AddPawnMappingContext()
{
	if (!GetLocalPlayerChecked()->PlayerController) return;

	UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!InputSystem) return;

	const ULimenKeyBindSubsystem* KeyBindSubsystem = GetLocalPlayerChecked()->GetSubsystem<ULimenKeyBindSubsystem>();
	if (!KeyBindSubsystem) return;

	const UInputMappingContext* MappingContext = KeyBindSubsystem->GetPawnInputMappingContext(GetLocalPlayerChecked()->PlayerController->GetPawn().Get());
	if (!MappingContext) return;

	InputSystem->AddMappingContext(MappingContext, PawnMappingContextPriority);
}

// Removes the current pawn's mapping context from the enhanced-input subsystem.
void ULimenInputBindingsLocalPlayerSubsystem::RemovePawnMappingContext()
{
	if (!GetLocalPlayerChecked()->PlayerController) return;

	UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!InputSystem) return;

	const ULimenKeyBindSubsystem* KeyBindSubsystem = GetLocalPlayerChecked()->GetSubsystem<ULimenKeyBindSubsystem>();
	if (!KeyBindSubsystem) return;

	const UInputMappingContext* MappingContext = KeyBindSubsystem->GetPawnInputMappingContext(GetLocalPlayerChecked()->PlayerController->GetPawn().Get());
	if (!MappingContext) return;

	InputSystem->RemoveMappingContext(MappingContext);
}

// Adds controller bindings, subscribes to key updates, and observes pawn changes.
void ULimenInputBindingsLocalPlayerSubsystem::UpdateControllerBindings(APlayerController* PC)
{
	if (!PC) return;

	UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (!InputSystem) return;
	ULimenKeyBindSubsystem* KeyBindSubsystem = GetLocalPlayerChecked()->GetSubsystem<ULimenKeyBindSubsystem>();
	if (!KeyBindSubsystem) return;

	if (const UInputMappingContext* PlayerMappings = KeyBindSubsystem->GetPlayerInputMappingContext(PC);
		PlayerMappings != nullptr)
	{
		InputSystem->AddMappingContext(PlayerMappings, PlayerControllerMappingContextPriority);
		ControllerMappingContext = PlayerMappings;
		for (auto& Mapping : PlayerMappings->GetMappings())
		{
			InputBindUpdated(Mapping);
		}

		if (!KeyBindSubsystem->OnKeyBindUpdate.IsBoundToObject(this))
		{
			KeyBindSubsystem->OnKeyBindUpdate.AddUObject(this, &ThisClass::InputBindUpdated);
		}
	}

	if (OldPlayerController != PC)
	{
		PC->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::PossessedPawnChanged);
		PossessedPawnChanged(nullptr, PC->GetPawn().Get());
	}
}

// Requests an enhanced-input rebuild after a key mapping has changed.
void ULimenInputBindingsLocalPlayerSubsystem::InputBindUpdated(const FEnhancedActionKeyMapping& ActionKeyMapping)
{
	UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

	FModifyContextOptions ContextOptions;
	ContextOptions.bForceImmediately = false;
	ContextOptions.bNotifyUserSettings = false;
	ContextOptions.bIgnoreAllPressedKeysUntilRelease = false;

	InputSystem->RequestRebuildControlMappings(ContextOptions, EInputMappingRebuildType::RebuildWithFlush);
}

// Switches pawn mapping contexts and refreshes the enhanced-input mappings.
void ULimenInputBindingsLocalPlayerSubsystem::NewPawnNotify(APawn* NewPawn)
{
	UEnhancedInputLocalPlayerSubsystem* InputSystem = GetLocalPlayerChecked()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	if (InputSystem == nullptr) return;
	ULimenKeyBindSubsystem* KeyBindSubsystem = GetLocalPlayerChecked()->GetSubsystem<ULimenKeyBindSubsystem>();
	if (KeyBindSubsystem == nullptr) return;

	if (const UInputMappingContext* PreviousPawnMappings = KeyBindSubsystem->GetPawnInputMappingContext(CurrentPawn.Get()))
	{
		InputSystem->RemoveMappingContext(PreviousPawnMappings);
	}

	if (const UInputMappingContext* CurrentPawnMappings = KeyBindSubsystem->GetPawnInputMappingContext(NewPawn))
	{
		InputSystem->AddMappingContext(CurrentPawnMappings, PawnMappingContextPriority);
		for (auto& Mapping : CurrentPawnMappings->GetMappings())
		{
			InputBindUpdated(Mapping);
		}
		
		if (!KeyBindSubsystem->OnKeyBindUpdate.IsBoundToObject(this))
		{
			KeyBindSubsystem->OnKeyBindUpdate.AddUObject(this, &ThisClass::InputBindUpdated);
		}
	}

	CurrentPawn = NewPawn;
}

// Forwards pawn possession changes to the common pawn-binding update routine.
void ULimenInputBindingsLocalPlayerSubsystem::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	NewPawnNotify(NewPawn);
}
