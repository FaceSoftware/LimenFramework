// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "LimenInteractionComponent.generated.h"


class ULimenInteractableComponent;
class AController;
class ALimenInteractable;

/** Controller and pawn associated with a replicated interaction. */
USTRUCT()
struct FRepInteractionParams
{
	GENERATED_BODY()

	/** Constructs empty interaction parameters. */
	FRepInteractionParams() = default;
	/** Constructs parameters from a controller and its current pawn. */
	explicit FRepInteractionParams(AController* InController) : Controller(InController), Pawn(InController ? InController->GetPawn() : nullptr) {}
	/** Constructs parameters from a pawn and its current controller. */
	explicit FRepInteractionParams(APawn* InPawn) : Controller(InPawn ? InPawn->GetController() : nullptr), Pawn(InPawn) {}
	/** Constructs parameters from an explicit controller and pawn pair. */
	FRepInteractionParams(AController* InController, APawn* InPawn) : Controller(InController), Pawn(InPawn) {}

	/** Controller that initiated or owns the interaction. */
	UPROPERTY()
	TObjectPtr<AController> Controller;
	/** Pawn associated with the interaction. */
	UPROPERTY()
	TObjectPtr<APawn> Pawn;
};

/** Replicated target identity used to synchronize an interaction. */
USTRUCT()
struct FRepInteractionUpdateData
{
	GENERATED_BODY()

	/** Constructs empty update data. */
	FRepInteractionUpdateData() = default;
	
	/** Actor containing the interactable component. */
	UPROPERTY()
	TObjectPtr<AActor> InteractableActor;
	/** Identifier used to resolve the target interactable component. */
	UPROPERTY()
	FGuid ReplicatedGuid;
};

/**
 * @brief Abstract class that provides interaction logic for actors and components.
 *
 * ULimenInteractionComponent serves as a base class for defining interaction mechanics,
 * including hover and interact events, as well as interaction-specific logic such as handling line of sight
 * and interaction ranges.
 */
