// Copyright Face Software. All Rights Reserved.


#include "Objects/LimenHint.h"

#include "Engine/World.h"
#include "UMG/LimenHintWidget.h"


ULimenHint::ULimenHint()
{
	bIsEnabled = false;
	bHasTriedToShowHint = false;
	bHasBeenVisible = false;
}

void ULimenHint::SetHintWidgetClass(const TSubclassOf<ULimenHintWidget>& InClass)
{
	HintWidgetClass = InClass;
}

void ULimenHint::Initialize()
{
	UWorld* World = GetWorld();
	if (HintWidgetInstance != nullptr || HintWidgetClass == nullptr || World == nullptr || World->GetFirstPlayerController() == nullptr)
	{
		return;
	}
	
	HintWidgetInstance = CreateWidget<ULimenHintWidget>(World->GetFirstPlayerController(), HintWidgetClass);
	if (HintWidgetInstance == nullptr)
	{
		return;
	}

	PreSetup();
	SetupShowHint();
	SetupHideHint();
}

void ULimenHint::Enable()
{
	if (bIsEnabled)
	{
		return;
	}
	
	bIsEnabled = true;
	if (!bHasTriedToShowHint)
	{
		ShowHint();
	}
}

void ULimenHint::Disable()
{
	if (!bIsEnabled)
	{
		return;
	}
	
	bIsEnabled = false;
	HideHintInternal(false);
}

void ULimenHint::ReleaseWidget()
{
	if (IsValid(HintWidgetInstance))
	{
		HintWidgetInstance->RemoveFromParent();
		HintWidgetInstance = nullptr;
	}
}

bool ULimenHint::HasEverBeenVisible() const
{
	return bHasBeenVisible;
}

ULimenHintWidget* ULimenHint::GetHintWidget() const
{
	return HintWidgetInstance.Get();
}

void ULimenHint::SetHintText(FText& OutTitle, FText& OutBody)
{
}

void ULimenHint::PreSetup()
{
}

void ULimenHint::SetupShowHint()
{
}

void ULimenHint::SetupHideHint()
{
}

void ULimenHint::ShowHint()
{
	bHasTriedToShowHint = true;
	
	if (!bIsEnabled)
	{
		return;
	}

	if (HintWidgetInstance == nullptr)
	{
		return;
	}

	if (HintWidgetInstance->IsShowing())
	{
		return;
	}
	
	FText Title, Body;
	SetHintText(Title, Body);
	HintWidgetInstance->SetHintText(Title, Body);
	HintWidgetInstance->ShowWidget();
	bHasBeenVisible = true;
}

void ULimenHint::HideHint()
{
	HideHintInternal(true);
}

void ULimenHint::HideHintInternal(const bool bReleaseWidget)
{
	if (HintWidgetInstance == nullptr)
	{
		return;
	}

	const bool bWasShowing = HintWidgetInstance->IsShowing();

	if (bReleaseWidget)
	{
		ULimenHintWidget* Widget = HintWidgetInstance.Get();
		HintWidgetInstance = nullptr;
		Widget->HideAndRemoveFromParent();
	}
	else
	{
		HintWidgetInstance->HideWidget();
	}

	if (bWasShowing)
	{
		OnHintDismissed.Broadcast();
	}
}
