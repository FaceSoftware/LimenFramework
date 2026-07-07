// Copyright Face Software. All Rights Reserved.


#include "Components/Interaction/LimenProximityInteractionComponent.h"

#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "BlueprintLibraries/LimenMath.h"
#include "Components/SphereComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"


TSet<ULimenInteractableComponent*> ULimenProximityInteractionComponent::GetAllInteractablesInRange() const
{
	TSet<ULimenInteractableComponent*> Out;
	for (const auto& Component : ComponentsInSphere)
	{
		Out.Add(Component.Get());
	}
	return Out;
}

TSet<AActor*> ULimenProximityInteractionComponent::GetAllInteractableActorsInRange() const
{
	TSet<AActor*> Out;
	for (const auto& Actor : ActorsInSphere)
	{
		Out.Add(Actor.Get());
	}
	return Out;
}

void ULimenProximityInteractionComponent::BeginDestroy()
{
	Super::BeginDestroy();
	
	InteractionSphere.Reset();
}

void ULimenProximityInteractionComponent::RestartInteraction()
{
	SetupInteraction();
}

void ULimenProximityInteractionComponent::SetupInteraction()
{
	if (InteractionSphere.IsValid())
	{
		InteractionSphere->DestroyComponent(true);
		InteractionSphere.Reset();
	}
	
	InteractionSphere = TStrongObjectPtr(NewObject<USphereComponent>(this));
	check(InteractionSphere)
	
	InteractionSphere->SetupAttachment(GetOwner()->GetRootComponent());
	InteractionSphere->SetRelativeLocation(FVector::Zero());
	InteractionSphere->SetSphereRadius(GetInteractionRange());
	InteractionSphere->SetGenerateOverlapEvents(true);
	InteractionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	
	InteractionSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnInteractionSphereBeginOverlap);
	InteractionSphere->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnInteractionSphereEndOverlap);

	InteractionSphere->RegisterComponent();

	// Check for actors already inside the interaction sphere
	CheckActorsInInsideRadius();
}

void ULimenProximityInteractionComponent::UpdateInteraction(const float DeltaTime)
{
	if (FVector Start, End; GetOwnerViewPoint(Start, End))
	{
		auto* ClosestComponent = ULimenMath::GetClosestComponentTo<ULimenInteractableComponent>(bScanInteractionFromViewEnd ? End : Start, GetAllInteractablesInRange().Array());
		SetCurrentInteractable(ClosestComponent);
	}
	
	if (DebugMode())
	{
		DrawDebugSphere(GetWorld(), GetOwner()->GetRootComponent()->GetComponentLocation(),
						GetInteractionRange(), 16, FColor::Green, false, DeltaTime);
	}
}

void ULimenProximityInteractionComponent::OnInteractionSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
	const FHitResult& SweepResult)
{
	auto* Interactable = Cast<ULimenInteractableComponent>(OtherComp);
	if (!Interactable) { return; }

	ComponentsInSphere.Add(Interactable);
	ActorsInSphere.Add(Interactable->GetOwner());
}

void ULimenProximityInteractionComponent::OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	auto* Interactable = Cast<ULimenInteractableComponent>(OtherComp);
	if (!Interactable) { return; }

	ComponentsInSphere.Remove(Interactable);
	ActorsInSphere.Remove(Interactable->GetOwner());
}

bool ULimenProximityInteractionComponent::IsInsideSphere(const UPrimitiveComponent* InteractableComponent) const
{
	const float Distance = FVector::DistSquared(InteractableComponent->GetComponentLocation(), GetOwner()->GetActorLocation());
	return Distance <= FMath::Square(GetInteractionRange());
}

void ULimenProximityInteractionComponent::CheckActorsInInsideRadius()
{
	ActorsInSphere.Empty();
	ComponentsInSphere.Empty();
	
	const float SquaredInteractionRange = FMath::Square(GetInteractionRange());
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const float CurrentActorDistance = FVector::DistSquared(It->GetActorLocation(), GetOwner()->GetActorLocation());
		if (CurrentActorDistance > SquaredInteractionRange)
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		It->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (auto* Component : PrimitiveComponents)
		{
			if (auto* Interactable = Cast<ULimenInteractableComponent>(Component))
			{
				ComponentsInSphere.Add(Interactable);
				ActorsInSphere.Add(Interactable->GetOwner());
				break;
			}	
		}
	}
}
