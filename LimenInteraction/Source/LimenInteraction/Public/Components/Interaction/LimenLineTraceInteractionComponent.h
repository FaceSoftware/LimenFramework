// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "LimenInteractionComponent.h"
#include "LimenLineTraceInteractionComponent.generated.h"


struct FHitResult;

/** Finds interaction targets with a camera-aligned collision query. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENINTERACTION_API ULimenLineTraceInteractionComponent : public ULimenInteractionComponent
{
	GENERATED_BODY()

public:
	/** Creates a line-trace interaction component. */
	explicit ULimenLineTraceInteractionComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** Returns the collision channel used to query interaction targets. */
	ECollisionChannel GetTraceChannel() const;
	
protected:
	/** Collision channel tested by interaction traces. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TEnumAsByte<ECollisionChannel> InteractionCollisionChannel;
	/** Radius of the swept trace used to find interactables. */
	UPROPERTY(EditAnywhere, Category="Limen")
	float LineTraceRadius;

	/** Initializes collision query parameters for line-trace interaction. */
	virtual void SetupInteraction() override;
	/** Finds targets along the owner's view and updates the active interaction target. */
	virtual void UpdateInteraction(const float DeltaTime) override final;

private:
	/** Hits returned by the most recent interaction query. */
	TArray<FHitResult> InteractionResults;

	/** Query options reused by interaction traces. */
	FCollisionQueryParams QueryParams;

	/** Shared response filtering applied to interaction traces. */
	static FCollisionResponseParams CollisionResponseParams;
	/** Shared query configuration applied to interaction traces. */
	static FCollisionQueryParams CollisionQueryParams;
};
