// Copyright Face Software. All Rights Reserved.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/MemoryBase.h"
#include "HAL/MemoryMisc.h"
#include "HAL/PlatformMemory.h"
#include "HAL/UnrealMemory.h"
#include "Misc/AutomationTest.h"

struct FLimenProceduralMemorySample
{
	FGenericMemoryStats Allocator;
	uint64 UsedPhysical = FPlatformMemory::GetStats().UsedPhysical;

	FLimenProceduralMemorySample() { GMalloc->GetAllocatorStats(Allocator); }

	void Report(FAutomationTestBase& Test, const FString& Label) const
	{
		const FLimenProceduralMemorySample After;
		Test.AddInfo(FString::Printf(TEXT("%s ProcessUsedPhysicalBytes before=%llu after=%llu delta=%lld"),
			*Label, static_cast<unsigned long long>(UsedPhysical), static_cast<unsigned long long>(After.UsedPhysical),
			static_cast<long long>(After.UsedPhysical) - static_cast<long long>(UsedPhysical)));
		bool bHasAllocatorStats = false;
		for (const auto& Stat : After.Allocator)
		{
			bHasAllocatorStats = true;
			if (const SIZE_T* Before = Allocator.Find(Stat.Key))
			{
				Test.AddInfo(FString::Printf(TEXT("%s AllocatorStat[%.*s] before=%llu after=%llu delta=%lld"),
					*Label, Stat.Key.Len(), Stat.Key.GetData(), static_cast<unsigned long long>(*Before), static_cast<unsigned long long>(Stat.Value),
					static_cast<long long>(Stat.Value) - static_cast<long long>(*Before)));
			}
		}
		if (!bHasAllocatorStats)
		{
			Test.AddInfo(TEXT("Allocator statistics unavailable from this allocator; retained payload bytes are reported separately."));
		}
	}
};

#endif