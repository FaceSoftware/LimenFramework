// Copyright Face Software. All Rights Reserved.

#pragma once

#include "UMG/LimenGenericModalWidget.h"
#include "LimenModalTestTypes.generated.h"

UCLASS()
class ULimenTestNativeModal : public ULimenGenericModalWidget
{
	GENERATED_BODY()

public:
	void Respond(bool bAccepted) { ModalDismissed(bAccepted); }
	FModalParams LastParams;
	int32 ParamUpdates = 0;
	int32 AsyncResponses = 0;

	UFUNCTION()
	void ConfirmationReceived(ULimenGenericModalWidget* Modal) { ++AsyncResponses; }
	UFUNCTION()
	void ConsentReceived(ULimenGenericModalWidget* Modal, bool bAccepted) { ++AsyncResponses; }

protected:
	virtual void ModalParamsUpdated(const FModalParams& InParams) override
	{
		LastParams = InParams;
		++ParamUpdates;
	}
};