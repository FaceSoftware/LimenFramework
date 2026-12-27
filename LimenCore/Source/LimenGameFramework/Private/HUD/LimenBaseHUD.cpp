// Copyright Face Software. All Rights Reserved.


#include "HUD/LimenBaseHUD.h"


ALimenBaseHUD::ALimenBaseHUD() : Super()
{
	PrimaryActorTick.bTickEvenWhenPaused = true;
	bAreWidgetsInitialized = false;
	SetTickableWhenPaused(true);
	bForceHideHud = 0;	
}

void ALimenBaseHUD::ShowHUD()
{
	ShowActiveWidget();
}

void ALimenBaseHUD::HideHUD()
{
	HideActiveWidget();
}

void ALimenBaseHUD::ForceHUDState(const bool bForce)
{
	bForceHideHud = bForce;
}

void ALimenBaseHUD::ShowActiveWidget()
{
	if (!ActiveWidget.IsValid()) { return; }
	
	ShowWidget_Internal(ActiveWidget.Get());
}

void ALimenBaseHUD::HideActiveWidget()
{
	if (!ActiveWidget.IsValid()) { return; }
	
	// Bypasses HideWidget_Internal to keep the active reference for ShowActiveWidget
	ULimenWidget* Widget = ActiveWidget.Get();
	if (CanSwitchWidgetVisibility(Widget) && Widget->IsShowing()) { Widget->HideWidget(); }
}

void ALimenBaseHUD::UpdateWidgets(APlayerController* PlayerController, APawn* Pawn)
{
	DestroyWidgets();
	InitializeWidgets();
	
	bAreWidgetsInitialized = true;
	HudInitialized(PlayerController);
}

void ALimenBaseHUD::ShowGameplayWidget(ULimenWidget* GameplayWidget)
{
	if (!GameplayWidget)
	{
		HideCurrentGameplayWidget();
		return;
	}
	if (CurrentGameplayWidget == GameplayWidget) { return; }
	
	HideCurrentGameplayWidget();
	CurrentGameplayWidget = GameplayWidget;
	CurrentGameplayWidget->SetOwningPlayer(GetOwningPlayerController());
	CurrentGameplayWidget->ShowWidget();
}

void ALimenBaseHUD::HideCurrentGameplayWidget()
{
	if (!CurrentGameplayWidget.IsValid()) { return; }
	
	CurrentGameplayWidget->HideWidget();
	CurrentGameplayWidget.Reset();
}

bool ALimenBaseHUD::GetForcedHudState() const
{
	return bForceHideHud;
}

ULimenWidget* ALimenBaseHUD::GetActiveWidget() const
{
	return ActiveWidget.Get();
}

TArray<ULimenWidget*> ALimenBaseHUD::GetWidgetList() const
{
	TArray<ULimenWidget*> Out;
	Out.Reserve(WidgetList.Num());
	for (const auto& Widget : WidgetList)
	{
		Out.Push(Widget.Get());
	}
	return Out;
}

const TSet<TWeakObjectPtr<ULimenWidget>>& ALimenBaseHUD::GetWidgetListRef() const
{
	return WidgetList;
}

void ALimenBaseHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyWidgets();
	Super::EndPlay(EndPlayReason);
}

void ALimenBaseHUD::DestroyWidgets()
{
	// Iterate over a copy since removing a widget may modify the list
	const TSet<TWeakObjectPtr<ULimenWidget>> Widgets = WidgetList;
	for (const TWeakObjectPtr<ULimenWidget>& Widget : Widgets)
	{
		if (Widget.IsValid())
		{
			Widget->RemoveFromParent();
		}
	}
	
	WidgetList.Empty();
	ActiveWidget.Reset();
	CurrentGameplayWidget.Reset();
}

void ALimenBaseHUD::InitializeWidgets()
{
}

void ALimenBaseHUD::HudInitialized(APlayerController* PlayerController)
{
}

bool ALimenBaseHUD::CanSwitchWidgetVisibility(UWidget* InWidget) const
{
	return IsValid(InWidget) && !GetWorld()->bIsTearingDown && !bForceHideHud;
}

void ALimenBaseHUD::ShowWidget_Internal(ULimenWidget* Widget)
{
	if (!CanSwitchWidgetVisibility(Widget)) { return; }
	if (!Widget->IsShowing() && Widget->ShowWidget()) { ActiveWidget = Widget; }
}

void ALimenBaseHUD::HideWidget_Internal(ULimenWidget* Widget)
{
	if (!CanSwitchWidgetVisibility(Widget)) { return; }
	if (Widget->IsShowing() && Widget->HideWidget() && ActiveWidget == Widget) { ActiveWidget.Reset(); }
}

void ALimenBaseHUD::AddWidgetToList(ULimenWidget* InWidget)
{
	const TWeakObjectPtr WeakWidget(InWidget);
	if (!WeakWidget.IsValid()) { return; }
	WidgetList.Add(WeakWidget.Get());
}

void ALimenBaseHUD::RemoveWidgetFromList(ULimenWidget* InWidget)
{
	WidgetList.Remove(TWeakObjectPtr(InWidget));
}
