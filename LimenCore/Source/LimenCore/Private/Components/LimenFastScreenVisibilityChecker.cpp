// Copyright © FaceSoftware. All rights reserved.

/**
 * @file
 * Screen visibility checks implemented as cheap frustum tests (SAT box-vs-plane overlap) followed by
 * optional NDC-sampled line traces across the actor's projected silhouette to confirm occlusion.
 */

#include "Components/LimenFastScreenVisibilityChecker.h"

#include "BlueprintLibraries/LimenCoreStatics.h"


ULimenFastScreenVisibilityChecker::ULimenFastScreenVisibilityChecker(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.f;
    bAutoActivate = true;
#if WITH_EDITOR
	bDebugTrace = false;
#endif
	CollisionChannel = ECC_Visibility;
    MaxViewDistance = 0.f;
    TraceResolution = 0.05f;
	MaxTracesPerAxis = 16.f;
}

void ULimenFastScreenVisibilityChecker::TickComponent(float DeltaTime, enum ELevelTick TickType,
                                                      FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!World) { return; }

	if (const TOptional<FCameraView> ResolvedView = ResolveCameraView(); ResolvedView.IsSet())
	{
		/** @brief Actor and visibility result queued for the post-update notification pass. */
		struct FData
		{
			/** Actor whose visibility was evaluated. */
			AActor* Actor;
			/** Visibility result to report for the actor. */
			bool bVisible;
		};

		TArray<FData, TInlineAllocator<16>> Notifies;

		const FCameraView& View = ResolvedView.GetValue();
		const float MaxDistSq = (MaxViewDistance > 0.f) ? FMath::Square(MaxViewDistance) : 0.f;

		FCollisionQueryParams BaseTraceParams(SCENE_QUERY_STAT(LimenScreenVisibility), false, GetOwner());
		BaseTraceParams.bIgnoreBlocks = false;
		BaseTraceParams.bIgnoreTouches = false;
		BaseTraceParams.bTraceComplex = true;
		BaseTraceParams.MobilityType = EQueryMobilityType::Any;
		if (PlayerController.IsValid() && PlayerController->GetPawn())
		{
			BaseTraceParams.AddIgnoredActor(PlayerController->GetPawn());
		}

		for (auto& [Actor, bVisible] : ActorData)
		{
			AActor* ActorRawPtr = Actor.Get();
			if (!ActorRawPtr) { continue; }

			const FBox ActorBounds = ActorRawPtr->GetComponentsBoundingBox();
			if (!ActorBounds.IsValid) { continue; }

			const bool bPreviousVisibility = bVisible;
			const bool bCurrentVisibility = [&]() -> bool
			{
				if (MaxDistSq > 0.f && ActorBounds.ComputeSquaredDistanceToPoint(View.Location) > MaxDistSq)
				{
					return false;
				}

				if (!View.IsBoxInFrustum(ActorBounds))
				{
					return false;
				}

				if (TraceResolution <= 0.f)
				{
					return true;
				}

				// Project the 8 corners of ActorBounds into NDC [-1, 1]
				const FVector Min = ActorBounds.Min;
				const FVector Max = ActorBounds.Max;
				const FVector Corners[8] = {
					{Min.X, Min.Y, Min.Z}, {Max.X, Min.Y, Min.Z},
					{Min.X, Max.Y, Min.Z}, {Max.X, Max.Y, Min.Z},
					{Min.X, Min.Y, Max.Z}, {Max.X, Min.Y, Max.Z},
					{Min.X, Max.Y, Max.Z}, {Max.X, Max.Y, Max.Z}
				};

				float MinNdcX = FLT_MAX, MaxNdcX = -FLT_MAX;
				float MinNdcY = FLT_MAX, MaxNdcY = -FLT_MAX;
				float MaxRayDistSq = 0.f;

				for (const FVector& Corner : Corners)
				{
					const FVector Delta = Corner - View.Location;
					MaxRayDistSq = FMath::Max(MaxRayDistSq, Delta.SizeSquared());

					// Clamp depth to a small positive value so corners behind the camera keep their side sign
					const float SafeDepth = FMath::Max(FVector::DotProduct(Delta, View.Forward), 1.f);
					const float NdcX = FVector::DotProduct(Delta, View.Right) / (SafeDepth * View.TanHalfHorizontalFOV);
					const float NdcY = FVector::DotProduct(Delta, View.Up) / (SafeDepth * View.TanHalfVerticalFOV);

					MinNdcX = FMath::Min(MinNdcX, NdcX);
					MaxNdcX = FMath::Max(MaxNdcX, NdcX);
					MinNdcY = FMath::Min(MinNdcY, NdcY);
					MaxNdcY = FMath::Max(MaxNdcY, NdcY);
				}

				// Clamp to the actual visible view frustum [-1, 1]
				MinNdcX = FMath::Clamp(MinNdcX, -1.f, 1.f);
				MaxNdcX = FMath::Clamp(MaxNdcX, -1.f, 1.f);
				MinNdcY = FMath::Clamp(MinNdcY, -1.f, 1.f);
				MaxNdcY = FMath::Clamp(MaxNdcY, -1.f, 1.f);

				// Trace far enough to reach the furthest corner of the box (clamped to MaxViewDistance if set)
				float TraceDist = FMath::Sqrt(MaxRayDistSq);
				if (MaxViewDistance > 0.f)
				{
					TraceDist = FMath::Min(TraceDist, MaxViewDistance);
				}

				// Projected size of the frustum-clamped silhouette in Unreal units (cm) at the actor's depth
				const float CenterDepth = FMath::Max(
					FVector::DotProduct(ActorBounds.GetCenter() - View.Location, View.Forward), 1.f);
				const float ProjWidth = (MaxNdcX - MinNdcX) * CenterDepth * View.TanHalfHorizontalFOV;
				const float ProjHeight = (MaxNdcY - MinNdcY) * CenterDepth * View.TanHalfVerticalFOV;

				const int32 NumX = FMath::Clamp(FMath::CeilToInt(ProjWidth * TraceResolution), 1, MaxTracesPerAxis);
				const int32 NumY = FMath::Clamp(FMath::CeilToInt(ProjHeight * TraceResolution), 1, MaxTracesPerAxis);

#if WITH_EDITOR
				bool bIsCurrentlyVisible = false;
#endif

				for (int32 x = 0; x < NumX; ++x)
				{
					const float NdcX = (NumX > 1)
						                   ? FMath::Lerp(MinNdcX, MaxNdcX, static_cast<float>(x) / (NumX - 1))
						                   : (MinNdcX + MaxNdcX) * 0.5f;

					for (int32 y = 0; y < NumY; ++y)
					{
						const float NdcY = (NumY > 1)
							                   ? FMath::Lerp(MinNdcY, MaxNdcY, static_cast<float>(y) / (NumY - 1))
							                   : (MinNdcY + MaxNdcY) * 0.5f;

						const FVector RayDir = (
							View.Forward +
							View.Right * (NdcX * View.TanHalfHorizontalFOV) +
							View.Up * (NdcY * View.TanHalfVerticalFOV)
						).GetSafeNormal();

						const FVector TraceEnd = View.Location + RayDir * TraceDist;

						FHitResult Hit;
						World->LineTraceSingleByChannel(Hit, View.Location, TraceEnd, CollisionChannel,
						                                BaseTraceParams);
						const bool bHitTarget = Hit.bBlockingHit && Hit.GetActor() == ActorRawPtr;

#if WITH_EDITOR
						bIsCurrentlyVisible |= bHitTarget;
						if (bDebugTrace)
						{
							DrawDebugLine(World, View.Location, bHitTarget ? Hit.ImpactPoint : TraceEnd,
							              bHitTarget ? FColor::Green : FColor::Red, false, 0.f, 0, 1.f);
						}
#else
						if (bHitTarget) { return true; }
#endif
					}
				}

#if WITH_EDITOR
				return bIsCurrentlyVisible;
#else
				return false;
#endif
			}();

			bVisible = bCurrentVisibility;

			if (bVisible != bPreviousVisibility)
			{
				Notifies.Push({.Actor = ActorRawPtr, .bVisible = bVisible});
			}

#if WITH_EDITOR
			if (bDebugTrace)
			{
				DrawDebugBox(
					World,
					ActorBounds.GetCenter(),
					ActorBounds.GetExtent(),
					bVisible ? FColor::Green : FColor::Red,
					false,
					0.f,
					0,
					2.f
				);
			}
#endif
		}

		for (const auto& [Actor, bVisible] : Notifies)
		{
			if (IsValid(Actor))
			{
#if WITH_EDITOR
				if (bDebugVisibility)
				{
					const FString ActorLog = FString::Printf(
						TEXT("Visibility updated for actor: %s, visible: %s"), *Actor->GetName(),
						bVisible ? TEXT("true") : TEXT("false"));
					LimenLog(this, ActorLog, ELogType::Log, true, Actor->GetFName());
				}
#endif
				OnVisibilityUpdated.Broadcast(Actor, bVisible);
			}
		}
	}
}

