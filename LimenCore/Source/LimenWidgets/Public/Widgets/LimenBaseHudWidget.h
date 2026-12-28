// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenWidget.h"
#include "LimenBaseHudWidget.generated.h"

/** Base HUD widget that tracks its bound player controller and pawn. */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENWIDGETS_API ULimenBaseHudWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** Initializes the HUD widget. */
	explicit ULimenBaseHudWidget(const FObjectInitializer& ObjectInitializer);

	/** Binds this HUD widget to a player controller and its pawn. */
	UFUNCTION(BlueprintCallable, Category="Limen|Menus|Player Controller")
	virtual void BindPlayerController(APlayerController* InPlayerController);

protected:
	/** Unbinds controller and pawn notifications when the widget is destroyed. */
	virtual void NativeDestruct() override;

	/** Blueprint event called after a player controller is bound. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Menus|Player Controller")
	void PlayerControllerBound(APlayerController* InPlayerController);
	virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) {}

	/** Blueprint event called when the bound pawn changes. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Events")
	void PawnBoundUpdated(APawn* NewPawn);
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) {}
	
	/** Returns the currently bound player controller, if still valid. */
	APlayerController* GetBoundPlayerController() const;

private:
	/** Weak reference to the player controller bound to this widget. */
	TWeakObjectPtr<APlayerController> BoundPlayerController;
	/** Weak reference to the currently possessed pawn. */
	TWeakObjectPtr<APawn> BoundPawn;

	/** Handles possession changes from the bound player controller. */
	UFUNCTION()
	void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
};
