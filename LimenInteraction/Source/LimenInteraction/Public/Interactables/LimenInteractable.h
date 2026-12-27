// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayActor.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "LimenInteractable.generated.h"


class ULimenInteractableComponent;

/** Actor base class that exposes interaction events and save-game identity. */
UCLASS(BlueprintType, Blueprintable)
class LIMENINTERACTION_API ALimenInteractable : public ALimenGameplayActor, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/** Delegate broadcast for an interaction event involving a controller and pawn. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FInteractableDelegate, AController* /* Controller */, APawn* /* Pawn */);
	/** Broadcast when a controller and pawn begin hovering over this interactable. */
	FInteractableDelegate OnHoverStart;
	/** Broadcast when a controller and pawn stop hovering over this interactable. */
	FInteractableDelegate OnHoverEnd;
	/** Broadcast when a controller and pawn interact with this actor. */
	FInteractableDelegate OnInteract;
	/** Broadcast when a controller and pawn stop interacting with this actor. */
	FInteractableDelegate OnInteractionStopped;
	/** Constructs the interactable actor. */
	explicit ALimenInteractable(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Initializes interactable components after component creation. */
	virtual void PostInitializeComponents() override;

	/** Returns attached interactable components, optionally cast to a derived component type. */
	template<typename ComponentClass = ULimenInteractableComponent>
	TArray<ComponentClass*> GetInteractableComponents() const
	{
		TArray<ULimenInteractableComponent*> InteractableComponents;
		GetComponents<ULimenInteractableComponent>(InteractableComponents);
		if constexpr (std::is_same_v<ULimenInteractableComponent, ComponentClass>)
		{
			return InteractableComponents;
		}
		else
		{
			TArray<ComponentClass*> OutComponents;
			OutComponents.Reserve(InteractableComponents.Num());
			
			for (auto* InteractableComponent : InteractableComponents)
			{
				if (ComponentClass* Component = Cast<ComponentClass>(InteractableComponent))
				{
					OutComponents.Push(Component);
				}
			}
			return OutComponents;
		}
	}
	/** Returns all attached interactable components. */
	TArray<ULimenInteractableComponent*> GetInteractableComponents() const;

	/** Returns whether an interaction is currently being held. */
	bool IsBeingContinuouslyInteracted() const;
	/** Returns whether this interactable has ever been interacted with. */
	bool HasBeenInteracted() const;

	/** Returns whether this actor's state should be saved. */
	virtual bool ShouldSaveData() const override;
	/** Returns whether saved state should be loaded into this actor. */
	virtual bool ShouldLoadData() const override;
	/** Called immediately before this actor's data is saved. */
	virtual void PreDataSaved() override;
	/** Called immediately after this actor's data is saved. */
	virtual void PostDataSaved() override;
	/** Called immediately before saved data is loaded into this actor. */
	virtual void PreDataLoaded() override;
	/** Called immediately after saved data is loaded into this actor. */
	virtual void PostDataLoaded() override;
	/** Returns the stable identifier used to associate saved data with this actor. */
	virtual FName GetUniqueDeterministicId() const override;
	/** Sets the explicit unique name used to form this actor's deterministic identifier. */
	void SetUniqueName(const FName& NewUniqueName);
	
protected:
	/** Optional unique name used when generating the save identifier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interactable")
	FName UniqueName;

	/** Handles the start of a hover interaction; override to customize behavior. */
	virtual void HoverStart(AController* InController, APawn* InPawn);
	/** Handles the end of a hover interaction; override to customize behavior. */
	virtual void HoverEnd(AController* InController, APawn* InPawn);
	/** Handles an interaction; override to customize behavior. */
	virtual void Interact(AController* InController, APawn* InPawn);
	/** Handles the end of an interaction; override to customize behavior. */
	virtual void InteractionStopped(AController* InController, APawn* InPawn);
	
private:
	/** Whether this actor has previously received an interaction. */
	UPROPERTY(SaveGame)
	bool bWasInteracted;
	/** Whether an interaction is currently active. */
	bool bIsBeingContinuouslyInteracted;
	/** Internal handler that updates state and dispatches hover-start behavior. */
	void OnHoverStart_Internal(AController* InController, APawn* InPawn);
	/** Internal handler that dispatches hover-end behavior. */
	void OnHoverEnd_Internal(AController* InController, APawn* InPawn);
	/** Internal handler that updates state and dispatches interaction behavior. */
	void OnInteract_Internal(AController* InController, APawn* InPawn);
	/** Internal handler that updates state and dispatches interaction-stop behavior. */
	void OnInteractionStopped_Internal(AController* InController, APawn* InPawn);
};
