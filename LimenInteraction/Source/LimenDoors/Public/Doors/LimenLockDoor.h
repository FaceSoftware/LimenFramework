// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenDoorBase.h"
#include "CppClasses/LimenNotification.h"
#include "LimenLockDoor.generated.h"


class ULimenLock;

/** Door with independently configured inside and outside locks and handles. */
UCLASS(Abstract)
class LIMENDOORS_API ALimenLockDoor : public ALimenDoorBase
{
	GENERATED_BODY()

public:
	/** Creates both lock components and assigns default handle tags and notifications. */
	explicit ALimenLockDoor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Finds tagged handle interactions and binds their callbacks. */
	virtual void BeginPlay() override;

	/** Starts opening the door unless restrictions apply and either handle is locked. */
	virtual void OpenDoor(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;
	/** Opens the door immediately unless restrictions apply and either handle is locked. */
	virtual void OpenDoorWithoutAnimation(AController* InController = nullptr, APawn* InPawn = nullptr, const bool bIgnoreRestrictions = true) override;

	/** Returns the lock operated from inside. */
	ULimenLock* GetInsideLock() const;
	/** Returns the lock operated from outside. */
	ULimenLock* GetOutsideLock() const;

	/** Returns whether either handle's lock currently prevents entry. */
	UFUNCTION(BlueprintCallable)
	bool IsAnyHandleLocked() const;

protected:
	UPROPERTY(EditAnywhere, Category="Limen|Notifications")
	FNotificationParams DoorUnlockFailedNotification; ///< Notification queued when an unlock attempt leaves a lock engaged.
	UPROPERTY(EditAnywhere, Category="Limen|Notifications")
	FNotificationParams DoorUnlockSuccessNotification; ///< Notification queued after all locks are released.
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<ULimenLock> InsideLock; ///< Lock associated with the inside handle.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<ULimenLock> OutsideLock; ///< Lock associated with the outside handle.

	TWeakObjectPtr<ULimenInteractableComponent> InsideHandleInteraction; ///< Discovered inside-handle interaction component.
	TWeakObjectPtr<ULimenInteractableComponent> OutsideHandleInteraction; ///< Discovered outside-handle interaction component.

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Limen|Config")
	FName InsideHandleInteractionTag; ///< Tag used to find the inside-handle interaction component.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Limen|Config")
	FName OutsideHandleInteractionTag; ///< Tag used to find the outside-handle interaction component.

	/** Disables generic door interaction; use the tagged handles instead. */
	virtual void Interact(AController* InController, APawn* InPawn) override;
	/** Handles interaction with the inside handle and attempts to unlock if needed. */
	virtual void InteractInsideHandle(AController* InController, APawn* InPawn);
	/** Handles interaction with the outside handle and attempts to unlock if needed. */
	virtual void InteractOutsideHandle(AController* InController, APawn* InPawn);

	/** Resolves the key the player presents for the specified lock. */
	virtual ALimenKey* GetKeyFromPlayer(ULimenLock* LockContext, AController* InController, APawn* InPawn) const;
	/** Queues the configured success or failure notification for a player controller. */
	virtual void OnDoorTryUnlock(AController* InController, APawn* InPawn, bool bSuccess);

	/** Releases the door's locks using the supplied key and interaction context. */
	void UnlockAllLocks(ALimenKey* Key, AController* InController, APawn* InPawn) const;

private:
	void UnlockFromInside(AController* InController, APawn* InPawn);
	void UnlockFromOutside(AController* InController, APawn* InPawn);
};
