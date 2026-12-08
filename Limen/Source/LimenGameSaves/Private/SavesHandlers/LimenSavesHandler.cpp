// Copyright Face Software. All Rights Reserved.


#include "SavesHandlers/LimenSavesHandler.h"

#include "LogMacros/LimenLogMacros.h"
#include "SaveGames/LimenSaveData.h"


/** Checks deterministic IDs, warning on missing IDs and failing on duplicates. */
bool ULimenSavesHandler::DoesListContainDuplicatedDeterministicIds(TArray<FActorSaveData>& InData) const
{
	TSet<FName> SeenIds;

	for (const FActorSaveData& Data : InData)
	{
		const FName Id = Data.GetDeterministicId();
		if (Id.IsNone())
		{
			LIMEN_LOG(LogLimen, Warning, this, TEXT("Actor save data missing DeterministicId: %s"), *Data.GetActorName().ToString());
			continue;
		}

		if (SeenIds.Contains(Id))
		{
			LIMEN_LOG(LogLimen, Error, this, TEXT("Duplicate DeterministicId found: %s"), *Id.ToString());
			return true;
		}

		SeenIds.Add(Id);
	}

	return false;
}

/** @copydoc ULimenSavesHandler::ShouldSaveData */
bool ULimenSavesHandler::ShouldSaveData() const
{
	return true;
}

/** @copydoc ULimenSavesHandler::ShouldLoadData */
bool ULimenSavesHandler::ShouldLoadData() const
{
	return true;
}

/** @copydoc ILimenSaveObjectInterface::PreDataSaved */
void ULimenSavesHandler::PreDataSaved()
{
}

/** @copydoc ILimenSaveObjectInterface::PostDataSaved */
void ULimenSavesHandler::PostDataSaved()
{
}

/** @copydoc ILimenSaveObjectInterface::PreDataLoaded */
void ULimenSavesHandler::PreDataLoaded()
{
}

/** @copydoc ILimenSaveObjectInterface::PostDataLoaded */
void ULimenSavesHandler::PostDataLoaded()
{
}

/** @copydoc ILimenSaveObjectInterface::GetUniqueDeterministicId */
FName ULimenSavesHandler::GetUniqueDeterministicId() const
{
	return NAME_None;
}

/** Stores the supplied world as handler context and reports whether it is valid. */
bool ULimenSavesHandler::SaveDataFrom(UWorld* World)
{
	WorldContext = World;
	return WorldContext.IsValid();
}

/** Stores the supplied world as handler context and reports whether it is valid. */
bool ULimenSavesHandler::LoadDataTo(UWorld* World)
{
	WorldContext = World;
	return WorldContext.IsValid();
}

/** Returns the stored context, ensuring it was initialized first. */
UWorld* ULimenSavesHandler::GetWorld() const
{
	ensureMsgf(WorldContext.IsValid(), TEXT("ULimenSavesHandler::GetWorld() called before SaveDataFrom/LoadDataTo set WorldContext."));
	return WorldContext.Get();
}
