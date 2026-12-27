// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenGameMenuWidget.h"
#include "LimenMenuWrapperWidget.generated.h"

/** Menu wrapper that waits for controller and pawn binding before initialization. */
UCLASS()
class LIMENWIDGETS_API ULimenMenuWrapperWidget : public ULimenGameMenuWidget
{
	GENERATED_BODY()

public:
	/** Creates the wrapper and initializes its setup tracking. */
	ULimenMenuWrapperWidget();

protected:
	/**
	 * @brief Closes this menu and sets the input to the game.
	 */
	UFUNCTION(BlueprintCallable)
	virtual void ReturnToGame();
	
	/** Called when the bound player controller is available. */
	virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) override;
	/** Called when the bound pawn is available or changes. */
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override;
	
	/** Blueprint event emitted when wrapper initialization is complete. */
	UFUNCTION(BlueprintNativeEvent)
	void OnWidgetInitialized();
	virtual void OnWidgetInitialized_Implementation() {}

private:
	/** Number of readiness checks completed during initialization. */
	uint8 NumChecks;

	/** Checks whether required initialization dependencies are ready. */
	void CheckInitialization_Internal();
};
