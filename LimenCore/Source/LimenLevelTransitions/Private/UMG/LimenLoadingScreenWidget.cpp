// Copyright Face Software. All Rights Reserved.


/**
 * @file
 * Loading screen widget implementation: viewport-persistent presentation bound to the
 * level transition subsystem's PSO progress and completion events.
 */

#include "UMG/LimenLoadingScreenWidget.h"

#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Subsystems/LimenLevelTransitionSubsystem.h"


ULimenLoadingScreenWidget::ULimenLoadingScreenWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SetWidgetLevel(40);
	bIsShowing = false;
}

bool ULimenLoadingScreenWidget::IsShowing() const
{
	return GetVisibility() == GetDefaultVisibleState() && bIsShowing;
}

bool ULimenLoadingScreenWidget::IsHiding() const
{
	return GetVisibility() == GetDefaultHiddenState() || !bIsShowing;
}

void ULimenLoadingScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (GetGameInstance())
	{
		if (auto* LevelTransition = GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>())
		{
			LevelTransition->OnPSOProgressUpdated.RemoveAll(this);
			LevelTransition->OnLoadingCompleted.RemoveAll(this);
			LevelTransition->OnPSOProgressUpdated.AddUObject(this, &ThisClass::PSOBatchingUpdated);
			LevelTransition->OnLoadingCompleted.AddUObject(this, &ThisClass::LoadingCompleted);
		}
	}
}

void ULimenLoadingScreenWidget::NativeDestruct()
{
	Super::NativeDestruct();

	if (GetGameInstance())
	{
		if (auto* LevelTransition = GetGameInstance()->GetSubsystem<ULimenLevelTransitionSubsystem>())
		{
			LevelTransition->OnPSOProgressUpdated.RemoveAll(this);
			LevelTransition->OnLoadingCompleted.RemoveAll(this);
		}
	}
}

void ULimenLoadingScreenWidget::PSOBatchingUpdated(const int32 Total, const int32 Left)
{
}

void ULimenLoadingScreenWidget::LoadingCompleted()
{
}

void ULimenLoadingScreenWidget::ShowWidgetMethod()
{
	UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!ViewportClient) { return; }
	ViewportClient->AddViewportWidgetContent(TakeWidget(), GetWidgetLevel());
	SetVisibility(GetDefaultVisibleState());

	bIsShowing = true;
}

void ULimenLoadingScreenWidget::HideWidgetMethod()
{
	UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (ViewportClient) { ViewportClient->RemoveViewportWidgetContent(TakeWidget()); }
	SetVisibility(GetDefaultHiddenState());

	bIsShowing = false;
}
