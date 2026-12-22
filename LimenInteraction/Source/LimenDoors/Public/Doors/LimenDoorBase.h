// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interactables/LimenInteractable.h"
#include "LimenDoorBase.generated.h"


class ULimenLock;
class ALimenKey;

UENUM(BlueprintType)
enum class ELimenDoorState : uint8
{
	Undefined UMETA(Hidden), ///< The door has not yet been initialized to an open or closed state.
	Open, ///< The door is fully open.
	Closed, ///< The door is fully closed.
	Opening, ///< The door's open animation is in progress.
	OpenFailed, ///< The door's "open failed" animation is in progress.
	Closing, ///< The door's close animation is in progress.
	CloseFailed, ///< The door's "close failed" animation is in progress.
	MAX UMETA(Hidden), ///< Max enumerator index
};

/** Base interactable door with animation-driven or immediate state changes. */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENDOORS_API ALimenDoorBase : public ALimenInteractable
{
	GENERATED_BODY()

public:
	/** Broadcast when the door enters a new state. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FOpenStateChangedDelegate, ELimenDoorState /* DoorState */);
	
	FOpenStateChangedDelegate OnDoorStateChanged; ///< Notifies listeners whenever the door state changes.
	
	/** Creates a door and initializes it to the undefined state. */
	explicit ALimenDoorBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Initializes the door to its configured start state. */
	virtual void BeginPlay() override;

	/** Sets whether the door is initialized open when play begins. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	void SetStartOpen(const bool bNewStartOpen);
	
	/** Starts opening the door and optionally bypasses derived restrictions. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	virtual void OpenDoor(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true);
	/** Opens the door immediately without invoking its animation event. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	virtual void OpenDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true);

	/** Starts closing the door. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	virtual void CloseDoor(AController* InController = nullptr, APawn* InPawn = nullptr);
	/** Closes the door immediately without invoking its animation event. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	virtual void CloseDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr);
	
	/** Returns whether the door has reached the open state. */
	UFUNCTION(BlueprintCallable, Category="Limen|Doors")
	bool IsOpen() const;

	/** Returns the current transitional or settled door state. */
	ELimenDoorState GetDoorState() const;

protected:
	UPROPERTY(EditAnywhere, Category="Limen|Config")
	bool bStartOpen; ///< Whether BeginPlay initializes the door open.
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	FName DoorComponentTag; ///< Tag used to find the primitive whose navigation effect follows door state.
	
	/** Toggles between open and closed in response to interaction. */
	virtual void Interact(AController* InController, APawn* InPawn) override;

	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Doors")
	void DoorOpenAnimation(); ///< Blueprint event invoked to play the opening animation.
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Doors")
	void DoorCloseAnimation(); ///< Blueprint event invoked to play the closing animation.

	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Limen|Doors")
	void SetDoorOpenWithoutAnimation(); ///< Blueprint event that applies the open pose immediately.
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category="Limen|Doors")
	void SetDoorCloseWithoutAnimation(); ///< Blueprint event that applies the closed pose immediately.

	/** Toggles the door based on its current settled or transitional state. */
	void ToggleOpenState();

	/** Completes an animation and commits the corresponding settled state. */
	UFUNCTION(BlueprintCallable)
	void NotifyAnimationFinished(const bool bIsOpenAnimation);

	/** Assigns the internal state without broadcasting a state-change event. */
	void SetDoorState(const ELimenDoorState NewState);
	
private:
	ELimenDoorState DoorState; ///< Current door state, including active transitions.
};
