// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenTool.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "SaveGames/LimenSaveData.h"
#include "LimenGameplayAssessmentTypes.generated.h"

/** Save payload used to verify inventory and equipped-slot persistence. */
UCLASS(Transient)
class ULimenGameplayAssessmentSave : public ULimenSaveData
{
	GENERATED_BODY()
public:
	/** Class manifest for inventory items in the assessment save. */
	UPROPERTY(SaveGame)
	TArray<TSubclassOf<AActor>> InventoryClasses;
	/** Name of the slot occupied by the saved tool. */
	UPROPERTY(SaveGame)
	FName EquippedSlot;
};

/** Concrete tool fixture that can be stored in the assessment inventory slot. */
UCLASS(NotBlueprintable, Transient)
class ALimenAssessmentTool : public ALimenTool, public ILimenSlotInventoryItem
{
	GENERATED_BODY()
public:
	/** Creates an overlap interaction area for gameplay assessment. */
	ALimenAssessmentTool()
	{
		RootComponent = CreateDefaultSubobject<ULimenInteractableComponent>(TEXT("InteractionArea"));
		auto* Area = CastChecked<ULimenInteractableComponent>(RootComponent);
		Area->SetBoxExtent(FVector(15));
		Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Area->SetCollisionResponseToAllChannels(ECR_Overlap);
	}
	/** Returns the tool slot accepted by this fixture. */
	virtual TArray<FName> CompatibleSlots() const override { return {TEXT("Tool")}; }
	/** Returns this fixture's default equipment slot. */
	virtual FName DefaultSlot() const override { return TEXT("Tool"); }
};