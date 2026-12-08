// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenTrigger.h"
#include "CppClasses/LimenNotification.h"
#include "LimenNotificationTrigger.generated.h"


UCLASS(Blueprintable)
/** Displays a notification to a player when their pawn enters the trigger. */
class LIMENTRIGGERS_API ALimenNotificationTrigger : public ALimenTrigger
{
	GENERATED_BODY()

public:
	/** Creates the notification trigger with a zero-second display duration. */
	ALimenNotificationTrigger();

protected:
	/** Queues this trigger's notification for the overlapping player's HUD. */
	virtual void ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;;

private:
	/** Notification parameters sent to the overlapping player's HUD. */
	UPROPERTY(EditAnywhere, Category="Limen|Notifications")
	FNotificationParams Notification;

};
