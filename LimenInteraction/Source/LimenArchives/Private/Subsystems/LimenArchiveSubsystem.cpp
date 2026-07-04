// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenArchiveSubsystem.h"

#include "LimenStorageSaveData.h"
#include "Archives/LimenArchive.h"


ULimenArchiveSubsystem::ULimenArchiveSubsystem()
{
	SaveDataName = TEXT("ArchivesData");
	StorageType = EStorageType::Dynamic;
}

bool ULimenArchiveSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!Super::ShouldCreateSubsystem(Outer))
	{
		return false;
	}

	return true;
}

void ULimenArchiveSubsystem::AddArchive(ULimenArchive* NewArchive)
{
	check(IsValid(NewArchive));
	AddItem(NewArchive);
	Save();
	
	NewArchive->OnArchiveRead.AddUObject(this, &ThisClass::Save);
	OnArchiveAdded.Broadcast(NewArchive);
}

void ULimenArchiveSubsystem::AddItem(ULimenStorageItem* NewItem)
{
	Super::AddItem(NewItem);
	
	auto* Archive = CastChecked<ULimenArchive>(NewItem);
	checkf(Archive, TEXT("Only ULimenArchive objects are allowed!"))
	
	Archive->OnArchiveRead.AddUObject(this, &ThisClass::Save);
}
