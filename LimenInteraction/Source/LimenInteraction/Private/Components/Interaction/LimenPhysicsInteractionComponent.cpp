// Copyright FaceSoftware. All rights reserved.


#include "Components/Interaction/LimenPhysicsInteractionComponent.h"

#include "DrawDebugHelpers.h"
#include "Components/PrimitiveComponent.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"


ULimenPhysicsInteractionComponent::ULimenPhysicsInteractionComponent()
{
	TraceChannel = ECC_Visibility;
	HandleLinearStiffness = 4000.f;
	HandleLinearDamping = 200.f;
	HandleAngularStiffness = 1500.f;
	HandleAngularDamping = 100.f;
	ThrowImpulseStrength = 1200.f;
	InterpolationSpeed = 50.f;
	GrabLocation = FVector::ZeroVector;
	GrabRotation = FRotator::ZeroRotator;
}

void ULimenPhysicsInteractionComponent::SetupInteraction()
{
	Super::SetupInteraction();
	if (!IsValid(GetOwner()) || !GetWorld()) { return; }
	if (PhysicsHandle.IsValid()) { PhysicsHandle->DestroyComponent(); }

	PhysicsHandle = NewObject<UPhysicsHandleComponent>(GetOwner());
	PhysicsHandle->InterpolationSpeed = InterpolationSpeed;
	PhysicsHandle->LinearDamping = HandleLinearDamping;
	PhysicsHandle->LinearStiffness = HandleLinearStiffness;
	PhysicsHandle->AngularDamping = HandleAngularDamping;
	PhysicsHandle->AngularStiffness = HandleAngularStiffness;
	PhysicsHandle->bSoftAngularConstraint = true;
	PhysicsHandle->bSoftLinearConstraint = true;
	PhysicsHandle->RegisterComponent();

	TraceQueryParams.AddIgnoredSourceObject(GetOwner());
	TraceQueryParams.bTraceComplex = false;
	TraceQueryParams.bIgnoreBlocks = false;
	TraceQueryParams.bIgnoreTouches = false;

	TraceResponseParams = FCollisionResponseParams(ECR_Block);
}

void ULimenPhysicsInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	if (PhysicsHandle.IsValid())
	{
		PhysicsHandle->ReleaseComponent();
		PhysicsHandle->DestroyComponent();
		PhysicsHandle.Reset();
	}
}

void ULimenPhysicsInteractionComponent::UpdateInteraction(const float DeltaTime)
{
	SetCurrentInteractable(nullptr);
	if (!IsValid(GetOwner()) || !GetWorld()) { return; }
	UPrimitiveComponent* GrabbedComponent = PhysicsHandle.IsValid() ? PhysicsHandle->GetGrabbedComponent() : nullptr;
	if (IsValid(GrabbedComponent) && IsValid(GrabbedComponent->GetOwner()) && !GrabbedComponent->GetOwner()->IsActorBeingDestroyed() && GrabbedComponent->IsActive())
	{
		SetCurrentInteractable(Cast<ULimenInteractableComponent>(GrabbedComponent));
		if (GetInteractionPawn())
		{
			FVector EyesLocation;
			FRotator EyesRotation;
			GetInteractionPawn()->GetActorEyesViewPoint(EyesLocation, EyesRotation);
			PhysicsHandle->SetTargetLocation(EyesLocation + EyesRotation.Vector() * GrabLocation.Length());
		}
		return;
	}

	FVector Location;
	FRotator Rotation;
	GetOwner()->GetActorEyesViewPoint(Location, Rotation);

	const FVector TraceStart = Location;
	const FVector TraceEnd = Location + Rotation.Vector() * GetInteractionRange();

	GetWorld()->LineTraceSingleByChannel(OutHit, TraceStart, TraceEnd, TraceChannel, TraceQueryParams);
	
	if (OutHit.bBlockingHit)
	{
		auto* Component = Cast<ULimenInteractableComponent>(OutHit.GetComponent());
		if (IsValid(Component) && Component->IsActive() && IsValid(Component->GetOwner()) && !Component->GetOwner()->IsActorBeingDestroyed())
		{
			SetCurrentInteractable(Component);
		}
	}
	else
	{
		SetCurrentInteractable(nullptr);
	}

	if (GetInteractionPawn() && GetCurrentInteractableComponent())
	{
		FVector EyesLocation;
		FRotator EyesRotation;
		GetInteractionPawn()->GetActorEyesViewPoint(EyesLocation, EyesRotation);

		const FVector TargetLocation = EyesLocation + EyesRotation.Vector() * GrabLocation.Length();
		// const FRotator TargetRotation = EyesRotation;
		if (PhysicsHandle.IsValid() && PhysicsHandle->GetGrabbedComponent())
		{
			PhysicsHandle->SetTargetLocation(TargetLocation);
		}
	}

	if (DebugMode())
	{
		DrawDebugSphere(GetWorld(), OutHit.bBlockingHit ? OutHit.ImpactPoint : TraceEnd,
						16.f, 4, FColor::Blue, false, DeltaTime,
						0.f, 0.f);
	}
}

void ULimenPhysicsInteractionComponent::Interacted(ULimenInteractableComponent* Component)
{
	if (!IsValid(Component) || !PhysicsHandle.IsValid() || !Component->AllowPhysicsInteraction() ||
		!Component->IsSimulatingPhysics() || !GetInteractionPawn() || !GetInteractionController())
	{
		Super::Interacted(Component);
		return;
	}

	FVector EyesLocation;
	FRotator EyesRotation;
	GetInteractionPawn()->GetActorEyesViewPoint(EyesLocation, EyesRotation);
	const FTransform EyesTransform = FTransform(EyesRotation, EyesLocation);

	{
		const FQuat RelQuat = EyesTransform.InverseTransformRotation(Component->GetComponentQuat());
		GrabRotation = RelQuat.Rotator();
	}
	{

		const FVector RelLocation = EyesTransform.InverseTransformPosition(Component->GetComponentLocation());
		GrabLocation = RelLocation;
	}

	TraceQueryParams.AddIgnoredSourceObject(Component);

	const FVector TargetLocation = EyesLocation + EyesRotation.Vector() * GrabLocation.Length();
	// const FRotator TargetRotation = FRotator::ZeroRotator;
	PhysicsHandle->GrabComponentAtLocation(Component, NAME_None, TargetLocation);
	
	Super::Interacted(Component);
}

void ULimenPhysicsInteractionComponent::InteractionStopped(ULimenInteractableComponent* Component)
{
	Super::InteractionStopped(Component);

	TraceQueryParams.ClearIgnoredSourceObjects();
	if (IsValid(GetOwner())) { TraceQueryParams.AddIgnoredSourceObject(GetOwner()); }
	SetCurrentInteractable(nullptr);

	GrabLocation = FVector::ZeroVector;
	GrabRotation = FRotator::ZeroRotator;

	if (PhysicsHandle.IsValid()) { PhysicsHandle->ReleaseComponent(); }
}
