// Copyright Face Software. All Rights Reserved.


#include "Doors/LimenDoorBase.h"


/** Constructs the door in an undefined state, closed by default at BeginPlay. */
ALimenDoorBase::ALimenDoorBase(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	bStartOpen = false;
	DoorState = EDoorState::Undefined;
}

/** Applies the configured initial open or closed state. */
void ALimenDoorBase::BeginPlay()
{
	Super::BeginPlay();

	if (bStartOpen)
	{
		OpenDoorWithoutAnimation();
	}
	else
	{
		CloseDoorWithoutAnimation();
	}
}

/** Sets whether BeginPlay initializes the door open. */
void ALimenDoorBase::SetStartOpen(const bool bNewStartOpen)
{
	bStartOpen = bNewStartOpen;
}

/** Starts the opening animation unless the door is already opening or open. */
void ALimenDoorBase::OpenDoor(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
	if (DoorState == EDoorState::Open || DoorState == EDoorState::Opening)
	{
		return;
	}

	DoorOpenAnimation();
	DoorState = EDoorState::Opening;
	
	OnDoorStateChanged.Broadcast(DoorState);
}

/** Sets the door open immediately without starting its animation. */
void ALimenDoorBase::OpenDoorWithoutAnimation(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
	if (DoorState == EDoorState::Open)
	{
		return;
	}

	SetDoorOpenWithoutAnimation();
	DoorState = EDoorState::Open;
	
	OnDoorStateChanged.Broadcast(DoorState);
}

/** Starts the closing animation unless the door is already closing or closed. */
void ALimenDoorBase::CloseDoor(AController* InController, APawn* InPawn)
{
	if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		return;
	}
	
	DoorCloseAnimation();
	DoorState = EDoorState::Closing;
	
	OnDoorStateChanged.Broadcast(DoorState);
}

/** Sets the door closed immediately without starting its animation. */
void ALimenDoorBase::CloseDoorWithoutAnimation(AController* InController, APawn* InPawn)
{
	if (DoorState == EDoorState::Closed)
	{
		return;
	}
	
	SetDoorCloseWithoutAnimation();
	DoorState = EDoorState::Closed;
	
	OnDoorStateChanged.Broadcast(DoorState);
}

/** Returns whether the current state is fully open. */
bool ALimenDoorBase::IsOpen() const
{
	return DoorState == EDoorState::Open;
}

/** Returns the current door state. */
EDoorState ALimenDoorBase::GetDoorState() const
{
	return DoorState;
}

/** Toggles the door in response to an interaction. */
void ALimenDoorBase::Interact(AController* InController, APawn* InPawn)
{
	if (DoorState == EDoorState::Open || DoorState == EDoorState::Opening)
	{
		CloseDoor(InController, InPawn);
	}
	else if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		OpenDoor(InController, InPawn);
	}
}

/** Requests the opposite door state based on its current state. */
void ALimenDoorBase::ToggleOpenState()
{
	if (DoorState == EDoorState::Open || DoorState == EDoorState::Opening)
	{
		CloseDoor();
	}
	else if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		OpenDoor();
	}
}

/** Commits the completed animation state, updates navigation relevance, and notifies listeners. */
void ALimenDoorBase::NotifyAnimationFinished(const bool bIsOpenAnimation)
{
	DoorState = bIsOpenAnimation ? EDoorState::Open : EDoorState::Closed;
	
	TArray<UActorComponent*> PrimitiveComponents = GetComponentsByTag(UPrimitiveComponent::StaticClass(), DoorComponentTag);
	check(PrimitiveComponents.Num() <= 1);
	if (PrimitiveComponents.IsValidIndex(0))
	{
		PrimitiveComponents[0]->SetCanEverAffectNavigation(bIsOpenAnimation);
	}
	
	if (bIsOpenAnimation)
	{
	}
	else
	{
	}

	OnDoorStateChanged.Broadcast(DoorState);
}

/** Assigns the internal state without broadcasting a change event. */
void ALimenDoorBase::SetDoorState(const EDoorState NewState)
{
	DoorState = NewState;
}
