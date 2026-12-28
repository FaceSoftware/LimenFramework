// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenBaseHudWidget.h"

#include "Blueprint/WidgetTree.h"
#include "GameFramework/Pawn.h"


/** Initializes default HUD visibility and widget ordering. */
ULimenBaseHudWidget::ULimenBaseHudWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetWidgetLevel(1);
	DefaultVisibleState = ESlateVisibility::HitTestInvisible;
	DefaultHiddenState = ESlateVisibility::Collapsed;
	SetVisibilityInternal(DefaultVisibleState);
}

/** Binds the controller and tracks its currently possessed pawn. */
void ULimenBaseHudWidget::BindPlayerController(APlayerController* InPlayerController)
{
	if (BoundPlayerController.IsValid())
	{
		BoundPlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::PossessedPawnChanged);
	}
	
	BoundPlayerController = InPlayerController;
	PlayerControllerBound(BoundPlayerController.Get());
	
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

/** Returns the currently bound player controller, if any. */
APlayerController* ULimenBaseHudWidget::GetBoundPlayerController() const
{
	return BoundPlayerController.Get();
}

/** Removes controller delegates and clears bound actors during teardown. */
void ULimenBaseHudWidget::NativeDestruct()
{
	if (BoundPlayerController.IsValid())
	{
		BoundPlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::PossessedPawnChanged);
	}
	BoundPlayerController.Reset();
	BoundPawn.Reset();
	Super::NativeDestruct();
}

/** Updates the bound pawn after possession changes. */
void ULimenBaseHudWidget::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	BoundPawn = NewPawn;
	PawnBoundUpdated(BoundPawn.Get());
}
