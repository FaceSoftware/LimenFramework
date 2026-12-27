// Copyright Face Software. All Rights Reserved.


#include "Widgets/LimenWidget.h"

#include "Animation/UMGSequencePlayer.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "LogMacros/LimenLogMacros.h"


/** Initializes visibility, focus, and z-order defaults for the widget. */
ULimenWidget::ULimenWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetIsFocusable(false);
	DefaultVisibleState = ESlateVisibility::Visible;
	DefaultHiddenState = ESlateVisibility::Collapsed;
	SetVisibilityInternal(DefaultVisibleState);
	WidgetLevel = 0;
}

/** Registers internal visibility-change handling after construction. */
void ULimenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// TakeWidget()->SetCanTick(true);
	OnLimenVisibilityChanged.RemoveAll(this);
	OnLimenVisibilityChanged.AddUObject(this, &ThisClass::WidgetVisibilityChanged_Internal);
}

/** Clears delegates and animations before destruction. */
void ULimenWidget::NativeDestruct()
{
	bRemoveAfterHide = false;
	CurrentShownDelegate.Unbind();
	CurrentHiddenDelegate.Unbind();
	CurrentBlueprintDelegate.Unbind();
	OnLimenAnimationFinished.RemoveAll(this);
	OnLimenVisibilityChanged.RemoveAll(this);
	StopAllAnimations();
	bIsAnimating = false;
	Super::NativeDestruct();
}

/** Extension point called when the widget is shown. */
void ULimenWidget::WidgetVisible()
{
}

/** Extension point called when the widget is hidden. */
void ULimenWidget::WidgetHidden()
{
}

/** Shows the widget, optionally bypassing its show animation. */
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
	
	// A newer show request supersedes a pending removal
	bRemoveAfterHide = false;
	SetVisibility(DefaultVisibleState);
	WidgetVisible();
	OnLimenVisibilityChanged.Broadcast(true);
	
	if (!bSkipAnimation && ShowAnimation)
	{
		bIsAnimating = true;
		ShowAnimationHandle = PlayAnimation(ShowAnimation.Get());
		ShowAnimationHandle.GetAnimationState()->GetOnWidgetAnimationFinished().AddUObject(this, &ThisClass::ShowAnimationFinished);
	}
	else
	{
		ShowAnimationFinished();
	}

	return true;
}

/** Shows the widget and invokes a callback when showing completes. */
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

/** Returns the configured show animation duration, or zero if absent. */
float ULimenWidget::GetShowAnimationDuration() const
{
	return ShowAnimation ? ShowAnimation->GetEndTime() : 0.f;
}

/** Stops a hide animation and forces the widget to show. */
bool ULimenWidget::ForceShowWidget(bool bSkipAnimation)
{
	bRemoveAfterHide = false;
	StopHideAnimationWithFlush();
	return ShowWidget(bSkipAnimation);
}

/** Hides the widget, optionally skipping animation or overriding current state. */
bool ULimenWidget::HideWidget(const bool bSkipAnimation, const bool bForce)
{
	if (bForce || (!bIsAnimating && !IsHiding()))
	{		
		const bool bAnimationScheduled = [&] () -> bool
		{
			if (!bSkipAnimation && HideAnimation)
			{
				bIsAnimating = true;
				HideAnimationHandle = PlayAnimation(HideAnimation.Get());
			
				if (FWidgetAnimationState* AnimationState = HideAnimationHandle.GetAnimationState())
				{
					AnimationState->GetOnWidgetAnimationFinished().AddUObject(this, &ThisClass::HideAnimationFinished);
					return true;
				}
			}
			return false;
		}();
		
		WidgetHidden();
		
		if (UNLIKELY(!bAnimationScheduled))
		{
			HideAnimationFinished();
		}
		
		OnLimenVisibilityChanged.Broadcast(false);
		
		return true;
	}
	
	return false;
}

/** Returns the configured hide animation duration, or zero if absent. */
float ULimenWidget::GetHideAnimationDuration() const
{
	return HideAnimation ? HideAnimation->GetEndTime() : 0.f;
}

/** Stops a show animation and forces the widget to hide. */
bool ULimenWidget::ForceHideWidget(bool bSkipAnimation)
{
	StopShowAnimationWithFlush();
	return HideWidget(bSkipAnimation);
}

/** Hides the widget and invokes a Blueprint callback when hiding completes. */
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

/** Hides the widget and invokes a native callback when hiding completes. */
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

