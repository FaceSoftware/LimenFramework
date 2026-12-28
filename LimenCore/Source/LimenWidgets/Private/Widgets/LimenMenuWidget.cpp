// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenMenuWidget.h"

#include "Blueprint/WidgetTree.h"

/** Initializes the menu's visibility defaults and widget level. */
ULimenMenuWidget::ULimenMenuWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	DefaultVisibleState = ESlateVisibility::Visible;
	DefaultHiddenState = ESlateVisibility::Collapsed;
	SetWidgetLevel(10);
}

/** Assigns the controller to this menu and its nested menu widgets. */
void ULimenMenuWidget::BindPlayerController(APlayerController* InPlayerController)
{	
	SetOwningPlayer(InPlayerController);
	
	TArray<UWidget*> Widgets;
	WidgetTree->GetChildWidgets(this, Widgets);
	for (auto* Widget : Widgets)
	{
		if (Widget->GetClass()->IsChildOf(StaticClass()))
		{
			auto* Child = Cast<ULimenMenuWidget>(Widget);
			check(Child);
			
			Child->BindPlayerController(InPlayerController);
		}
	}

	BoundPlayerController = InPlayerController;
	PlayerControllerBound(BoundPlayerController.Get());
}
