// Copyright Face Software. All Rights Reserved.


#include "Components/Interaction/LimenLineTraceInteractionComponent.h"

#include "DrawDebugHelpers.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Engine/World.h"


FCollisionResponseParams ULimenLineTraceInteractionComponent::CollisionResponseParams = FCollisionResponseParams(ECR_Overlap);
FCollisionQueryParams ULimenLineTraceInteractionComponent::CollisionQueryParams = FCollisionQueryParams();

ULimenLineTraceInteractionComponent::ULimenLineTraceInteractionComponent(
	const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InteractionCollisionChannel = ECC_EngineTraceChannel1;
	InteractionResults.Reserve(32);
	LineTraceRadius = 0.f;
}

ECollisionChannel ULimenLineTraceInteractionComponent::GetTraceChannel() const
{
	return InteractionCollisionChannel;
}

void ULimenLineTraceInteractionComponent::SetupInteraction()
{
	if (!IsValid(GetOwner()) || !GetWorld()) { return; }
	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.bTraceComplex = false;
	QueryParams.bIgnoreBlocks = false;
	QueryParams.bIgnoreTouches = false;
}

void ULimenLineTraceInteractionComponent::UpdateInteraction(const float DeltaTime)
{
	SetCurrentInteractable(nullptr);
	if (!GetWorld()) { return; }
	FVector Start, End;
	if (UNLIKELY(!GetOwnerViewPoint(Start, End))) { return; }

	GetWorld()->SweepMultiByChannel(InteractionResults, Start, End, FQuat::Identity, InteractionCollisionChannel, FCollisionShape::MakeSphere(LineTraceRadius), QueryParams);
	const FHitResult* InteractionHit = nullptr;
	if (!InteractionResults.IsEmpty())
	{
		for (FHitResult& Result : InteractionResults)
		{
			auto* InteractableComponent = Cast<ULimenInteractableComponent>(Result.GetComponent());
			if (!IsValid(InteractableComponent) || !InteractableComponent->IsActive() ||
				!IsValid(InteractableComponent->GetOwner()) || InteractableComponent->GetOwner()->IsActorBeingDestroyed()) { continue; }
			InteractionHit = &Result;
			SetCurrentInteractable(InteractableComponent);
			break;
		}
	}

#if WITH_EDITORONLY_DATA
	if (DebugMode())
	{
		DrawDebugLine(GetWorld(), Start, End, FColor::Green, false, DeltaTime, 0, 1.f);
		DrawDebugSphere(GetWorld(), InteractionHit != nullptr ? FVector(InteractionHit->ImpactPoint) : End,
						LineTraceRadius, LineTraceRadius * 8.f, FColor::Blue, false, DeltaTime, 0.f, 1.f);
	}
#endif
}
