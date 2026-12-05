// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenWidget.h"
#include "LimenBaseHudWidget.generated.h"

/**
 * 
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENWIDGETS_API ULimenBaseHudWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	explicit ULimenBaseHudWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category="Limen|Menus|Player Controller")
	virtual void BindPlayerController(APlayerController* InPlayerController);

protected:
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintNativeEvent, Category="Limen|Menus|Player Controller")
	void PlayerControllerBound(APlayerController* InPlayerController);
	virtual void PlayerControllerBound_Implementation(APlayerController* InPlayerController) {}

	UFUNCTION(BlueprintNativeEvent, Category="Limen|Events")
	void PawnBoundUpdated(APawn* NewPawn);
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) {}
	
	APlayerController* GetBoundPlayerController() const;

private:
	TWeakObjectPtr<APlayerController> BoundPlayerController;
	TWeakObjectPtr<APawn> BoundPawn;

	UFUNCTION()
	void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
};
