// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Actors/LimenTool.h"
#include "Components/Interactable/LimenInteractableComponent.h"
#include "Interfaces/LimenSlotInventoryItem.h"
#include "SaveGames/LimenSaveData.h"
#include "LimenGameplayAssessmentTypes.generated.h"

UCLASS(Transient)
class ULimenGameplayAssessmentSave : public ULimenSaveData
{
	GENERATED_BODY()
public:
	UPROPERTY(SaveGame)
	TArray<TSubclassOf<AActor>> InventoryClasses;
	UPROPERTY(SaveGame)
	FName EquippedSlot;
};

UCLASS(NotBlueprintable, Transient)
class ALimenAssessmentTool : public ALimenTool, public ILimenSlotInventoryItem
{
	GENERATED_BODY()
public:
	ALimenAssessmentTool()
	{
		RootComponent = CreateDefaultSubobject<ULimenInteractableComponent>(TEXT("InteractionArea"));
		auto* Area = CastChecked<ULimenInteractableComponent>(RootComponent);
		Area->SetBoxExtent(FVector(15));
		Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Area->SetCollisionResponseToAllChannels(ECR_Overlap);
	}
	virtual TArray<FName> CompatibleSlots() const override { return {TEXT("Tool")}; }
	virtual FName DefaultSlot() const override { return TEXT("Tool"); }
};