// Copyright Face Software. All Rights Reserved.

#pragma once

#include "UMG/LimenGenericModalWidget.h"
#include "LimenModalTestTypes.generated.h"

/** @brief Native modal test double recording parameter changes and async responses. */
UCLASS()
class ULimenTestNativeModal : public ULimenGenericModalWidget
{
	GENERATED_BODY()

public:
	/** @brief Emits a modal response through the production dismissal path. */
	void Respond(bool bAccepted) { ModalDismissed(bAccepted); }
	/** @brief Most recently received modal parameters. */
	FModalParams LastParams;
	/** @brief Number of parameter update callbacks received. */
	int32 ParamUpdates = 0;
	/** @brief Number of async action callbacks received. */
	int32 AsyncResponses = 0;

	/** @brief Records a confirmation result for async action assertions. */
	UFUNCTION()
	void ConfirmationReceived(ULimenGenericModalWidget* Modal) { ++AsyncResponses; }
	/** @brief Records a consent result for async action assertions. */
	UFUNCTION()
	void ConsentReceived(ULimenGenericModalWidget* Modal, bool bAccepted) { ++AsyncResponses; }

protected:
	/** @brief Saves the updated parameters and increments the callback count. */
	virtual void ModalParamsUpdated(const FModalParams& InParams) override
	{
		LastParams = InParams;
		++ParamUpdates;
	}
};