void ULimenFastScreenVisibilityChecker::Deactivate()
{
    if (!ShouldActivate())
    {
        for (auto& [Actor, bIsVisible] : ActorData)
        {
            bIsVisible = false;
            OnVisibilityUpdated.Broadcast(Actor.Get(), false);
        }
    }
    
    Super::Deactivate();
}

bool ULimenFastScreenVisibilityChecker::IsVisible(AActor* Actor) const
{
    const TWeakObjectPtr<const AActor> ActorWeak(Actor);
    if (!ensureAlways(ActorData.Contains(ActorWeak))) { checkNoEntry() return false; }
    return ActorData[ActorWeak];
}

void ULimenFastScreenVisibilityChecker::StartTrackingActor(AActor* Actor)
{
    const TWeakObjectPtr ActorWeak(Actor);
	if (!ActorWeak.IsValid()) { return; }
    ActorData.FindOrAdd(ActorWeak) = false;
}

void ULimenFastScreenVisibilityChecker::StopTrackingActor(AActor* Actor)
{
    const TWeakObjectPtr<const AActor> ActorWeak(Actor);
    ActorData.Remove(ActorWeak);
}

void ULimenFastScreenVisibilityChecker::SetPlayerController(APlayerController* PC)
{
    PlayerController = PC;
}

