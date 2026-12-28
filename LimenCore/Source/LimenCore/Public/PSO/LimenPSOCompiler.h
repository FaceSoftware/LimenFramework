// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"


/**
 * @brief Singleton that controls shader pipeline cache (PSO) batching for different game contexts.
 */
class LIMENCORE_API FLimenPSOCompiler
{
public:
	/** @brief Contexts that determine how PSO batching is configured. */
	enum class EContext
	{
		/** @brief Loading screen context; batches in fast mode. */
		LoadingScreen,
		/** @brief UI context; batches in background mode. */
		UI,
		/** @brief In-game context; pauses batching to avoid hitches. */
		InGame,
	};
	
	/** @brief Returns the singleton instance, creating it on first use. */
	static FLimenPSOCompiler* Get();
	/** @brief Destructor. */
	~FLimenPSOCompiler();
	
	/**
	 * @brief Starts (or reconfigures) shader pipeline cache batching for the given context.
	 * @param InContext Context deciding the batch mode; InGame pauses batching instead.
	 */
	void StartBatching(const EContext InContext);
	/** @brief Pauses shader pipeline cache batching. */
	void StopBatching();
	/** @return True if shader pipeline cache batching is currently running. */
	bool IsBatchingRunning();

private:
	/** @brief Private constructor; use Get() to obtain the singleton. */
	FLimenPSOCompiler();
};
