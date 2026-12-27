// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "LimenInputBindingsLocalPlayerSubsystem.generated.h"

struct FEnhancedActionKeyMapping;
class UInputMappingContext;
/** Applies player-controller and pawn mapping contexts for a local player. */
UCLASS()
class LIMENKEYBINDSETTINGS_API ULimenInputBindingsLocalPlayerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()
	
public:
	/** Initializes mapping-context priorities. */
	ULimenInputBindingsLocalPlayerSubsystem();
	/** Updates the mapping context associated with the changed player controller. */
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;
	
	/** Adds the current pawn's configured mapping context. */
	void AddPawnMappingContext();
	/** Removes the current pawn's configured mapping context. */
	void RemovePawnMappingContext();

protected:
	/** Priority assigned to pawn mapping contexts. */
	int32 PawnMappingContextPriority;
	/** Priority assigned to player-controller mapping contexts. */
	int32 PlayerControllerMappingContextPriority;

private:
	/** Controller previously associated with this local player. */
	TWeakObjectPtr<APlayerController> OldPlayerController;
	/** Controller currently associated with this local player. */
	TWeakObjectPtr<APlayerController> CurrentPlayerController;
	/** Pawn whose mapping context is currently applied. */
	TWeakObjectPtr<APawn> CurrentPawn;
	/** Controller mapping context that is currently applied. */
	TWeakObjectPtr<const UInputMappingContext> ControllerMappingContext;
	
	/** Applies controller mappings and subscribes to mapping updates. */
	void UpdateControllerBindings(APlayerController* PC);
	/** Requests a control-mapping rebuild after a binding changes. */
	void InputBindUpdated(const FEnhancedActionKeyMapping& ActionKeyMapping);

	/** Updates pawn mapping contexts after a pawn notification. */
	UFUNCTION()
	void NewPawnNotify(APawn* NewPawn);
	/** Handles possession changes and updates the active pawn context. */
	UFUNCTION()
	void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
};
