// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Archives/LimenArchive.h"
#include "Items/LimenArchiveItem.h"
#include "Subsystems/LimenArchiveSubsystem.h"
#include "LimenArchiveTestTypes.generated.h"

/** Archive subclass exposing paragraph setup to automation tests. */
UCLASS(Transient)
class ULimenArchiveTestEntry : public ULimenArchive
{
	GENERATED_BODY()

public:
	/** Replaces this entry's paragraphs for test setup. */
	void SetTestParagraphs(const TArray<FText>& Value) { Paragraphs = Value; }
};

/** Archive subsystem test double that tracks save calls and prevents automatic creation. */
UCLASS(Transient)
class ULimenArchiveTestSubsystem : public ULimenArchiveSubsystem
{
	GENERATED_BODY()

public:
	/** Number of times Save has been called. */
	int32 SaveCalls = 0;
	/** Disables automatic subsystem creation in tests. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override { return false; }
	/** Counts the save and forwards it to the base implementation. */
	virtual void Save() override
	{
		++SaveCalls;
		Super::Save();
	}
	/** Exposes save-data generation for persistence tests. */
	using FLimenStorageSubsystem::GenerateNewSaveData;
	/** Exposes current save data for persistence tests. */
	using FLimenStorageSubsystem::GetCurrentSaveData;
};

/** Dynamic delegate receiver that counts archive-added notifications. */
UCLASS(Transient)
class ULimenArchiveTestObserver : public UObject
{
	GENERATED_BODY()

public:
	/** Number of archive-added events received. */
	int32 Added = 0;
	/** Records an archive-added notification. */
	UFUNCTION()
	void ArchiveAdded(ULimenArchive* Archive) { ++Added; }
};

/** Archive item test actor exposing interaction and archive-class setup. */
UCLASS(Transient)
class ALimenArchiveTestActor : public ALimenArchiveItem
{
	GENERATED_BODY()

public:
	/** Exposes the protected interaction method to automation tests. */
	using ALimenArchiveItem::Interact;
	/** Sets the archive class used by this test item. */
	void SetTestArchiveClass(TSubclassOf<ULimenArchive> Class) { BoundArchiveClass = Class; }
};