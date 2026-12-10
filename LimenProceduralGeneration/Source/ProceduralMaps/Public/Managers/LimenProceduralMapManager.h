// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "LimenProceduralMapManager.generated.h"


class ULimenProceduralMap;
class ALimenProceduralMapBuilder;
class UProceduralMapParameters;

/**
 * @brief Actor managing a built procedural map and its world content.
 * Spawned by ALimenProceduralMapBuilder when a map is built; notifies the builder
 * when players enter or complete the map.
 */
UCLASS(Blueprintable)
class PROCEDURALMAPS_API ALimenProceduralMapManager : public AInfo
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when the map has been completed. */
	DECLARE_MULTICAST_DELEGATE(FMapComplete)
	/** @brief Broadcast when a player enters the map. */
	DECLARE_MULTICAST_DELEGATE(FMapEnter)
	
	ALimenProceduralMapManager();

	/**
	 * @brief Called from the map builder class to notify the manager that the map has been built.
	 * Do not call this directly!
	 * @param Map The built map;
	 */
	virtual void MapBuilt(ULimenProceduralMap* Map);

	/** @brief Broadcasts the map complete delegate; invoked by map content logic. */
	virtual void NotifyMapComplete();
	/** @brief Broadcasts the map entered delegate; invoked by map content logic. */
	virtual void NotifyMapEntered();

	/** @return The delegate broadcast when the map is completed. */
	FMapComplete& GetMapCompleteDelegate();
	/** @return The delegate broadcast when a player enters the map. */
	FMapEnter& GetMapEnteredDelegate();
	/**
	 * @brief Returns the gameplay manager acting as this map's builder.
	 * @tparam T Builder class, derived from ALimenProceduralMapBuilder.
	 * @return The builder cast to T, or nullptr if unavailable.
	 */
	template<typename T = ALimenProceduralMapBuilder>
	T* GetMapBuilder()
	{
		static_assert(TIsDerivedFrom<T, ALimenProceduralMapBuilder>::Value);
		auto* Builder = ALimenGameplayManager::GetGameplayManager(
			this, T::StaticClass());
		return Cast<T>(Builder);
	}

	/**
	 * @brief Returns whether the "map completion delegate" was executed more than once.
	 * @return True if the broadcast count is greater than zero, false otherwise.
	 */
	FORCEINLINE bool HasCompletedMap() const { return MapCompleteNotifyCount > 0; }
	/**
	 * @brief Returns whether the "map entered delegate" was executed more than once.
	 * @return True if the broadcast count is greater than zero, false otherwise.
	 */
	FORCEINLINE bool HasEnteredMap() const { return MapEnteredNotifyCount > 0; }

protected:

private:
	/** @brief Internal storage for the map complete delegate. */
	FMapComplete OnMapComplete;
	
	/** @brief Map completion event broadcast count */
	uint16 MapCompleteNotifyCount;
	
	/** @brief Internal storage for the map entered delegate. */
	FMapEnter OnMapEntered;
	
	/** @brief Map enter event broadcast count */
	uint16 MapEnteredNotifyCount;
	
};
