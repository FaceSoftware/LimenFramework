// Copyright Face Software. All Rights Reserved.


#include "UMG/LimenGenericModalWidget.h"


/** Initializes modal parameters from invariant strings. */
FModalParams::FModalParams(const FString& InTitle, const FString& InContent)
	: Title(FText::FromString(InTitle)), Content(FText::FromString(InContent))
{
}

/** Initializes modal parameters from localized text. */
FModalParams::FModalParams(const FText& InTitle, const FText& InContent)
	: Title(InTitle), Content(InContent)
{
}

/** Sets the default presentation level and visibility for modal widgets. */
ULimenGenericModalWidget::ULimenGenericModalWidget(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	SetWidgetLevel(20);
	SetDefaultVisibleState(ESlateVisibility::Visible);
	SetDefaultHiddenState(ESlateVisibility::Collapsed);
	SetVisibilityInternal(GetDefaultVisibleState());
}

/** Stores modal parameters and notifies the subclass content hook. */
void ULimenGenericModalWidget::SetParams(const FModalParams& InParams)
{
	ModalParams = InParams;
	ModalParamsUpdated(ModalParams);
}

/** Broadcasts the response emitted when the modal is dismissed. */
void ULimenGenericModalWidget::ModalDismissed(const bool bAccepted)
{
	OnModalResponseReceived.Broadcast(this, bAccepted);
}
