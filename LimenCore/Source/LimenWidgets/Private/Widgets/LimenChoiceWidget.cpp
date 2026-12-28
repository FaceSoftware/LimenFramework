// Copyright FaceSoftware. All Rights Reserved.


#include "Widgets/LimenChoiceWidget.h"


/** Forwards the supplied screen data to the choice UI. */
void ULimenChoiceWidget::SetChoicesData(const FGameplayChoiceScreenData& ChoiceData)
{
	ChoiceDataReceived(ChoiceData);
}
/** Broadcasts the selected choice data. */
void ULimenChoiceWidget::MakeChoice(const FGameplayChoiceData& ChoiceData)
{
	OnChoiceSelected.Broadcast(ChoiceData);
}
