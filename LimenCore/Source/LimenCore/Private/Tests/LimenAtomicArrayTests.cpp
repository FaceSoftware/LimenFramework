// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for TAtomicArray under concurrent insert, snapshot and removal workloads. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Async/ParallelFor.h"
#include "Misc/AutomationTest.h"
#include "Utils/TAtomicArray.h"
#include <atomic>

/** @brief Stresses TAtomicArray with parallel inserts, snapshots and removals; verifies no values are lost or duplicated. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAtomicArrayConcurrentTest, "Limen.Core.AtomicArray.ConcurrentInsertAndSnapshot",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAtomicArrayConcurrentTest::RunTest(const FString& Parameters)
{
	TAtomicArray<int32> Values;
	constexpr int32 Count = 2048;
	ParallelFor(Count, [&Values](int32 Index)
	{
		Values.Insert(Index);
		if (Index % 17 == 0) { const TArray<int32> Snapshot = Values.Copy(); }
		if (Index % 31 == 0) { Values.RemoveInvalid(); }
	});
	TArray<int32> Snapshot = Values.Copy();
	Snapshot.Sort();
	if (!TestEqual(TEXT("No inserts lost under contention"), Snapshot.Num(), Count)) { return false; }
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (!TestEqual(TEXT("Every inserted value occurs exactly once"), Snapshot[Index], Index)) { return false; }
	}
	ParallelFor(Count, [&Values](int32) { Values.PopAt(0); });
	TestTrue(TEXT("Concurrent removal drains the array"), Values.Copy().IsEmpty());
	TestEqual(TEXT("A copied snapshot is independent of later mutations"), Snapshot.Num(), Count);
	return true;
}

/** @brief Sustained multi-producer contention test; validates snapshots and removals across many rounds. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAtomicArraySustainedTest, "LimenStress.Core.AtomicArray.SustainedContention",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::StressFilter)

bool FLimenAtomicArraySustainedTest::RunTest(const FString& Parameters)
{
	constexpr int32 Rounds = 32;
	constexpr int32 OperationsPerProducer = 512;
	for (int32 Producers : {2, 4, 8})
	{
		TAtomicArray<int32> Values;
		std::atomic<int32> InvalidSnapshots{0};
		int64 SnapshotCount = 0;
		const double Start = FPlatformTime::Seconds();
		for (int32 Round = 0; Round < Rounds; ++Round)
		{
			const int32 Count = Producers * OperationsPerProducer;
			ParallelFor(Producers, [&Values, &InvalidSnapshots, Count](int32 Producer)
			{
				for (int32 Index = 0; Index < OperationsPerProducer; ++Index)
				{
					Values.Insert(Producer * OperationsPerProducer + Index);
					if (Index % 16 == 0)
					{
						const TArray<int32> Snapshot = Values.Copy();
						TSet<int32> Unique;
						for (int32 Value : Snapshot)
						{
							if (Value < 0 || Value >= Count || Unique.Contains(Value)) ++InvalidSnapshots;
							Unique.Add(Value);
						}
					}
					if (Index % 64 == 0) Values.RemoveInvalid();
				}
			}, EParallelForFlags::Unbalanced);
			SnapshotCount += Producers * (OperationsPerProducer / 16);
			TArray<int32> Snapshot = Values.Copy();
			Snapshot.Sort();
			if (!TestEqual(TEXT("Every sustained round retains all inserts"), Snapshot.Num(), Count)) return false;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				if (!TestEqual(TEXT("No values lost or duplicated"), Snapshot[Index], Index)) return false;
			}
			std::atomic<int64> RemovedSum{0};
			std::atomic<int32> RemovedHits[8 * OperationsPerProducer]{};
			ParallelFor(Producers, [&Values, &RemovedSum, &RemovedHits, &InvalidSnapshots, Count](int32)
			{
				for (int32 Index = 0; Index < OperationsPerProducer; ++Index)
				{
					const int32 Removed = Values.PopAt(0);
					RemovedSum.fetch_add(Removed);
					if (Removed >= 0 && Removed < Count) ++RemovedHits[Removed];
					else ++InvalidSnapshots;
					if (Index % 16 == 0)
					{
						for (int32 Value : Values.Copy()) if (Value < 0 || Value >= Count) ++InvalidSnapshots;
					}
				}
			}, EParallelForFlags::Unbalanced);
			SnapshotCount += Producers * (OperationsPerProducer / 16);
			TestEqual(TEXT("Concurrent removal returns every inserted value"), RemovedSum.load(), int64(Count) * (Count - 1) / 2);
			TestTrue(TEXT("Each round fully drains"), Values.Copy().IsEmpty());
			TestEqual(TEXT("Saved snapshot survives concurrent removals"), Snapshot.Num(), Count);
			for (int32 Index = 0; Index < Count; ++Index)
			{
				if (!TestEqual(TEXT("Every value removed exactly once"), RemovedHits[Index].load(), 1)
					|| !TestEqual(TEXT("Saved snapshot content remains independent"), Snapshot[Index], Index)) return false;
			}
		}
		TestEqual(TEXT("Contended copies remain valid snapshots"), InvalidSnapshots.load(), 0);
		AddInfo(FString::Printf(TEXT("producers=%d rounds=%d inserts=%d pops=%d contended_snapshots=%lld elapsed_ms=%.3f; ParallelFor concurrency is platform-dependent"),
			Producers, Rounds, Producers * OperationsPerProducer * Rounds, Producers * OperationsPerProducer * Rounds,
			SnapshotCount, (FPlatformTime::Seconds() - Start) * 1000.0));
	}
	return true;
}

#endif