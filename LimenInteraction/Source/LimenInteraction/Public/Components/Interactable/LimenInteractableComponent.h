// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "LimenInteractableComponent.generated.h"


USTRUCT()
struct FInteractionParams
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AController> Controller;
	UPROPERTY()
	TObjectPtr<APawn> Pawn;
	UPROPERTY()
	bool bIsBeingInteracted = false;
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenInteractableComponent : public UBoxComponent
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FInteractableComponentDelegate, AController* /* InteractionController */, APawn* /* InteractionPawn */);
	
	FInteractableComponentDelegate OnInteract;
	FInteractableComponentDelegate OnInteractionStopped;
	FInteractableComponentDelegate OnHoverStart;
	FInteractableComponentDelegate OnHoverEnd;
	
	ULimenInteractableComponent();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void InitializeComponent() override;
	virtual void Activate(bool bReset) override;
	virtual void Deactivate() override;
	
	virtual void Interact(AController* InController, APawn* InPawn);
	virtual void StopInteraction(AController* InController, APawn* InPawn);
	virtual void NotifyHover(AController* Controller, APawn* Pawn);
	virtual void NotifyUnHover(AController* Controller, APawn* Pawn);

	virtual bool AllowPhysicsInteraction() const;
	virtual bool IsBeingInteracted() const;
	
	const FGuid& GetReplicatedGuid() const;
	
	bool UsedAsProxyInteractable() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interactable Area")
	bool bAllowPhysicsInteraction;
	/**
	 * @brief Useful if persistent items need to be inside a streamed level and to prevent them from being destroyed
	 * after unloading the level. This will make the ULimenInteractionComponent hide this actor,
	 * spawn a copy of it (in the persistent level) using the original as a template, and interact with the copy.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interactable Area")
	bool bUsedAsProxyInteractable;

private:
	UPROPERTY(Replicated)
	FGuid ReplicatedGuid;
	
	TOptional<FCollisionResponseContainer> CachedCollisionResponse;
	TOptional<ECollisionEnabled::Type> CachedCollisionEnabledType;
	bool bRestorePhysicsSimulation = false;

	UPROPERTY(ReplicatedUsing=OnRep_IsBeingInteracted)
	FInteractionParams InteractionParams;

	UFUNCTION()
	void OnRep_IsBeingInteracted();
};
