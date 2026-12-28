// Copyright Face Software. All Rights Reserved.


#include "Components/Interaction/LimenInteractionComponent.h"

#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "LogMacros/LimenInteractionLogMacros.h"
#include "LogMacros/LimenLogMacros.h"
#include "Microsoft/AllowMicrosoftPlatformTypes.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Utils/LimenReplicationUtils.h"


bool ULimenInteractionComponent::IsInteractableActor(const AActor* InActor)
{
	return IsValid(InActor) && !InActor->IsActorBeingDestroyed() && InActor->FindComponentByClass<ULimenInteractableComponent>() != nullptr;
}

ULimenInteractionComponent::ULimenInteractionComponent(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	SetIsReplicated(true);
	bAutoActivate = true;
	
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.f;
	PrimaryComponentTick.bTickEvenWhenPaused = false;
	
	InteractionRange = 0.f;
#if WITH_EDITORONLY_DATA
	bDebugMode = false;
#endif

	bIsInteracting = false;
}

void ULimenInteractionComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	constexpr FDoRepLifetimeParams Params(COND_OwnerOnly, REPNOTIFY_OnChanged, true);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InteractionParams, Params)
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, InteractionUpdateData, Params)
}

void ULimenInteractionComponent::OnComponentCreated()
{
	Super::OnComponentCreated();

	if (InteractionRange < 0.f) { InteractionRange = 0.f; }
}

void ULimenInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		SetupInteraction();
	}
}

void ULimenInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopInteractInternal();
	if (PreviousInteractable.IsValid())
	{
		PreviousInteractable->NotifyUnHover(InteractionParams.Controller.Get(), InteractionParams.Pawn.Get());
	}
	CurrentInteractable.Reset();
	PreviousInteractable.Reset();
	Super::EndPlay(EndPlayReason);
}

void ULimenInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (UNLIKELY(!GetOwner())) { return; }

	CurrentInteractable.Reset();
	UpdateInteraction(DeltaTime);
	if (bIsInteracting && (!ActiveInteractable.IsValid() || ActiveInteractable != CurrentInteractable))
	{
		StopInteraction();
	}

	if (CurrentInteractable != PreviousInteractable)
	{
		AActor* TempOwner = nullptr;
		if (CurrentInteractable.IsValid())
		{
			TempOwner = CurrentInteractable->GetOwner();
			check(TempOwner)
		}
		
		/// Replicate the state to the client, this way the state will rollback in case it detects anything not matching properly
		/// Change this on both client and server, so the OnRep is only called on the client if the value is different from the server
		{
			InteractionUpdateData.InteractableActor = TempOwner;
			InteractionUpdateData.ReplicatedGuid = CurrentInteractable.IsValid() ? CurrentInteractable->GetReplicatedGuid() : FGuid();
			MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InteractionUpdateData, this)
		}
		
		APawn* Pawn = InteractionParams.Pawn.Get();
		AController* Controller = InteractionParams.Controller.Get();
		if (PreviousInteractable.IsValid())
		{
			PreviousInteractable->NotifyUnHover(Controller, Pawn);
		}
		if (CurrentInteractable.IsValid())
		{
			CurrentInteractable->NotifyHover(Controller, Pawn);
		}

		OnInteractableHover.Broadcast(TempOwner, CurrentInteractable.Get());
	}

	PreviousInteractable = CurrentInteractable;
}

void ULimenInteractionComponent::SetupInteractionParams(AController* Controller, APawn* Pawn)
{
	if (!IsValid(GetOwner()) || !GetOwner()->HasAuthority()) { return; }
	InteractionParams = FRepInteractionParams(Controller, Pawn);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, InteractionParams, this)
}

float ULimenInteractionComponent::GetInteractionRange() const
{
	return InteractionRange;
}

void ULimenInteractionComponent::SetInteractionRange(const float NewValue)
{
	InteractionRange = FMath::IsFinite(NewValue) ? FMath::Max(0.f, NewValue) : 0.f;
}

bool ULimenInteractionComponent::DebugMode() const
{
#if WITH_EDITORONLY_DATA
	return bDebugMode;
#else
	return false;
#endif
}

void ULimenInteractionComponent::RestartInteraction()
{
}

void ULimenInteractionComponent::Interact()
{
	NETWORK_PREDICTION(InteractInternal(), Server_Interact())
}

bool ULimenInteractionComponent::Interact(const AActor* SpecificInteractable)
{
	if (!IsInteractableActor(SpecificInteractable)) { return false; }
	return Interact(SpecificInteractable->FindComponentByClass<ULimenInteractableComponent>());
}

bool ULimenInteractionComponent::Interact(ULimenInteractableComponent* SpecificInteractableComponent)
{
	if (!IsValid(GetOwner()) || !GetWorld() || !GetOwner()->HasAuthority()) { return false; }
	if (bIsInteracting) { return false; }
	if (!IsValid(SpecificInteractableComponent) || !SpecificInteractableComponent->IsActive() ||
		!IsValid(SpecificInteractableComponent->GetOwner()) || SpecificInteractableComponent->GetOwner()->IsActorBeingDestroyed()) { return false; }
	ActiveInteractable = SpecificInteractableComponent;
	bIsInteracting = true;
	
	SpecificInteractableComponent->Interact(InteractionParams.Controller.Get(), InteractionParams.Pawn.Get());
	if (bIsInteracting && ActiveInteractable.Get() == SpecificInteractableComponent)
	{
		Multicast_Interact(SpecificInteractableComponent);
	}
	return true;
}

void ULimenInteractionComponent::StopInteraction()
{
	NETWORK_PREDICTION(StopInteractInternal(), Server_StopInteract())
}

