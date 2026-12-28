// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** @brief Static helpers for creating runnable threads. */
class FThreadingStatics
{
public:
	/**
	 * @brief Creates a thread that executes the given runnable.
	 * @param InRunnable The runnable to execute on the new thread.
	 * @param ThreadName Name assigned to the created thread.
	 * @param Priority Scheduling priority of the thread.
	 * @param InStackSize Stack size in bytes; 0 uses the platform default.
	 * @return Unique pointer owning the created thread.
	 */
	static TUniquePtr<FRunnableThread> MakeRunnableThread(const TSharedRef<FRunnable>& InRunnable, const TCHAR* ThreadName, EThreadPriority Priority = TPri_Normal, uint32 InStackSize = 0)
	{
		auto* Thread = FRunnableThread::Create(InRunnable.ToSharedPtr().Get(), ThreadName, InStackSize, Priority);
		return TUniquePtr<FRunnableThread>(Thread);
	}
};
