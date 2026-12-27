// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenNotificationComponent.generated.h"


struct FNotificationParams;
class FLimenNotification;

/**
 * @brief Actor component that queues and displays gameplay notifications on a HUD.
 * Notifications are shown one at a time (up to MaxConsecutiveNotifications concurrently),
 * each for its own display duration, and can optionally be de-duplicated.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENNOTIFICATIONS_API ULimenNotificationComponent : public UActorComponent
{
	GENERATED_BODY()
	
	
public:
	/** @brief Delegate broadcast when a new notification begins displaying. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNewNotificationDelegate, const FNotificationParams&, NotificationParams);

	/** @brief Fired whenever a queued notification starts being displayed. */
	UPROPERTY(BlueprintAssignable)
	FNewNotificationDelegate OnNewNotification;

	/** @brief Constructor with default queue settings. */
	explicit ULimenNotificationComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Override that clears all pending/active notifications and their timers on end play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	/**
	 * @brief Adds a notification to the queue, displaying it immediately if capacity allows.
	 * @param InNotification The notification to queue.
	 */
	void QueueNotification(const TSharedRef<const FLimenNotification>& InNotification);

protected:
	/** @brief Resolves and caches the player controller from the owning HUD; logs a warning if none is found. */
	void TryAssignPlayerController();

private:
	/** @brief Fallback display time in seconds used when a notification has no custom duration. */
	UPROPERTY(EditDefaultsOnly, Category="Limen|Rules")
	float DefaultNotificationDisplayTime;
	/** @brief Whether to drop notifications that are already queued or active. */
	UPROPERTY(EditDefaultsOnly, Category="Limen|Rules")
	bool bIgnoreDuplicate;

	/** @brief Maximum number of notifications displayed concurrently. */
	UPROPERTY(EditDefaultsOnly, Category="Limen|Rules")
	int32 MaxConsecutiveNotifications;
	
	/** @brief Notifications waiting to be displayed, in FIFO order. */
	TArray<TSharedRef<const FLimenNotification>> PendingNotifications;
	/** @brief Currently displaying notifications mapped to their hide timers. */
	TMap<TSharedRef<const FLimenNotification>, FTimerHandle> ActiveNotifications;
	/** @brief True once EndPlay has run; further queueing is ignored. */
	bool bHasEndedPlay = false;
	
	/** @brief Cached player controller owning the HUD this component is attached to. */
	UPROPERTY()
	TObjectPtr<APlayerController> BoundPlayerController;

	/** @brief Pops the next pending notification, starts its display timer, and broadcasts OnNewNotification. */
	void DisplayNextNotification();
	/** @brief Timer callback that removes a finished notification from the active set and shows the next one. */
	void NotificationDisplayTimeReached(const TSharedRef<const FLimenNotification> Notification);
	
	/**
	 * @brief Checks whether a notification is already pending or active (by pointer identity).
	 * @param Test Notification to check for duplicates.
	 * @return True if an identical notification instance is already queued or displaying.
	 */
	bool IsNotificationDuplicate(const TSharedRef<const FLimenNotification>& Test);
};
