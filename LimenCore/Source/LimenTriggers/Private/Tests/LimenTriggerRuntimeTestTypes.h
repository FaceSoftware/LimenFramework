// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Triggers/LimenNotificationTrigger.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "LimenTriggerRuntimeTestTypes.generated.h"

UCLASS()
class ALimenTriggerRuntimeController : public APlayerController
{
	GENERATED_BODY()
public:
	void SetTestHUD(AHUD* Hud) { MyHUD = Hud; }
};

UCLASS()
class ALimenTriggerRuntimeActor : public ALimenNotificationTrigger
{
	GENERATED_BODY()
public:
	int32 Begins = 0;
	int32 Ends = 0;
	int32 Hits = 0;
	int32 Notifications = 0;
	UFUNCTION()
	void RecordNotification(const FNotificationParams& Params) { ++Notifications; }
protected:
	virtual void ComponentBeginOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
		int32 Index, bool bSweep, const FHitResult& Hit) override
	{
		++Begins;
		Super::ComponentBeginOverlap(Component, Other, OtherComp, Index, bSweep, Hit);
	}
	virtual void ComponentEndOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index) override { ++Ends; }
	virtual void ComponentHit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp, FVector Impulse, const FHitResult& Hit) override { ++Hits; }
};