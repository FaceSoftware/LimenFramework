// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenWidget.h"

#include "Animation/UMGSequencePlayer.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "LogMacros/LimenLogMacros.h"


ULimenWidget::ULimenWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetIsFocusable(false);
	DefaultVisibleState = ESlateVisibility::Visible;
	DefaultHiddenState = ESlateVisibility::Collapsed;
	SetVisibilityInternal(DefaultVisibleState);
	WidgetLevel = 0;
}

void ULimenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// TakeWidget()->SetCanTick(true);
	OnLimenVisibilityChanged.RemoveAll(this);
	OnLimenVisibilityChanged.AddUObject(this, &ThisClass::WidgetVisibilityChanged_Internal);
}

void ULimenWidget::NativeDestruct()
{
	CurrentShownDelegate.Unbind();
	CurrentHiddenDelegate.Unbind();
	CurrentBlueprintDelegate.Unbind();
	OnLimenAnimationFinished.RemoveAll(this);
	OnLimenVisibilityChanged.RemoveAll(this);
	StopAllAnimations();
	bIsAnimating = false;
	Super::NativeDestruct();
}

void ULimenWidget::WidgetVisible()
{
}

void ULimenWidget::WidgetHidden()
{
}

bool ULimenWidget::ShowWidget(const bool bSkipAnimation)
{
	if (bIsAnimating) return false;
	
	if (!IsInViewport() && !GetParent())
	{
		ShowWidgetMethod();
		LIMEN_LOG(LogLimenCore, Log, this, TEXT("Widget added to viewport with ZOrder = %d"), WidgetLevel);
	}
	else if (IsShowing())
	{
		return false;
	}
	
	SetVisibility(DefaultVisibleState);
	WidgetVisible();
	OnLimenVisibilityChanged.Broadcast(true);
	
	if (!bSkipAnimation && ShowAnimation)
	{
		bIsAnimating = true;
		ShowAnimationHandle = PlayAnimation(ShowAnimation.Get(), 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
		ShowAnimationHandle.GetAnimationState()->GetOnWidgetAnimationFinished().AddUObject(this, &ThisClass::ShowAnimationFinished);
	}
	else
	{
		ShowAnimationFinished();
	}

	return true;
}

void ULimenWidget::ShowWidget(const FLimenWidgetShown& OnWidgetShown)
{
	if (IsShowing() && !IsAnimating())
	{
		OnWidgetShown.ExecuteIfBound();
		return;
	}

	if (IsAnimating()) return;
	CurrentShownDelegate = OnWidgetShown;
	if (!ShowWidget(false)) CurrentShownDelegate.Unbind();
}

float ULimenWidget::GetShowAnimationDuration() const
{
	return ShowAnimation ? ShowAnimation->GetEndTime() : 0.f;
}

bool ULimenWidget::ForceShowWidget(bool bSkipAnimation)
{
	StopHideAnimationWithFlush();
	return ShowWidget(bSkipAnimation);
}

bool ULimenWidget::HideWidget(const bool bSkipAnimation, const bool bForce)
{
	if (bForce || (!bIsAnimating && !IsHiding()))
	{
		WidgetHidden();
		OnLimenVisibilityChanged.Broadcast(false);
		
		if (!bSkipAnimation && HideAnimation)
		{
			bIsAnimating = true;
			HideAnimationHandle = PlayAnimation(HideAnimation.Get(), 0.f, 1, EUMGSequencePlayMode::Forward, 1.f, false);
			HideAnimationHandle.GetAnimationState()->GetOnWidgetAnimationFinished().AddUObject(this, &ThisClass::HideAnimationFinished);
		}
		else
		{
			HideAnimationFinished();
		}
		
		return true;
	}
	
	return false;
}

float ULimenWidget::GetHideAnimationDuration() const
{
	return HideAnimation ? HideAnimation->GetEndTime() : 0.f;
}

bool ULimenWidget::ForceHideWidget(bool bSkipAnimation)
{
	StopShowAnimationWithFlush();
	return HideWidget(bSkipAnimation);
}

void ULimenWidget::HideWidgetWithCallback(FLimenBlueprintWidgetHidden OnWidgetHidden)
{
	if (IsHiding() && !IsAnimating())
	{
		OnWidgetHidden.ExecuteIfBound();
		return;
	}

	if (IsAnimating()) return;
	CurrentBlueprintDelegate = OnWidgetHidden;
	if (!HideWidget()) CurrentBlueprintDelegate.Unbind();
}

void ULimenWidget::HideWidget(const FLimenWidgetHidden& OnWidgetHidden, const bool bForce)
{
	if (!bForce && IsHiding() && !IsAnimating())
	{
		OnWidgetHidden.ExecuteIfBound();
		return;
	}

	if (!bForce && IsAnimating()) return;
	CurrentHiddenDelegate = OnWidgetHidden;
	if (!HideWidget(false, bForce)) CurrentHiddenDelegate.Unbind();
}

void ULimenWidget::RemoveFromParent()
{
	if (!GetParent() && !IsInViewport())
	{
		Super::RemoveFromParent();
		return;
	}

	TWeakObjectPtr WeakThis(this);
	HideWidget(FLimenWidgetHidden::CreateLambda([WeakThis]
	{
		if (WeakThis.IsValid())
		{
			WeakThis->Super::RemoveFromParent();
		}
	}));
}

void ULimenWidget::InstantlyRemoveFromParent()
{
	Super::RemoveFromParent();
}

void ULimenWidget::ToggleWidgetVisibility()
{
	if (IsShowing())
	{
		HideWidget();
	}
	else
	{
		ShowWidget();
	}
}

bool ULimenWidget::IsShowing() const
{	
	return (GetParent() || IsInViewport()) && GetVisibility() == DefaultVisibleState;
}

bool ULimenWidget::IsHiding() const
{
	return (GetParent() || IsInViewport()) && GetVisibility() == DefaultHiddenState;
}

bool ULimenWidget::IsAnimating() const
{
	return bIsAnimating;
}

void ULimenWidget::SetWidgetLevel(const int32 NewLevel)
{
	WidgetLevel = NewLevel;
}

uint8 ULimenWidget::GetWidgetLevel() const
{
	return WidgetLevel;
}

void ULimenWidget::SetDefaultVisibleState(const ESlateVisibility NewDefaultVisibleState)
{
	DefaultVisibleState = NewDefaultVisibleState;
}

void ULimenWidget::SetDefaultHiddenState(const ESlateVisibility NewDefaultHiddenState)
{
	DefaultHiddenState = NewDefaultHiddenState;
}

ESlateVisibility ULimenWidget::GetDefaultVisibleState() const
{
	return DefaultVisibleState;
}

ESlateVisibility ULimenWidget::GetDefaultHiddenState() const
{
	return DefaultHiddenState;
}

void ULimenWidget::StopShowAnimationWithFlush()
{
	StopAnimation(ShowAnimation.Get());
	FlushAnimations();
}

void ULimenWidget::StopHideAnimationWithFlush()
{
	StopAnimation(HideAnimation.Get());
	FlushAnimations();
}

void ULimenWidget::StopAllAnimationsWithFlush()
{
	StopAllAnimations();
	FlushAnimations();
}

void ULimenWidget::ShowWidgetMethod()
{
	AddToViewport(WidgetLevel);
}

void ULimenWidget::HideWidgetMethod()
{
	SetVisibility(DefaultHiddenState);
}

void ULimenWidget::ShowAllChildren()
{
	TArray<UWidget*> Widgets;
	WidgetTree->GetAllWidgets(Widgets);
	for (UWidget* Widget : Widgets)
	{
		auto* Temp = Cast<ULimenWidget>(Widget);
		if (!Temp)
		{
			continue;
		}
		
		Temp->ShowWidget();
	}
}

void ULimenWidget::HideAllChildren()
{
	if (!WidgetTree)
	{
		return;
	}

	
	TArray<UWidget*> Widgets;
	WidgetTree->GetChildWidgets(this, Widgets);
	for (const auto Widget : Widgets)
	{
		auto* Temp = Cast<ULimenWidget>(Widget);
		if (!Temp)
		{
			continue;
		}
		
		Temp->HideAllChildren();
		Temp->HideWidget();
	}
}

void ULimenWidget::WidgetAnimationEnd_Internal(const bool bVisible)
{
	if (bVisible)
	{
		if (CurrentShownDelegate.IsBound())
		{
			FLimenWidgetShown Callback = CurrentShownDelegate;
			CurrentShownDelegate.Unbind();
			Callback.ExecuteIfBound();
		}
	}
	else
	{
		if (CurrentBlueprintDelegate.IsBound())
		{
			FLimenBlueprintWidgetHidden Callback = CurrentBlueprintDelegate;
			CurrentBlueprintDelegate.Unbind();
			Callback.ExecuteIfBound();
		}
		if (CurrentHiddenDelegate.IsBound())
		{
			FLimenWidgetHidden Callback = CurrentHiddenDelegate;
			CurrentHiddenDelegate.Unbind();
			Callback.ExecuteIfBound();
		}
	}
	
}

void ULimenWidget::WidgetVisibilityChanged_Internal(const bool bVisible)
{
}

void ULimenWidget::DestroyWidgetInternal(const bool bIsHideAnimation)
{
	if (!bIsHideAnimation)
	{
		return;
	}
	
	RemoveFromParent();
	RemoveFromRoot();
	MarkAsGarbage();
}

void ULimenWidget::ShowAnimationFinished(FWidgetAnimationState& State)
{
	ShowAnimationFinished();
}

void ULimenWidget::ShowAnimationFinished()
{
	bIsAnimating = false;
	WidgetAnimationEnd_Internal(true);
	OnLimenAnimationFinished.Broadcast(true);
}

void ULimenWidget::HideAnimationFinished(FWidgetAnimationState& State)
{
	HideAnimationFinished();
}

void ULimenWidget::HideAnimationFinished()
{
	bIsAnimating = false;
	HideWidgetMethod();
	WidgetAnimationEnd_Internal(false);
	OnLimenAnimationFinished.Broadcast(false);
}
