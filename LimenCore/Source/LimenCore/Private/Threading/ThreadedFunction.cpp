// Copyright Face Software. All Rights Reserved.

/** @brief Implementation of FThreadedFunction, the lambda-backed FRunnable used for simple background work. */
#include "Threading/ThreadedFunction.h"

#include "Namespaces/GlobalInfo.h"


/**
 * @brief Initializes the runnable with its work and stop callbacks.
 * @param InFunction Work executed by Run().
 * @param InStopCallback Callback invoked by Stop().
 */
FThreadedFunction::FThreadedFunction(const TFunction<void()>& InFunction, const TFunction<void()>& InStopCallback)
{
	Function = InFunction;
	StopCallback = InStopCallback;
}

/**
 * @brief Executes the stored work and returns the successful exit code.
 * @return LimenThreading::ExitCodes::Success.
 */
uint32 FThreadedFunction::Run()
{
	Function();
	return LimenThreading::ExitCodes::Success;
}

/** @brief Invokes the stored stop callback. */
void FThreadedFunction::Stop()
{
	StopCallback();
}
