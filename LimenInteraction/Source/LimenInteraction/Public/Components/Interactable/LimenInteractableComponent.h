// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "LimenInteractableComponent.generated.h"

/** Controller, pawn, and active-state data replicated for an interaction. */
USTRUCT()
struct FInteractionParams
{
	GENERATED_BODY()

	/** Controller participating in the interaction. */
	UPROPERTY()
	TObjectPtr<AController> Controller;
	/** Pawn participating in the interaction. */
	UPROPERTY()
	TObjectPtr<APawn> Pawn;
	/** Whether this component is currently being interacted with. */
	UPROPERTY()
	bool bIsBeingInteracted = false;
};

/** Collision volume that exposes an actor as an interaction target. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenInteractableComponent : public UBoxComponent
{
	GENERATED_BODY()

	/** Clears the proxy flag on the clones it spawns. */
	friend class ULimenInteractionComponent;

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FInteractableComponentDelegate, AController* /* InteractionController */, APawn* /* InteractionPawn */);
	/** Broadcast when an interaction starts. */
	FInteractableComponentDelegate OnInteract;
	/** Broadcast when an interaction ends. */
	FInteractableComponentDelegate OnInteractionStopped;
	/** Broadcast when an interaction user begins hovering this target. */
	FInteractableComponentDelegate OnHoverStart;
	/** Broadcast when an interaction user stops hovering this target. */
	FInteractableComponentDelegate OnHoverEnd;
	
	/** Creates an interactable collision component. */
	ULimenInteractableComponent();
	/** Registers replicated interaction state. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Initializes component state. */
	virtual void InitializeComponent() override;
	/** Activates interaction behavior. */
	virtual void Activate(bool bReset) override;
	/** Deactivates interaction behavior. */
	virtual void Deactivate() override;
	
	/** Starts interaction for the supplied controller and pawn. */
	virtual void Interact(AController* InController, APawn* InPawn);
	/** Stops interaction for the supplied controller and pawn. */
	virtual void StopInteraction(AController* InController, APawn* InPawn);
	/** Notifies this target that the supplied user has begun hovering. */
	virtual void NotifyHover(AController* Controller, APawn* Pawn);
	/** Notifies this target that the supplied user has stopped hovering. */
	virtual void NotifyUnHover(AController* Controller, APawn* Pawn);

	/** Returns whether physics-based interaction is permitted. */
	virtual bool AllowPhysicsInteraction() const;
	/** Returns whether an interaction is currently active. */
	virtual bool IsBeingInteracted() const;
	
	/** Returns the stable identifier used to resolve this component after replication. */
	const FGuid& GetReplicatedGuid() const;
	
	/** Returns whether this target is represented by a proxy in the persistent level. */
	bool UsedAsProxyInteractable() const;

protected:
	/** Whether physics interaction is allowed for this target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interactable Area")
	bool bAllowPhysicsInteraction;
	/** Keeps an interactable available when its streamed level unloads by interacting with a persistent-level proxy. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interactable Area")
	bool bUsedAsProxyInteractable;

private:
	/** Identifier replicated for locating this component on remote clients. */
	UPROPERTY(Replicated)
	FGuid ReplicatedGuid;
	
	/** Original collision responses cached while physics interaction modifies them. */
	TOptional<FCollisionResponseContainer> CachedCollisionResponse;
	/** Original collision-enabled mode cached while physics interaction modifies it. */
	TOptional<ECollisionEnabled::Type> CachedCollisionEnabledType;
	/** Whether physics simulation should be restored after interaction. */
	bool bRestorePhysicsSimulation = false;

	/** Replicated controller, pawn, and active-interaction state. */
	UPROPERTY(ReplicatedUsing=OnRep_IsBeingInteracted)
	FInteractionParams InteractionParams;

	/** Applies replicated interaction state on clients. */
	UFUNCTION()
	void OnRep_IsBeingInteracted();
};
