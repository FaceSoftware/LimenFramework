// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Triggers/LimenNotificationTrigger.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "LimenTriggerRuntimeTestTypes.generated.h"

/** Player controller fixture that permits injection of a test HUD. */
UCLASS()
class ALimenTriggerRuntimeController : public APlayerController
{
	GENERATED_BODY()
public:
	/** Assigns the HUD used by trigger notification tests. */
	void SetTestHUD(AHUD* Hud) { MyHUD = Hud; }
};

/** Notification-trigger fixture that records overlap, hit, and notification events. */
UCLASS()
class ALimenTriggerRuntimeActor : public ALimenNotificationTrigger
{
	GENERATED_BODY()
public:
	/** Number of begin-overlap callbacks received. */
	int32 Begins = 0;
	/** Number of end-overlap callbacks received. */
	int32 Ends = 0;
	/** Number of hit callbacks received. */
	int32 Hits = 0;
	/** Number of notifications recorded. */
	int32 Notifications = 0;
	/** Records delivery of a notification for assertions. */
	UFUNCTION()
	void RecordNotification(const FNotificationParams& Params) { ++Notifications; }
protected:
	/** Counts and forwards begin-overlap events to the trigger implementation. */
	virtual void ComponentBeginOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
		int32 Index, bool bSweep, const FHitResult& Hit) override
	{
		++Begins;
		Super::ComponentBeginOverlap(Component, Other, OtherComp, Index, bSweep, Hit);
	}
	/** Counts end-overlap events for lifecycle assertions. */
	virtual void ComponentEndOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index) override { ++Ends; }
	/** Counts hit events for lifecycle assertions. */
	virtual void ComponentHit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp, FVector Impulse, const FHitResult& Hit) override { ++Hits; }
};