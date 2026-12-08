// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/LimenSaveObjectInterface.h"
#include "LimenSavesHandler.generated.h"

struct FActorSaveData;
/**
 * @brief Handler that serializes gameplay actors for the save system.
 *
 * This class gathers all actors implementing ILimenSaveObjectInterface,
 * serializes their data (via FActorSaveData) and stores it locally.
 * The SaveGameSubsystem then serializes this handler into a USaveGame object.
 *
 * Key points:
 * - Uses recursive serialization: every UPROPERTY marked with SaveGame inside
 *   this handler (including arrays/maps/structs) will also be serialized.
 * - Only data marked with UPROPERTY(SaveGame) is persisted.
 * - Optional: classes don’t need to implement ILimenSaveObjectInterface,
 *   you can also pull specific data manually and store it here.
 *
 * Note: ILimenSaveObjectInterface methods are sealed (final) —
 * all handlers always allow saving/loading, and DataSaved/DataLoaded
 * callbacks are not meant to be overridden.
 */
UCLASS(Abstract)
class LIMENGAMESAVES_API ULimenSavesHandler : public UObject, public ILimenSaveObjectInterface
{
	GENERATED_BODY()

public:
	/** Returns whether any non-empty deterministic ID occurs more than once in the supplied records. */
	bool DoesListContainDuplicatedDeterministicIds(TArray<FActorSaveData>& InData) const;

#pragma region ILimenSaveObjectInterface

	/** Handlers are eligible for saving by default. */
	virtual bool ShouldSaveData() const override;
	/** Handlers are eligible for loading by default. */
	virtual bool ShouldLoadData() const override;
	/** Interface lifecycle callbacks; the base implementations do nothing. */
	virtual void PreDataSaved() override;
	virtual void PostDataSaved() override;
	virtual void PreDataLoaded() override;
	virtual void PostDataLoaded() override;
	virtual FName GetUniqueDeterministicId() const override;

#pragma endregion

	/** Initializes this handler's world context before collecting world data. */
	virtual bool SaveDataFrom(UWorld* World);
	/** Initializes this handler's world context before applying saved world data. */
	virtual bool LoadDataTo(UWorld* World);

	/** Returns the world assigned by SaveDataFrom or LoadDataTo. */
	virtual UWorld* GetWorld() const override final;

private:
	/** Non-owning context used by UObject world access while handling a save. */
	TWeakObjectPtr<UWorld> WorldContext;

};
