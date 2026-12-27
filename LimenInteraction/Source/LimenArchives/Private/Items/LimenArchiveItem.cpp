// Copyright Face Software. All Rights Reserved.


#include "Items/LimenArchiveItem.h"

#include "TimerManager.h"
#include "Archives/LimenArchive.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Subsystems/LimenArchiveSubsystem.h"


ALimenArchiveItem::ALimenArchiveItem(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	InteractAnimationTime = 0.f;
}

void ALimenArchiveItem::BeginPlay()
{
	Super::BeginPlay();

	UGameInstance* GameInstance = GetGameInstance();
	ULimenArchiveSubsystem* ArchivesManager = GameInstance ? GameInstance->GetSubsystem<ULimenArchiveSubsystem>() : nullptr;
	if (!ArchivesManager)
	{
		return;
	}

	ArchivesManager->OnArchiveAdded.AddUniqueDynamic(this, &ThisClass::NewArchiveAdded);

	if (HasAlreadyBeenArchived())
	{
		RemoveFromGameplay();
	}
}

bool ALimenArchiveItem::HasAlreadyBeenArchived() const
{
	if (BoundArchiveClass.IsNull())
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const ULimenArchiveSubsystem* ArchivesManager = GameInstance ? GameInstance->GetSubsystem<ULimenArchiveSubsystem>() : nullptr;
	if (!ArchivesManager)
	{
		return false;
	}

	const TSubclassOf<ULimenArchive> ArchiveClass = BoundArchiveClass.LoadSynchronous();
	if (!ArchiveClass)
	{
		return false;
	}

	return ArchivesManager->GetItems<ULimenArchive>().ContainsByPredicate([ArchiveClass](const ULimenArchive* Item)
	{
		return Item && Item->GetClass() == ArchiveClass;
	});
}

void ALimenArchiveItem::Interact(AController* InController, APawn* InPawn)
{
	if (BoundArchiveClass.IsNull())
	{
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	ULimenArchiveSubsystem* ArchivesManager = GameInstance ? GameInstance->GetSubsystem<ULimenArchiveSubsystem>() : nullptr;
	const TSubclassOf<ULimenArchive> ArchiveClass = BoundArchiveClass.LoadSynchronous();
	if (!ArchivesManager || !ArchiveClass || ArchiveClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return;
	}

	Super::Interact(InController, InPawn);
	
	if (!ArchivePtr.IsValid())
	{
		ArchivePtr = NewObject<ULimenArchive>(ArchivesManager, ArchiveClass);
	}

	ArchivesManager->OnArchiveAdded.RemoveDynamic(this, &ThisClass::NewArchiveAdded);
	ArchivesManager->AddArchive(ArchivePtr.Get());
	InteractionStopped(InController, InPawn);

	for (ULimenInteractableComponent*& InteractableComponent : GetInteractableComponents<ULimenInteractableComponent>())
	{
		InteractableComponent->Deactivate();
	}

	if (InteractAnimationTime <= UE_KINDA_SMALL_NUMBER)
	{
		RemoveFromGameplay();
	}
	else
	{
		InteractAnimation(InteractAnimationTime);
		GetWorld()->GetTimerManager().SetTimer(InteractAnimationTimerHandle, this, &ALimenArchiveItem::RemoveFromGameplay, InteractAnimationTime, false);
	}
}

void ALimenArchiveItem::NewArchiveAdded(ULimenArchive* NewArchive)
{
	if (BoundArchiveClass.LoadSynchronous() == NewArchive->GetClass())
	{
		RemoveFromGameplay();
	}
}