AController* ULimenInteractionComponent::GetInteractionController() const
{
	return InteractionParams.Controller.Get();
}

APawn* ULimenInteractionComponent::GetInteractionPawn() const
{
	return InteractionParams.Pawn.Get();
}

ULimenInteractableComponent* ULimenInteractionComponent::GetCurrentInteractableComponent() const
{
	return CurrentInteractable.Get();
}

bool ULimenInteractionComponent::GetOwnerViewPoint(FVector& Start, FVector& End) const
{
	TOptional<FRotator> EyesRotation;
	
	if (const auto* Pawn = Cast<APawn>(GetOwner()))
	{
		FRotator Temp;
		Pawn->GetActorEyesViewPoint(Start, Temp);
		EyesRotation = Temp;
	}
	else if (const auto* Controller = Cast<AController>(GetOwner()))
	{
		FRotator Temp;
		Controller->GetPlayerViewPoint(Start, Temp);
		EyesRotation = Temp;
	}

	if (!EyesRotation.IsSet()) return false;

	End = Start + EyesRotation.GetValue().Vector() * InteractionRange;
	return true;
}

void ULimenInteractionComponent::SetupInteraction()
{
}

void ULimenInteractionComponent::SetCurrentInteractable(ULimenInteractableComponent* InComponent)
{
	CurrentInteractable = InComponent;
}

void ULimenInteractionComponent::Interacted(ULimenInteractableComponent* Component)
{
	OnInteract.Broadcast(Component ? Component->GetOwner() : nullptr, Component);
}

void ULimenInteractionComponent::InteractionStopped(ULimenInteractableComponent* Component)
{
}

void ULimenInteractionComponent::Server_Interact_Implementation()
{
	InteractInternal();
}

void ULimenInteractionComponent::Server_StopInteract_Implementation()
{
	StopInteractInternal();
}

void ULimenInteractionComponent::Multicast_Interact_Implementation(ULimenInteractableComponent* Component)
{
	Interacted(Component);
}

void ULimenInteractionComponent::Multicast_StopInteract_Implementation(ULimenInteractableComponent* Component)
{
	InteractionStopped(Component);
}

void ULimenInteractionComponent::OnRep_InteractionUpdateData()
{
	AActor* Actor = InteractionUpdateData.InteractableActor.Get();
	ULimenInteractableComponent* Component = nullptr;
	if (Actor)
	{
		const FGuid& Id = InteractionUpdateData.ReplicatedGuid;
		
		TArray<ULimenInteractableComponent*> Components;
		Actor->GetComponents<ULimenInteractableComponent>(Components);
		const auto* ClientComponent = Components.FindByPredicate([&Id] (const ULimenInteractableComponent* Component)
		{
			return Component && Component->GetReplicatedGuid() == Id;
		});
		
		checkf(ClientComponent, TEXT("Internal error, the component does not exist on the client. May be due to it's ReplicatedGuid not matching the client."))
		if (ClientComponent)
		{
			Component = *ClientComponent;
		}
	}
	OnInteractableHover.Broadcast(Actor, Component);
}

void ULimenInteractionComponent::InteractInternal()
{
	if (bIsInteracting || !IsValid(GetOwner()) || !GetWorld()) { return; }
	CurrentInteractable.Reset();
	UpdateInteraction(0.f);
	
	if (CurrentInteractable.IsValid())
	{
		AActor* ComponentOwner = CurrentInteractable->GetOwner();
		check(ComponentOwner);
		
		if (CurrentInteractable->UsedAsProxyInteractable())
		{
			// Save the exact internal name of the current interactable component
			const FName TargetComponentName = CurrentInteractable->GetFName();
          
			FActorSpawnParameters Params;
			Params.Template = ComponentOwner;
			AActor* ActualItem = GetWorld()->SpawnActor(ComponentOwner->GetClass(), nullptr, nullptr, Params);
			if (!IsValid(ActualItem)) { return; }

			// Find the component on the new actor that matches that name
			ULimenInteractableComponent* NewInteractable = nullptr;
			
			for (ULimenInteractableComponent* Comp : TInlineComponentArray<ULimenInteractableComponent*>(ActualItem))
			{
				// The clone is the actual item, so it must not spawn further clones.
				Comp->bUsedAsProxyInteractable = false;
				if (Comp->GetFName() == TargetComponentName)
				{
					NewInteractable = Comp;
				}
			}
          
			// Verify we successfully found the matching component clone
			if (!IsValid(NewInteractable))
			{
				ActualItem->Destroy();
				return;
			}
			ComponentOwner->SetActorHiddenInGame(true);
			ComponentOwner->SetActorEnableCollision(false);
          
			ComponentOwner = ActualItem;
			CurrentInteractable = NewInteractable;
		}
		
		ActiveInteractable = CurrentInteractable;
		bIsInteracting = true;
		CurrentInteractable->Interact(InteractionParams.Controller.Get(), InteractionParams.Pawn.Get());

		LIMEN_LOG(LogLimenInteraction, Log, this, TEXT("Interacted with: %s"), *ComponentOwner->GetName());
	}

	if (bIsInteracting) { Multicast_Interact(ActiveInteractable.Get()); }
}

void ULimenInteractionComponent::StopInteractInternal()
{
	if (!bIsInteracting) { return; }
	
	ULimenInteractableComponent* Component = ActiveInteractable.Get();
	bIsInteracting = false;
	ActiveInteractable.Reset();
	if (IsValid(Component))
	{
		Component->StopInteraction(InteractionParams.Controller.Get(),
													   InteractionParams.Pawn.Get());
	}
	
	Multicast_StopInteract(Component);
}
