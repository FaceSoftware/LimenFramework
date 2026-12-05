// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Archives/LimenArchive.h"
#include "Items/LimenArchiveItem.h"
#include "Subsystems/LimenArchiveSubsystem.h"
#include "LimenArchiveTestTypes.generated.h"

UCLASS(Transient)
class ULimenArchiveTestEntry : public ULimenArchive
{
	GENERATED_BODY()

public:
	void SetTestParagraphs(const TArray<FText>& Value) { Paragraphs = Value; }
};

UCLASS(Transient)
class ULimenArchiveTestSubsystem : public ULimenArchiveSubsystem
{
	GENERATED_BODY()

public:
	int32 SaveCalls = 0;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return false; }
	virtual void Save() override
	{
		++SaveCalls;
		Super::Save();
	}
	using FLimenStorageSubsystem::GenerateNewSaveData;
	using FLimenStorageSubsystem::GetCurrentSaveData;
};

UCLASS(Transient)
class ULimenArchiveTestObserver : public UObject
{
	GENERATED_BODY()

public:
	int32 Added = 0;
	UFUNCTION()
	void ArchiveAdded(ULimenArchive* Archive) { ++Added; }
};

UCLASS(Transient)
class ALimenArchiveTestActor : public ALimenArchiveItem
{
	GENERATED_BODY()

public:
	using ALimenArchiveItem::Interact;
	void SetTestArchiveClass(TSubclassOf<ULimenArchive> Class) { BoundArchiveClass = Class; }
};