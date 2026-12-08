// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HAL/RunnableThread.h"
#include "Stats/Stats.h"

/** @brief Default display durations and colors for on-screen error, warning and log messages. */
namespace ErrorInformation
{
	/** @brief Duration in seconds that error messages stay on screen. */
	constexpr static float ErrorDisplayTime = 10.f;
	/** @brief Text color used for error messages. */
	const static FColor& ErrorTextColor = FColor::Red;
	
	/** @brief Duration in seconds that warning messages stay on screen. */
	constexpr static float WarningDisplayTime = 10.f;
	/** @brief Text color used for warning messages. */
	const static FColor& WarningTextColor = FColor::Yellow;
	
	/** @brief Duration in seconds that log messages stay on screen. */
	constexpr static float LogDisplayTime = 5.f;
	/** @brief Text color used for log messages. */
	const static FColor& LogTextColor = FColor::Green;
}

/** @brief Exit codes returned by Limen threading runnables. */
namespace LimenThreading::ExitCodes
{
	/** @brief The runnable executed successfully. */
	constexpr static uint32 Success = 0;
	
	/** @brief A kill was requested and the runnable stopped early. */
	constexpr static uint32 EarlyStop = 1;

	/** @brief The thread hit an error it cannot recover from. */
	constexpr static uint32 CriticalError = 2;

	/** @brief The thread hit a non-critical error. */
	constexpr static uint32 NonCriticalError = 3;

	/** @brief Something made the operation redundant, so it did nothing. */
	constexpr static uint32 RedundancyWarning = 4;
}

namespace LimenThreading
{
	/**
	 * @brief Builds a human-readable message describing a thread's exit code.
	 * @param Thread The thread that finished.
	 * @param ExitCode One of the LimenThreading::ExitCodes values.
	 * @return Message naming the thread and its exit code.
	 */
	inline FString ConvertExitCodeToString(const FRunnableThread* Thread, const uint8 ExitCode)
	{
		return FString::Printf(TEXT("Thread with name %s returned with exit code %d. See LimenThreading::ExitCodes for details on the error"), *Thread->GetThreadName(), ExitCode);	
	}
}

/** @brief Stats group for vector math operations. */
DECLARE_STATS_GROUP(TEXT("Vector Maths"), STATGROUP_VectorMaths, STATCAT_Advanced);
/** @brief Cycle counter for cone traces performed per channel. */
DECLARE_CYCLE_STAT(TEXT("ConeTraceMultiByChannel"), STAT_ConeTraceMultiByChannel, STATGROUP_VectorMaths);
