// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenFastScreenVisibilityChecker.generated.h"


class UCameraComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenFastScreenVisibilityChecker : public UActorComponent
{
	GENERATED_BODY()

public:	
	DECLARE_MULTICAST_DELEGATE_TwoParams(FVisibilityUpdate, AActor* /* Actor */, bool /* bIsVisible */);
	FVisibilityUpdate OnVisibilityUpdated;

	explicit ULimenFastScreenVisibilityChecker(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void Deactivate() override;

	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	bool IsVisible(AActor* Actor) const;
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	void StartTrackingActor(AActor* Actor);
	UFUNCTION(BlueprintCallable, Category="Screen Visibility Checker")
	void StopTrackingActor(AActor* Actor);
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
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker", meta=(ClampMin="0", ClampMax="1"))
	int32 MaxTracesPerAxis;
	/**
	 * @brief Points above this threshold will be skipped for checks. Zero or negative means infinite.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker", meta=(ClampMin="0"))
	float MaxViewDistance;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker")
	bool bDebugTrace;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Screen Visibility Checker")
	bool bDebugVisibility;
#endif
	
	virtual bool ShouldActivate() const override;
	
private:
	struct FCameraView
	{
		FVector Location = FVector::ZeroVector;
		FVector Forward = FVector::ForwardVector;
		FVector Right = FVector::RightVector;
		FVector Up = FVector::UpVector;
		float TanHalfHorizontalFOV = 1.f;
		float TanHalfVerticalFOV = 1.f;
		FVector FrustumNormals[5];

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
	
	TMap<TWeakObjectPtr<AActor>, bool> ActorData;
	TWeakObjectPtr<APlayerController> PlayerController;
	
	TOptional<FCameraView> ResolveCameraView() const;
};