bool ULimenFastScreenVisibilityChecker::ShouldActivate() const
{
    return Super::ShouldActivate() && HasBegunPlay();
}

TOptional<ULimenFastScreenVisibilityChecker::FCameraView> ULimenFastScreenVisibilityChecker::ResolveCameraView() const
{
	if (!PlayerController.IsValid() || !PlayerController->PlayerCameraManager)
	{
		return {};
	}

	const FMinimalViewInfo& ViewInfoRef = PlayerController->PlayerCameraManager->GetCameraCacheView();
	const float AspectRatio = FMath::Max(ViewInfoRef.AspectRatio, KINDA_SMALL_NUMBER);
	const float TanHalfFOV = FMath::Tan(FMath::DegreesToRadians(ViewInfoRef.FOV * 0.5f));

	const bool bMaintainY = (ViewInfoRef.AspectRatioAxisConstraint == AspectRatio_MaintainYFOV);
	const float TanHalfHorizontalFOV = bMaintainY ? (TanHalfFOV * AspectRatio) : TanHalfFOV;
	const float TanHalfVerticalFOV = bMaintainY ? TanHalfFOV : (TanHalfFOV / AspectRatio);

	const FRotationMatrix RotMatrix(ViewInfoRef.Rotation);
	const FVector Forward = RotMatrix.GetScaledAxis(EAxis::X);
	const FVector Right   = RotMatrix.GetScaledAxis(EAxis::Y);
	const FVector Up      = RotMatrix.GetScaledAxis(EAxis::Z);

	FCameraView View;
	View.Location = ViewInfoRef.Location;
	View.Right = Right;
	View.Up = Up;
	View.Forward = Forward;
	View.TanHalfHorizontalFOV = TanHalfHorizontalFOV;
	View.TanHalfVerticalFOV = TanHalfVerticalFOV;
	View.FrustumNormals[0] = Forward;
	View.FrustumNormals[1] = Forward * TanHalfHorizontalFOV - Right;
	View.FrustumNormals[2] = Forward * TanHalfHorizontalFOV + Right;
	View.FrustumNormals[3] = Forward * TanHalfVerticalFOV - Up;
	View.FrustumNormals[4] = Forward * TanHalfVerticalFOV + Up;

	return View;
}
