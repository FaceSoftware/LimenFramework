// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenMenuWrapperWidget.h"

#include "GameFramework/PlayerController.h"


/** Initializes the prerequisite callback counter. */
ULimenMenuWrapperWidget::ULimenMenuWrapperWidget()
{
	NumChecks = 0;
}

/** Hides the menu and restores game-only input. */
void ULimenMenuWrapperWidget::ReturnToGame()
{
	HideWidget();
	
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->SetShowMouseCursor(false);
	}
}

/** Checks initialization after the player controller is bound. */
void ULimenMenuWrapperWidget::PlayerControllerBound_Implementation(APlayerController* InPlayerController)
{
	Super::PlayerControllerBound_Implementation(InPlayerController);
	CheckInitialization_Internal();
}

/** Checks initialization after the pawn binding is updated. */
void ULimenMenuWrapperWidget::PawnBoundUpdated_Implementation(APawn* NewPawn)
{
	Super::PawnBoundUpdated_Implementation(NewPawn);
	CheckInitialization_Internal();
}

/** Signals initialization once both required binding callbacks have occurred. */
void ULimenMenuWrapperWidget::CheckInitialization_Internal()
{
	// Stop counting at the threshold so the uint8 cannot wrap around
	if (NumChecks < 2 && ++NumChecks == 2)
	{
		OnWidgetInitialized();
	}
}
