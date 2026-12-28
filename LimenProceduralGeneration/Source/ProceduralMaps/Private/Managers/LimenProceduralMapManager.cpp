// Copyright Face Software. All Rights Reserved.


// Implementation of ALimenProceduralMapManager: broadcasts the map entered/complete delegates.

#include "Managers/LimenProceduralMapManager.h"


ALimenProceduralMapManager::ALimenProceduralMapManager() : MapCompleteNotifyCount(0u), MapEnteredNotifyCount(0u)
{
}

/** @brief Receives notification that the map's world content has been built. @param Map The built map data. */
void ALimenProceduralMapManager::MapBuilt(ULimenProceduralMap* Map)
{
	check(Map != nullptr);
}

/** @brief Broadcasts the map-complete notification. */
void ALimenProceduralMapManager::NotifyMapComplete()
{
	MapCompleteNotifyCount++;
	OnMapComplete.Broadcast();
}

/** @brief Broadcasts the map-entered notification. */
void ALimenProceduralMapManager::NotifyMapEntered()
{
	MapEnteredNotifyCount++;
	OnMapEntered.Broadcast();
}

/** @return The map-complete delegate. */
ALimenProceduralMapManager::FMapComplete& ALimenProceduralMapManager::GetMapCompleteDelegate()
{
	return OnMapComplete;
}

/** @return The map-entered delegate. */
ALimenProceduralMapManager::FMapEnter& ALimenProceduralMapManager::GetMapEnteredDelegate()
{
	return OnMapEntered;
}
