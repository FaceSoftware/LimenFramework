// Copyright © FaceSoftware. All rights reserved.


#include "Components/LimenFastScreenVisibilityChecker.h"


ULimenFastScreenVisibilityChecker::ULimenFastScreenVisibilityChecker(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.f;
    bAutoActivate = true;
    bEnableDebug = false;
    CollisionChannel = ECC_Visibility;
    MaxViewDistance = 0.f;
    TraceResolution = 1.f;
}

void ULimenFastScreenVisibilityChecker::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!World) { return; }

	if (const TOptional<FCameraView> ResolvedView = ResolveCameraView(); ResolvedView.IsSet())
	{
		struct FData
		{
			AActor* Actor;
			bool bVisible;
		};

		TArray<FData, TInlineAllocator<16>> Notifies;

		const FCameraView& View = ResolvedView.GetValue();
		const float MaxDistSq = (MaxViewDistance > 0.f) ? FMath::Square(MaxViewDistance) : 0.f;

		FCollisionQueryParams BaseTraceParams(SCENE_QUERY_STAT(LimenScreenVisibility), false, GetOwner());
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

				const FVector Center = ActorBounds.GetCenter();
				const FVector Extent = ActorBounds.GetExtent();

				const float HalfWidth =
					FMath::Abs(View.Right.X) * Extent.X +
					FMath::Abs(View.Right.Y) * Extent.Y +
					FMath::Abs(View.Right.Z) * Extent.Z;

				const float HalfHeight =
					FMath::Abs(View.Up.X) * Extent.X +
					FMath::Abs(View.Up.Y) * Extent.Y +
					FMath::Abs(View.Up.Z) * Extent.Z;

				constexpr int32 MaxTracesPerAxis = 8;
				const int32 NumX = FMath::Clamp(FMath::CeilToInt((HalfWidth * 2.f) * TraceResolution), 1, MaxTracesPerAxis);
				const int32 NumY = FMath::Clamp(FMath::CeilToInt((HalfHeight * 2.f) * TraceResolution), 1, MaxTracesPerAxis);

				FCollisionQueryParams ActorTraceParams = BaseTraceParams;
				ActorTraceParams.AddIgnoredActor(ActorRawPtr);

				for (int32 x = 0; x < NumX; ++x)
				{
					const float U = (NumX > 1) ? (-1.f + 2.f * (static_cast<float>(x) / (NumX - 1))) : 0.f;

					for (int32 y = 0; y < NumY; ++y)
					{
						const float V = (NumY > 1) ? (-1.f + 2.f * (static_cast<float>(y) / (NumY - 1))) : 0.f;

						const FVector TargetPoint = Center + (View.Right * (U * HalfWidth)) + (View.Up * (V * HalfHeight));
						const bool bBlocked = World->LineTraceTestByChannel(View.Location, TargetPoint, ECC_Visibility, ActorTraceParams);

						if (bEnableDebug)
						{
							DrawDebugLine(World, View.Location, TargetPoint, bBlocked ? FColor::Red : FColor::Green, false, -1.f, 0, 1.f);
						}

						if (!bBlocked)
						{
							return true;
						}
					}
				}

				return false;
			}();

			bVisible = bCurrentVisibility;

			if (bVisible != bPreviousVisibility)
			{
				Notifies.Push({ .Actor = ActorRawPtr, .bVisible = bVisible });
			}

			if (bEnableDebug)
			{
				DrawDebugBox(
					World,
					ActorBounds.GetCenter(),
					ActorBounds.GetExtent(),
					bVisible ? FColor::Green : FColor::Red,
					false,
					-1.f,
					0,
					2.f
				);
			}
		}

		for (const auto& [Actor, bVisible] : Notifies)
		{
			if (IsValid(Actor)) { OnVisibilityUpdated.Broadcast(Actor, bVisible); }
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
	View.FrustumNormals[0] = Forward;
	View.FrustumNormals[1] = Forward * TanHalfHorizontalFOV - Right;
	View.FrustumNormals[2] = Forward * TanHalfHorizontalFOV + Right;
	View.FrustumNormals[3] = Forward * TanHalfVerticalFOV - Up;
	View.FrustumNormals[4] = Forward * TanHalfVerticalFOV + Up;

	return View;
}