/** Hides the widget before removing it from its parent. */
void ULimenWidget::HideAndRemoveFromParent()
{
	if (!GetParent() && !IsInViewport())
	{
		RemoveFromParent();
		return;
	}

	// HideWidget ignores requests while animating, so the animation completion finishes the removal
	if (IsAnimating())
	{
		bRemoveAfterHide = true;
		return;
	}

	TWeakObjectPtr WeakThis(this);
	HideWidget(FLimenWidgetHidden::CreateLambda([WeakThis]
	{
		if (WeakThis.IsValid())
		{
			WeakThis->RemoveFromParent();
		}
	}));
}

/** Toggles between the configured visible and hidden states. */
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

/** Returns whether the widget is attached and in its visible state. */
bool ULimenWidget::IsShowing() const
{	
	return (GetParent() || IsInViewport()) && GetVisibility() == DefaultVisibleState;
}

/** Returns whether the widget is attached and in its hidden state. */
bool ULimenWidget::IsHiding() const
{
	return (GetParent() || IsInViewport()) && GetVisibility() == DefaultHiddenState;
}

/** Returns whether a show or hide animation is running. */
bool ULimenWidget::IsAnimating() const
{
	return bIsAnimating;
}

/** Sets the viewport z-order used when showing this widget. */
void ULimenWidget::SetWidgetLevel(const int32 NewLevel)
{
	WidgetLevel = NewLevel;
}

/** Returns this widget's viewport z-order. */
uint8 ULimenWidget::GetWidgetLevel() const
{
	return WidgetLevel;
}

/** Sets the visibility assigned when the widget is shown. */
void ULimenWidget::SetDefaultVisibleState(const ESlateVisibility NewDefaultVisibleState)
{
	DefaultVisibleState = NewDefaultVisibleState;
}

/** Sets the visibility assigned when the widget is hidden. */
void ULimenWidget::SetDefaultHiddenState(const ESlateVisibility NewDefaultHiddenState)
{
	DefaultHiddenState = NewDefaultHiddenState;
}

/** Returns the configured visible state. */
ESlateVisibility ULimenWidget::GetDefaultVisibleState() const
{
	return DefaultVisibleState;
}

/** Returns the configured hidden state. */
ESlateVisibility ULimenWidget::GetDefaultHiddenState() const
{
	return DefaultHiddenState;
}

/** Stops and flushes the show animation. */
void ULimenWidget::StopShowAnimationWithFlush()
{
	StopAnimation(ShowAnimation.Get());
	FlushAnimations();
}

/** Stops and flushes the hide animation. */
void ULimenWidget::StopHideAnimationWithFlush()
{
	StopAnimation(HideAnimation.Get());
	FlushAnimations();
}

/** Stops and flushes all widget animations. */
void ULimenWidget::StopAllAnimationsWithFlush()
{
	StopAllAnimations();
	FlushAnimations();
}

/** Adds the widget to the viewport at its configured z-order. */
void ULimenWidget::ShowWidgetMethod()
{
	AddToViewport(WidgetLevel);
}

/** Applies the configured hidden visibility state. */
void ULimenWidget::HideWidgetMethod()
{
	SetVisibility(DefaultHiddenState);
}

/** Shows every nested Limen widget in the widget tree. */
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

/** Recursively hides nested Limen widgets. */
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

/** Executes pending completion callbacks and broadcasts animation completion. */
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

/** Internal hook for visibility-change notifications. */
void ULimenWidget::WidgetVisibilityChanged_Internal(const bool bVisible)
{
}

/** Removes and marks the widget for garbage collection after a hide. */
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

/** Handles completion of the show animation state callback. */
void ULimenWidget::ShowAnimationFinished(FWidgetAnimationState& State)
{
	ShowAnimationFinished();
}

/** Completes showing and notifies listeners. */
void ULimenWidget::ShowAnimationFinished()
{
	bIsAnimating = false;
	WidgetAnimationEnd_Internal(true);
	OnLimenAnimationFinished.Broadcast(true);
	
	if (bRemoveAfterHide)
	{
		// HideAnimationFinished performs the removal
		HideWidget();
	}
}

/** Handles completion of the hide animation state callback. */
void ULimenWidget::HideAnimationFinished(FWidgetAnimationState& State)
{
	HideAnimationFinished();
}

/** Completes hiding and notifies listeners. */
void ULimenWidget::HideAnimationFinished()
{
	bIsAnimating = false;
	HideWidgetMethod();
	WidgetAnimationEnd_Internal(false);
	OnLimenAnimationFinished.Broadcast(false);
	
	if (bRemoveAfterHide)
	{
		bRemoveAfterHide = false;
		RemoveFromParent();
	}
}
