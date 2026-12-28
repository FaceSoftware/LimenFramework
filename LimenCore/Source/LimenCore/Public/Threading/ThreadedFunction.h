// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "HAL/Runnable.h"

/**
 * @brief Wraps a lambda in an FRunnable so it can be executed on a background thread.
 */
class LIMENCORE_API FThreadedFunction final : public FRunnable
{
public:
	/**
	 * @brief Stores the work to run and an optional stop callback.
	 * @param InFunction The function executed on the thread.
	 * @param InStopCallback Invoked when the thread is stopped; defaults to a no-op.
	 */
	explicit FThreadedFunction(const TFunction<void()>& InFunction, const TFunction<void()>& InStopCallback = [] {} );
    /** @brief Default destructor. */
    virtual ~FThreadedFunction() override = default;
    /** @brief Executes the stored function and reports LimenThreading::ExitCodes::Success. */
    virtual uint32 Run() override;
	/** @brief Invokes the stop callback. */
	virtual void Stop() override;

private:
	/** @brief The work executed by Run(). */
	TFunction<void()> Function;
	/** @brief Callback invoked when the thread is stopped. */
	TFunction<void()> StopCallback;
};
