// Copyright Face Software. All Rights Reserved.


#include "Doors/LimenLockDoor.h"

#include "Components/LimenLock.h"
#include "Components/LimenNotificationComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "CppClasses/LimenNotification.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Keys/LimenKey.h"


/** Creates both locks and initializes handle tags and notification defaults. */
ALimenLockDoor::ALimenLockDoor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InsideLock = CreateDefaultSubobject<ULimenLock>(TEXT("InsideLock"));
	InsideLock->bAutoActivate = true;
	OutsideLock = CreateDefaultSubobject<ULimenLock>(TEXT("OutsideLock"));
	OutsideLock->bAutoActivate = true;
	
	DoorUnlockSuccessNotification.DisplayTime = 3.f;
	DoorUnlockSuccessNotification.NotificationTitle = FText::FromString(TEXT("Door"));
	DoorUnlockSuccessNotification.NotificationMessage = FText::FromString(TEXT("Door unlocked"));
	
	DoorUnlockFailedNotification.DisplayTime = 3.f;
	DoorUnlockFailedNotification.NotificationTitle = FText::FromString(TEXT("Door"));
	DoorUnlockFailedNotification.NotificationMessage = FText::FromString(TEXT("Door locked"));

	InsideHandleInteractionTag = TEXT("in");
	OutsideHandleInteractionTag = TEXT("out");
}

/** Discovers tagged handle interactions and binds their callbacks. */
void ALimenLockDoor::BeginPlay()
{
	Super::BeginPlay();

	for (ULimenInteractableComponent* Component : GetInteractableComponents())
	{
		if (Component->ComponentHasTag(InsideHandleInteractionTag))
		{
			InsideHandleInteraction = Component;
			InsideHandleInteraction->OnInteract.AddUObject(this, &ThisClass::InteractInsideHandle);
		}
		else if (Component->ComponentHasTag(OutsideHandleInteractionTag))
		{
			OutsideHandleInteraction = Component;
			OutsideHandleInteraction->OnInteract.AddUObject(this, &ThisClass::InteractOutsideHandle);
		}
	}
}

/** Starts opening the door, respecting the handle locks when restrictions are not ignored. */
void ALimenLockDoor::OpenDoor(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
	if (!bIgnoreRestrictions && IsAnyHandleLocked())
	{
		return;
	}

	Super::OpenDoor(InController, InPawn, bIgnoreRestrictions);
}

/** Opens the door immediately, respecting the handle locks when restrictions are not ignored. */
void ALimenLockDoor::OpenDoorWithoutAnimation(AController* InController, APawn* InPawn, const bool bIgnoreRestrictions)
{
	if (!bIgnoreRestrictions && IsAnyHandleLocked())
	{
		return;
	}

	Super::OpenDoorWithoutAnimation(InController, InPawn, bIgnoreRestrictions);
}

/** Returns the inside handle lock. */
ULimenLock* ALimenLockDoor::GetInsideLock() const
{
	return InsideLock.Get();
}

/** Returns the outside handle lock. */
ULimenLock* ALimenLockDoor::GetOutsideLock() const
{
	return OutsideLock.Get();
}

/** Returns whether either handle lock is engaged. */
bool ALimenLockDoor::IsAnyHandleLocked() const
{
	return InsideLock->IsLocked() || OutsideLock->IsLocked();
}

/** Intentionally ignores generic door interaction in favor of handle interactions. */
void ALimenLockDoor::Interact(AController* InController, APawn* InPawn)
{
}

/** Opens through the inside handle or attempts to unlock the door. */
void ALimenLockDoor::InteractInsideHandle(AController* InController, APawn* InPawn)
{
	if (!InsideLock->IsLocked())
	{
		Super::Interact(InController, InPawn);
	}

	if (IsAnyHandleLocked())
	{
		UnlockFromInside(InController, InPawn);
		OnDoorTryUnlock(InController, InPawn, !IsAnyHandleLocked());
	}
}

/** Opens through the outside handle or attempts to unlock the door. */
void ALimenLockDoor::InteractOutsideHandle(AController* InController, APawn* InPawn)
{
	if (!OutsideLock->IsLocked())
	{
		Super::Interact(InController, InPawn);
		return;
	}
	
	if (IsAnyHandleLocked())
	{
		UnlockFromOutside(InController, InPawn);
		OnDoorTryUnlock(InController, InPawn, !IsAnyHandleLocked());
	}
}

/** Presents no key by default; subclasses supply the player's key. */
ALimenKey* ALimenLockDoor::GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const
{
	return nullptr;
}

/** Queues a configured unlock result notification when a player HUD is available. */
void ALimenLockDoor::OnDoorTryUnlock(AController* InController, APawn* InPawn, const bool bSuccess)
{
	const APlayerController* PlayerController = Cast<APlayerController>(InController);
	if (PlayerController == nullptr)
	{
		return;
	}

	const AHUD* PlayerHud = PlayerController->GetHUD();
	if (PlayerHud == nullptr)
	{
		return;
	}

	ULimenNotificationComponent* NotificationComponent = PlayerHud->GetComponentByClass<ULimenNotificationComponent>();
	if (NotificationComponent == nullptr)
	{
		return;
	}

	FNotificationParams& Params = bSuccess ? DoorUnlockSuccessNotification : DoorUnlockFailedNotification;
	const TSharedRef<FLimenNotification> Notification = MakeShared<FLimenNotification>(Params);
	NotificationComponent->QueueNotification(Notification);
}

/** Unlocks applicable door locks using the supplied key and interaction context. */
void ALimenLockDoor::UnlockAllLocks(ALimenKey* Key, AController* InController, APawn* InPawn) const
{
	if (!IsValid(Key))
	{
		return;
	}

	const FName Keyword = Key->GetKeyword();
	if (InsideLock->IsLocked() && InsideLock->TryKeyword(Keyword))
	{
		InsideLock->ChangeLockedState(InController, InPawn, Keyword, false);
		OutsideLock->SetLockedState(false);
	}
	else if (OutsideLock->IsLocked() && OutsideLock->TryKeyword(Keyword))
	{
		OutsideLock->ChangeLockedState(InController, InPawn, Keyword, false);
		InsideLock->SetLockedState(false);
	}
}

/** Unlocks from inside using the key resolved for the inside lock, then releases the opposite lock. */
void ALimenLockDoor::UnlockFromInside(AController* InController, APawn* InPawn)
{
	ALimenKey* Key = GetKeyFromPlayer(InsideLock.Get(), InController, InPawn);
	if (IsValid(Key) && InsideLock->TryKeyword(Key->GetKeyword())
		&& InsideLock->ChangeLockedState(InController, InPawn, Key->GetKeyword(), false))
	{
		OutsideLock->SetLockedState(false);
	}
}

/** Unlocks from outside using the key resolved for the outside lock, then releases the opposite lock. */
void ALimenLockDoor::UnlockFromOutside(AController* InController, APawn* InPawn)
{
	ALimenKey* Key = GetKeyFromPlayer(OutsideLock.Get(), InController, InPawn);
	if (IsValid(Key) && OutsideLock->ChangeLockedState(InController, InPawn, Key->GetKeyword(), false))
	{
		InsideLock->SetLockedState(false);
	}
}
