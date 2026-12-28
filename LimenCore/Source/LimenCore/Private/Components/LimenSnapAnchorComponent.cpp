// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenSnapAnchorComponent.h"

#include "Components/ArrowComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetMathLibrary.h"
#include "LogMacros/LimenLogMacros.h"


ULimenSnapAnchorComponent* ULimenSnapAnchorComponent::GetAnchorByTargetId(const AActor* InActor, const FName& TargetId)
{
	if (InActor)
	{
		TArray<ULimenSnapAnchorComponent*> Components;
		InActor->GetComponents<ULimenSnapAnchorComponent>(Components);

		for (ULimenSnapAnchorComponent*& Component : Components)
		{
			if (Component->GetTargetAnchorId() == TargetId) return Component;
		}
	}

	return nullptr;
}

ULimenSnapAnchorComponent::ULimenSnapAnchorComponent() : Super()
{
	PrimaryComponentTick.bCanEverTick = false;
	TargetAnchorId = NAME_None;
	bAttach = true;

	Mobility = EComponentMobility::Movable;
}

void ULimenSnapAnchorComponent::AnchorTo(ULimenAnchorPointComponent* InTarget, const bool bAttachToAnchor)
{
	if (!IsValid(InTarget) || !GetOwner() || !InTarget->GetOwner() || InTarget->GetOwner() == GetOwner() ||
		InTarget->GetWorld() != GetWorld() || CurrentAnchor.Get() == InTarget) return;

	RemoveCurrentAnchor();
	if (InTarget->Anchor(this, bAttachToAnchor))
	{
		CurrentAnchor = InTarget;
		OnAnchored.Broadcast();
	}
}

void ULimenSnapAnchorComponent::AnchorToActor(AActor* InTarget, FName AnchorId, const bool bAttachToAnchor)
{
	if (!InTarget || InTarget == GetOwner()) return;

	TArray<ULimenAnchorPointComponent*> Components;
	InTarget->GetComponents<ULimenAnchorPointComponent>(Components);

	for (ULimenAnchorPointComponent* const& Component : Components)
	{
		if (Component && Component->GetAnchorId() == AnchorId) AnchorTo(Component, bAttachToAnchor);
	}
}

void ULimenSnapAnchorComponent::RemoveCurrentAnchor(const bool bDetachFromAnchor)
{
	if (!CurrentAnchor.IsValid()) return;

	ULimenAnchorPointComponent* PreviousAnchor = CurrentAnchor.Get();
	CurrentAnchor.Reset();
	PreviousAnchor->RemoveAnchor(this, bDetachFromAnchor);
}

void ULimenSnapAnchorComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	RemoveCurrentAnchor(false);
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

const FName& ULimenSnapAnchorComponent::GetTargetAnchorId() const
{
	return TargetAnchorId;
}

ULimenAnchorPointComponent* ULimenSnapAnchorComponent::GetCurrentAnchor() const
{
	return CurrentAnchor.Get();
}

void ULimenSnapAnchorComponent::DEBUG_AnchorToTarget()
{
	if (AnchorTargetActor.IsValid()) AnchorToActor(AnchorTargetActor.Get(), TargetAnchorId, bAttach);
}

void ULimenSnapAnchorComponent::DEBUG_RemoveAnchor()
{
	RemoveCurrentAnchor(true);
}

///
/// ULimenAnchorPointComponent
///

ULimenAnchorPointComponent::ULimenAnchorPointComponent()
{
	AnchorId = NAME_None;
	Mobility = EComponentMobility::Movable;
}

bool ULimenAnchorPointComponent::Anchor(ULimenSnapAnchorComponent* InRequestor, const bool bAttachToAnchor)
{
	if (!IsValid(InRequestor) || !IsValid(InRequestor->GetOwner()) || !GetOwner() ||
		InRequestor->GetOwner() == GetOwner() || InRequestor->GetWorld() != GetWorld()) return false;
	if (AnchoredComponents.Contains(InRequestor)) { return true; }
	InRequestor->RemoveCurrentAnchor();

	const FTransform TargetTransform = GetComponentTransform();
	const FTransform RequestorAnchorTransform = InRequestor->GetComponentTransform();

	const FTransform SnapOffset = RequestorAnchorTransform.GetRelativeTransform(InRequestor->GetOwner()->GetActorTransform());
	const FTransform FinalTransform = UKismetMathLibrary::ComposeTransforms(SnapOffset.Inverse(), TargetTransform);

	InRequestor->GetOwner()->SetActorTransform(FinalTransform);

	if (bAttachToAnchor)
	{
		InRequestor->GetOwner()->AttachToComponent(this, FAttachmentTransformRules::KeepWorldTransform);
	}

	AnchoredComponents.AddUnique(InRequestor);
	InRequestor->CurrentAnchor = this;
	OnNewAnchoredActor.Broadcast(InRequestor);

	LIMEN_LOG(LogLimen, Log, this, TEXT("Snapped %s to anchor %s."), *InRequestor->GetOwner()->GetName(), *GetName());
	return true;
}

void ULimenAnchorPointComponent::RemoveAnchor(ULimenSnapAnchorComponent* InRequestor, const bool bDetachFromAnchor)
{
	const int32 Index = AnchoredComponents.IndexOfByKey(InRequestor);
	if (Index == INDEX_NONE) { return; }
	AnchoredComponents.RemoveAt(Index);
	if (IsValid(InRequestor) && InRequestor->CurrentAnchor.Get() == this) { InRequestor->CurrentAnchor.Reset(); }
	if (bDetachFromAnchor && IsValid(InRequestor) && IsValid(InRequestor->GetOwner()))
	{
		InRequestor->GetOwner()->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}

	OnActorAnchorRemoved.Broadcast(InRequestor);
}

void ULimenAnchorPointComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	const auto Components = AnchoredComponents;
	for (ULimenSnapAnchorComponent* Component : Components) { RemoveAnchor(Component, !bDestroyingHierarchy); }
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

bool ULimenAnchorPointComponent::HasAnyAnchoredComponents() const
{
	return !AnchoredComponents.IsEmpty();
}


const FName& ULimenAnchorPointComponent::GetAnchorId() const
{
	return AnchorId;
}

const TArray<ULimenSnapAnchorComponent*>& ULimenAnchorPointComponent::GetAnchoredComponents() const
{
	return AnchoredComponents;
}
