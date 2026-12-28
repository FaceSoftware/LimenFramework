// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/LimenMenuWidget.h"
#include "LimenGameMenuWidget.generated.h"


class ALimenBaseCharacter;

UCLASS(Abstract, Blueprintable)
class LIMENWIDGETS_API ULimenGameMenuWidget : public ULimenMenuWidget
{
	GENERATED_BODY()

public:
	/** Binds the menu to a player controller and tracks its possessed pawn. */
	virtual void BindPlayerController(APlayerController* InPlayerController) override;

protected:	
	/** Returns the pawn currently bound to this menu. */
	UFUNCTION(BlueprintCallable, Category="Limen|Game Menu")
	APawn* GetBoundPawn() const;

	/** Blueprint event called when the bound pawn changes. */
	UFUNCTION(BlueprintNativeEvent, Category="Limen|Events")
	void PawnBoundUpdated(APawn* NewPawn);
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) {}

private:
	/** Weak reference to the pawn currently bound to this menu. */
	TWeakObjectPtr<APawn> BoundPawn;
	/** Weak reference to the player controller bound to this menu. */
	TWeakObjectPtr<APlayerController> BoundPlayerController;
	
	/** Handles possession changes from the bound player controller. */
	UFUNCTION()
	void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
};