UCLASS(Abstract)
class LIMENINTERACTION_API ULimenInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE_TwoParams(FInteractableHover, AActor* /* InteractableActor */, ULimenInteractableComponent* /* Interactable */);
	/**
	 * @brief Delegate event triggered when an interactable component enters or exits hover state.
	 *
	 * This event, bound via Blueprint or C++, is broadcast when the interaction system detects
	 * that a hover event has occurred.
	 * This includes scenarios when an interactable component
	 * begins or ends hovering, enabling custom logic to be executed at these points.
	 *
	 * The event passes information about the involved interactable, providing hooks for initiating
	 * or ceasing hover-based interactions, such as highlighting UI elements or playing sound effects.
	 */
	FInteractableHover OnInteractableHover;
	/**
	 * @brief Delegate event triggered when an interaction occurs.
	 *
	 * The OnInteract event is fired whenever an interaction is successfully performed with an interactable object
	 * or component.
	 * This delegate can be used to define custom logic in both C++ and Blueprint when a player
	 * or system interacts with a valid target.
	 *
	 * Useful for triggering gameplay events, UI updates, or audiovisual feedback based on interaction actions.
	 *
	 * The event passes relevant information, including the owner actor of the interactable and the associated
	 * interactable component interface.
	 */
	FInteractableHover OnInteract;

	/**
	 * @brief Determines if the specified actor is interactable.
	 *
	 * This method checks if the provided actor contains any interactable component,
	 * indicating that the actor is capable of interaction.
	 *
	 * @param InActor Pointer to the actor being checked for interactability.
	 * @return true if the actor contains an interactable component, false otherwise.
	 */
	static bool IsInteractableActor(const AActor* InActor);

	/** Creates the interaction component with the supplied object initializer. */
	explicit ULimenInteractionComponent(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Registers properties replicated by this component. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Initializes interaction-specific component state after creation. */
	virtual void OnComponentCreated() override;
	/** Initializes interaction behavior when play begins. */
	virtual void BeginPlay() override;
	/** Stops interaction behavior when the component leaves play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Updates the interaction implementation each component tick. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Sets the controller and pawn used for interaction requests. */
	void SetupInteractionParams(AController* Controller, APawn* Pawn);
	/**
	 * @brief Retrieves the interaction range for this component.
	 *
	 * This method returns the distance at which this component can interact with other objects.
	 *
	 * @return The interaction range as a floating-point value.
	 */
	FORCEINLINE float GetInteractionRange() const;
	/** Sets the maximum distance used to find interactable targets. */
	FORCEINLINE void SetInteractionRange(const float NewValue);
	/**
	 * @brief Reports whether editor debug visualization is enabled.
	 * @return True when interaction debug mode is enabled.
	 */
	FORCEINLINE bool DebugMode() const;

	/**
	 * @brief Virtual function to restart interaction logic.
	 *
	 * This function enforces derived classes to implement their own handling of restarting the interaction process.
	 * It acts as an entry point to reset or reinitialize interaction-related states or behaviors,
	 * ensuring consistency across custom implementations.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction")
	virtual void RestartInteraction();

	/**
	 * @brief Initiates the interaction logic with the current interactable object.
	 *
	 * This method verifies the interaction state and triggers the interaction process if applicable.
	 * It notifies the interactable interface and broadcasts relevant interaction events.
	 *
	 */
	virtual void Interact();
	/**
	 * @brief Attempts to perform an interaction with a specific interactable actor.
	 *
	 * This method checks if the specified actor has a valid interactable component.
	 * If a valid interactable component is found, it triggers the OnInteract delegate event,
	 * passing relevant interaction information.
	 * The interaction logic can be customized by overriding or extending this method in derived classes.
	 *
	 * @param SpecificInteractable The specific actor being targeted for interaction.
	 * @return True if the interaction was successfully performed, otherwise false.
	 */
	virtual bool Interact(const AActor* SpecificInteractable);
	/**
	 * @brief Attempts to perform an interaction with a specified interactable component.
	 *
	 * Executes an interaction with the provided SpecificInteractableComponent.
	 * This method triggers the OnInteract delegate upon successful interaction
	 * and returns a boolean status based on the result.
	 *
	 * @param SpecificInteractableComponent The specific component to interact with.
	 * @return true if the interaction is successful, false otherwise (e.g.,
	 * if the component does not implement the required interface).
	 */
	virtual bool Interact(ULimenInteractableComponent* SpecificInteractableComponent);

	/**
	 * @brief Stops the current interaction process by notifying the interactable component and updating interaction states.
	 *
	 * This method terminates an active interaction session initiated by the specified controller and pawn.
	 * It ensures that the stop logic is executed for the previous interactable component, if applicable,
	 * and resets the interaction state of the component.
	 *
	 */
	virtual void StopInteraction();

	/** Returns the controller associated with the current interaction parameters. */
	AController* GetInteractionController() const;
	/** Returns the pawn associated with the current interaction parameters. */
	APawn* GetInteractionPawn() const;
	/** Returns the interactable component currently targeted by this component. */
	FORCEINLINE ULimenInteractableComponent* GetCurrentInteractableComponent() const;

protected:
#if WITH_EDITORONLY_DATA

	/**
	 * @brief Toggles debug mode for interaction-related components.
	 *
	 * When enabled, bDebugMode activates additional debugging tools or visualizations
	 * to assist developers in diagnosing and testing interaction logic.
	 * This can include features such as displaying interaction ranges, visibility checks, and other
	 * diagnostics specific to the interaction system under the "Limen" category.
	 */
	UPROPERTY(EditAnywhere, Category="Interaction Component")
	bool bDebugMode;

#endif

	/**
	 * @brief Defines the maximum range within which interactions can occur.
	 *
	 * The InteractionRange determines the effective distance from which the actor or component
	 * can detect and interact with interactable objects.
	 * It allows customization for different gameplay interaction scenarios, ensuring appropriate proximity thresholds.
	 */
	UPROPERTY(EditAnywhere, Category="Interaction Component", meta=(ClampMin=0))
	float InteractionRange;

	/**
	 * @brief Retrieves the view point start and end vectors for the component's owning actor.
	 *
	 * This method calculates the starting and ending points of the line of sight based on the view point
	 * of the owner actor's controller, typically used for interaction logic.
	 * If the owner is not a pawn or does not have a valid controller, the method will fail.
	 *
	 * @param Start Output parameter to store the starting point of the line of sight.
	 * @param End Output parameter to store the ending point of the line of sight.
	 * @return True if the line-of-sight vectors were successfully computed, false otherwise.
	 */
	bool GetOwnerViewPoint(FVector& Start, FVector& End) const;

	/**
	 * @brief Pure virtual function responsible for initializing interaction mechanics.
	 *
	 * This function must be implemented by derived classes to define the specific setup logic
	 * required for enabling interactions.
	 * It ensures the proper configuration of interaction-related
	 * features such as input bindings, event listeners, or other mechanics necessary for interaction.
	 */
	virtual void SetupInteraction();
	/**
	 * @brief Updates interaction logic for the deriving class.
	 *
	 * This function is intended to be overridden by child classes
	 * to define the specific interaction update behavior executed every frame.
	 * It processes interaction-related updates, optionally dependent on DeltaTime.
	 *
	 * @param DeltaTime The time elapsed since the last frame, used for frame-dependent calculations.
	 */
	virtual void UpdateInteraction(const float DeltaTime) PURE_VIRTUAL(ULimenInteractionComponent::UpdateInteraction, );

	/** Sets the component currently targeted for interaction. */
	void SetCurrentInteractable(ULimenInteractableComponent* InComponent);

	/** Handles local interaction-start notification for an interactable. */
	virtual void Interacted(ULimenInteractableComponent* Component);
	/** Handles local interaction-stop notification for an interactable. */
	virtual void InteractionStopped(ULimenInteractableComponent* Component);

private:
	/** Most recently detected interactable target. */
	TWeakObjectPtr<ULimenInteractableComponent> CurrentInteractable;
	/** Target retained for transition and stop notifications. */
	TWeakObjectPtr<ULimenInteractableComponent> PreviousInteractable;
	/** Target participating in the active interaction. */
	TWeakObjectPtr<ULimenInteractableComponent> ActiveInteractable;

	/** Whether an interaction is currently active. */
	bool bIsInteracting;

	/** Controller and pawn replicated with interaction state. */
	UPROPERTY(Replicated)
	FRepInteractionParams InteractionParams;
	/** Replicated target actor and interactable identifier. */
	UPROPERTY(ReplicatedUsing=OnRep_InteractionUpdateData)
	FRepInteractionUpdateData InteractionUpdateData;
	
	/** Server endpoint for beginning an interaction. */
	UFUNCTION(Server, Reliable)
	void Server_Interact();
	/** Server endpoint for stopping an interaction. */
	UFUNCTION(Server, Reliable)
	void Server_StopInteract();

	/** Propagates an interaction start to clients. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_Interact(ULimenInteractableComponent* Component);
	/** Propagates an interaction stop to clients. */
	UFUNCTION(NetMulticast, Reliable)
	void Multicast_StopInteract(ULimenInteractableComponent* Component);
	
	/** Resolves and applies updated replicated interaction target data. */
	UFUNCTION()
	void OnRep_InteractionUpdateData();

	/** Performs the internal interaction-start flow. */
	void InteractInternal();
	/** Performs the internal interaction-stop flow. */
	void StopInteractInternal();
};
