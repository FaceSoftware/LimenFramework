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
		if (Component.IsValid() && Component->IsActive() && Component->IsRegistered() && Component->IsQueryCollisionEnabled() &&
			IsValid(Component->GetOwner()) && !Component->GetOwner()->IsActorBeingDestroyed() && Component->GetOwner() != GetOwner() && IsInsideSphere(Component.Get()))
		{
			Out.Add(Component.Get());
		}
	}
	return Out;
}

TSet<AActor*> ULimenProximityInteractionComponent::GetAllInteractableActorsInRange() const
{
	TSet<AActor*> Out;
	for (const auto* Component : GetAllInteractablesInRange())
	{
		Out.Add(Component->GetOwner());
	}
	return Out;
}

void ULimenProximityInteractionComponent::BeginDestroy()
{
	Super::BeginDestroy();
	
	InteractionSphere.Reset();
}

void ULimenProximityInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (InteractionSphere.IsValid())
	{
		InteractionSphere->DestroyComponent();
		InteractionSphere.Reset();
	}
	ComponentsInSphere.Empty();
	ActorsInSphere.Empty();
}

void ULimenProximityInteractionComponent::RestartInteraction()
{
	SetupInteraction();
}

void ULimenProximityInteractionComponent::SetupInteraction()
{
	if (!IsValid(GetOwner()) || !GetWorld() || !GetOwner()->GetRootComponent()) { return; }
	if (InteractionSphere.IsValid())
	{
		InteractionSphere->DestroyComponent(true);
		InteractionSphere.Reset();
	}
	
	InteractionSphere = TStrongObjectPtr(NewObject<USphereComponent>(GetOwner()));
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
	SetCurrentInteractable(nullptr);
	if (!IsValid(GetOwner()) || !GetWorld()) { return; }
	if (FVector Start, End; GetOwnerViewPoint(Start, End))
	{
		auto* ClosestComponent = ULimenMath::GetClosestComponentTo<ULimenInteractableComponent>(bScanInteractionFromViewEnd ? End : Start, GetAllInteractablesInRange().Array());
		SetCurrentInteractable(ClosestComponent);
	}
	
	if (DebugMode() && GetOwner()->GetRootComponent())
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
	if (!IsValid(Interactable) || !Interactable->IsActive() || OtherActor == GetOwner()) { return; }

	ComponentsInSphere.Add(Interactable);
	ActorsInSphere.Add(Interactable->GetOwner());
}

void ULimenProximityInteractionComponent::OnInteractionSphereEndOverlap(UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	auto* Interactable = Cast<ULimenInteractableComponent>(OtherComp);
	if (!Interactable) { return; }

	ComponentsInSphere.Remove(Interactable);
	if (!GetAllInteractableActorsInRange().Contains(Interactable->GetOwner()))
	{
		ActorsInSphere.Remove(Interactable->GetOwner());
	}
}

bool ULimenProximityInteractionComponent::IsInsideSphere(const UPrimitiveComponent* InteractableComponent) const
{
	if (!IsValid(InteractableComponent) || !IsValid(GetOwner())) { return false; }
	const float Distance = FVector::DistSquared(InteractableComponent->GetComponentLocation(), GetOwner()->GetActorLocation());
	return Distance <= FMath::Square(GetInteractionRange());
}

void ULimenProximityInteractionComponent::CheckActorsInInsideRadius()
{
	ActorsInSphere.Empty();
	ComponentsInSphere.Empty();
	if (!GetWorld() || !IsValid(GetOwner())) { return; }
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (*It == GetOwner() || It->IsActorBeingDestroyed())
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		It->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (auto* Component : PrimitiveComponents)
		{
			if (auto* Interactable = Cast<ULimenInteractableComponent>(Component);
				IsValid(Interactable) && Interactable->IsActive() && Interactable->IsRegistered() && Interactable->IsQueryCollisionEnabled() && IsInsideSphere(Interactable))
			{
				ComponentsInSphere.Add(Interactable);
				ActorsInSphere.Add(Interactable->GetOwner());
			}	
		}
	}
}
