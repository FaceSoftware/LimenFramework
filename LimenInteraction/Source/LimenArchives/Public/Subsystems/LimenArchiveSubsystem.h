// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenStorageSubsystem.h"
#include "LimenArchiveSubsystem.generated.h"


class ULimenArchive;


/** Event broadcast when an archive is registered. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FArchiveEvent, ULimenArchive*, Archive);

/** Stores collected archive entries and saves changes to their read state. */
UCLASS()
class LIMENARCHIVES_API ULimenArchiveSubsystem : public ULimenGameInstanceStorageSubsystem
{
	GENERATED_BODY()

public:
	/** Broadcast when a new archive is registered. */
	UPROPERTY(BlueprintAssignable)
	FArchiveEvent OnArchiveAdded;
	
	/** Creates storage configured for dynamically created archive instances. */
	ULimenArchiveSubsystem();
	/** Determines whether this subsystem should exist for the given outer. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	/** Registers a valid archive once, persists it, and broadcasts its addition. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	void AddArchive(ULimenArchive* NewArchive);

protected:
	/** Adds a storage item and subscribes to archive read notifications. */
	virtual void AddItem(ULimenStorageItem* NewItem) override;

private:
};
