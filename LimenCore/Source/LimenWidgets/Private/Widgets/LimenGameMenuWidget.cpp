// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenGameMenuWidget.h"

#include "GameFramework/Pawn.h"


/** Rebinds the controller and refreshes the possessed pawn reference. */
void ULimenGameMenuWidget::BindPlayerController(APlayerController* InPlayerController)
{
	if (BoundPlayerController.IsValid())
	{
		BoundPlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::PossessedPawnChanged);
	}

	Super::BindPlayerController(InPlayerController);

	BoundPlayerController = GetBoundPlayerController();
	if (BoundPlayerController.IsValid())
	{
		BoundPlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::PossessedPawnChanged);
		BoundPawn = BoundPlayerController->GetPawn();
	}
	else
	{
		BoundPawn.Reset();
	}

	PawnBoundUpdated(BoundPawn.Get());
}

/** Returns the currently possessed pawn, if one is bound. */
APawn* ULimenGameMenuWidget::GetBoundPawn() const
{
	return BoundPawn.Get();
}

/** Updates the bound pawn after possession changes. */
void ULimenGameMenuWidget::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	BoundPawn = NewPawn;
	PawnBoundUpdated(BoundPawn.Get());
}
