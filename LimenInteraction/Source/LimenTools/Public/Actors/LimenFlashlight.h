// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenTool.h"
#include "LimenFlashlight.generated.h"


class ULimenConeTraceComponent;
class USpotLightComponent;
class ALimenBattery;

/** A tool that illuminates its cone-traced area while active. */
UCLASS()
class LIMENTOOLS_API ALimenFlashlight : public ALimenTool
{
	GENERATED_BODY()

public:	
	/** Creates the spotlight and cone trace components. */
	ALimenFlashlight();
	/** Binds the cone collision event. */
	virtual void BeginPlay() override;
	/** Removes the cone collision event binding. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Updates the trace volume to match the spotlight. */
	virtual void Tick(float DeltaSeconds) override;

	/** Returns the cone trace component used to detect illuminated actors. */
	UFUNCTION(BlueprintCallable, Category="Limen|Flashlight")
	ULimenConeTraceComponent* GetConeTraceComponent() const;

protected:
	/** Spotlight component controlled by the tool's active state. */
	UPROPERTY(EditDefaultsOnly, BlueprintGetter="GetLight")
	TObjectPtr<USpotLightComponent> Light;

	/** Cone trace component that detects actors within the beam. */
	UPROPERTY(EditDefaultsOnly, BlueprintGetter="GetConeTraceComponent")
	TObjectPtr<ULimenConeTraceComponent> ConeTrace;
	
	/** Returns the flashlight's spotlight component. */
	UFUNCTION(BlueprintCallable)
	USpotLightComponent* GetLight() const;

	/** Shows the light and enables cone tracing. */
	virtual void ToolActivated() override;
	/** Hides the light and disables cone tracing. */
	virtual void ToolDeactivated() override;

	/** Blueprint notification when an actor enters or leaves the light cone. */
	UFUNCTION(BlueprintImplementableEvent)
	void OnActorLitUpdate(AActor* Actor, const bool bIsInside);
	
private:
};
