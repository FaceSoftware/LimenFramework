// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenMenuWrapperWidget.h"


/** Initializes the prerequisite callback counter. */
ULimenMenuWrapperWidget::ULimenMenuWrapperWidget()
{
	NumChecks = 0;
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
	if (++NumChecks == 2)
	{
		OnWidgetInitialized();
	}
}
