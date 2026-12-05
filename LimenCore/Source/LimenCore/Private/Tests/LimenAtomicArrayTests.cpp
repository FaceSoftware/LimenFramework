// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Async/ParallelFor.h"
#include "Misc/AutomationTest.h"
#include "Utils/TAtomicArray.h"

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

#endif