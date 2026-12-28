// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenFastScreenVisibilityChecker.generated.h"


class UCameraComponent;

/**
 * @brief Component that cheaply determines whether actors are visible on screen.
 * Projects actor bounding boxes into the view frustum (NDC-style plane tests) instead of tracing,
 * and can track visibility changes over time via OnVisibilityUpdated.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenFastScreenVisibilityChecker : public UActorComponent
{
	GENERATED_BODY()

public:	
	/** @brief Delegate broadcast when a tracked actor's visibility changes; carries the actor and its new state. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FVisibilityUpdate, AActor* /* Actor */, bool /* bIsVisible */);
	/** @brief Broadcast when a tracked actor becomes visible or stops being visible. */
	FVisibilityUpdate OnVisibilityUpdated;

	/** @brief Constructor forwarding to the base object initializer. */
	explicit ULimenFastScreenVisibilityChecker(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Re-evaluates visibility for all tracked actors each tick and broadcasts changes. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** @brief Stops tracking when the component is deactivated. */
	virtual void Deactivate() override;

	/**
	 * @brief Checks whether an actor is currently visible on screen.
	 * @param Actor Actor to test.
	 * @return True if the actor's bounding box is inside the view frustum, false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	bool IsVisible(AActor* Actor) const;
	/**
	 * @brief Starts tracking an actor's visibility, broadcasting OnVisibilityUpdated on changes.
	 * @param Actor Actor to track.
	 */
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	void StartTrackingActor(AActor* Actor);
	/**
	 * @brief Stops tracking an actor and removes its stored visibility state.
	 * @param Actor Actor to stop tracking.
	 */
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	void StopTrackingActor(AActor* Actor);
	/**
	 * @brief Sets the player controller whose camera is used for visibility tests.
	 * @param PC Controller providing the view; its pawn's camera component is resolved per check.
	 */
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	void SetPlayerController(APlayerController* PC);

protected:
	/**
	 * @brief Trace collision channel.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker")
	TEnumAsByte<ECollisionChannel> CollisionChannel;
	/**
	 * @brief Number of traces per 1 unit of the bounding box's projection into the view frustum.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker", meta=(ClampMin="0", ClampMax="1"))
	float TraceResolution;
	/**
	 * @brief Maximum number of traces per axis.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker", meta=(ClampMin="1"))
	int32 MaxTracesPerAxis;
	/**
	 * @brief Points above this threshold will be skipped for checks. Zero or negative means infinite.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker", meta=(ClampMin="0"))
	float MaxViewDistance;

#if WITH_EDITORONLY_DATA
	/** @brief Whether to draw the visibility traces in the editor viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker")
	bool bDebugTrace;
	
	/** @brief Whether to draw actor visibility state in the editor viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker")
	bool bDebugVisibility;
#endif
	
	/** @brief Only activates when a valid player controller with a camera is available. */
	virtual bool ShouldActivate() const override;
	
private:
	/** @brief Snapshot of the camera used for frustum tests: position, basis vectors, FOV tangents, and frustum plane normals. */
	struct FCameraView
	{
		/** @brief Camera world location. */
		FVector Location = FVector::ZeroVector;
		/** @brief Camera forward direction. */
		FVector Forward = FVector::ForwardVector;
		/** @brief Camera right direction. */
		FVector Right = FVector::RightVector;
		/** @brief Camera up direction. */
		FVector Up = FVector::UpVector;
		/** @brief Tangent of half the horizontal field of view. */
		float TanHalfHorizontalFOV = 1.f;
		/** @brief Tangent of half the vertical field of view. */
		float TanHalfVerticalFOV = 1.f;
		/** @brief Outward normals of the five frustum planes (near plane excluded). */
		FVector FrustumNormals[5];

		/**
		 * @brief Conservative box-vs-frustum overlap test using the separating axis theorem.
		 * Projects the box's extent onto each frustum plane normal; the box is considered inside
		 * only if it is not fully outside any single plane.
		 * @param Box Axis-aligned bounding box to test.
		 * @return True if the box may be inside the frustum, false if it is definitely outside.
		 */
		bool IsBoxInFrustum(const FBox& Box) const
		{
			const FVector ToCenter = Box.GetCenter() - Location;
			const FVector Extent = Box.GetExtent();

			for (const FVector& Normal : FrustumNormals)
			{
				const float ProjectedRadius =
					FMath::Abs(Normal.X) * Extent.X +
					FMath::Abs(Normal.Y) * Extent.Y +
					FMath::Abs(Normal.Z) * Extent.Z;

				if (FVector::DotProduct(Normal, ToCenter) + ProjectedRadius < 0.f)
				{
					return false;
				}
			}

			return true;
		}
	};
	
	/** @brief Tracked actors mapped to their last known visibility state. */
	TMap<TWeakObjectPtr<AActor>, bool> ActorData;
	/** @brief Controller whose camera drives the frustum tests. */
	TWeakObjectPtr<APlayerController> PlayerController;
	
	/**
	 * @brief Builds a camera view snapshot from the owning player controller's camera.
	 * @return The resolved camera view, or an empty optional if no valid camera was found.
	 */
	TOptional<FCameraView> ResolveCameraView() const;
};
