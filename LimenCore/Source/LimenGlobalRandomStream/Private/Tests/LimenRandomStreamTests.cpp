#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

namespace
{
	/** @brief Saves and restores the subsystem's shared random stream state around a test. */
	struct FScopedLimenRandomState
	{
		/** @brief Random subsystem whose stream is isolated. */
		ULimenGlobalRandomStreamSubsystem* Subsystem;
		/** @brief Stream state restored when the guard is destroyed. */
		FRandomStream Saved;
		/** @brief Captures the current stream state. */
		explicit FScopedLimenRandomState(ULimenGlobalRandomStreamSubsystem* InSubsystem)
			: Subsystem(InSubsystem)
		{
			Subsystem->WithLockedStream([this](FRandomStream& Stream) { Saved = Stream; });
		}
		/** @brief Restores the captured stream state. */
		~FScopedLimenRandomState()
		{
			Subsystem->WithLockedStream([this](FRandomStream& Stream) { Stream = Saved; });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRandomReproducibilityTest,
	"Limen.GlobalRandomStream.ReproducibilityAndRanges",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenRandomReproducibilityTest::RunTest(const FString& Parameters)
{
	auto* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!TestNotNull(TEXT("Engine random subsystem"), Random)) return false;
	FScopedLimenRandomState Restore(Random);
	Random->SetSeed(7391);
	FRandomStream Reference(7391);
	for (int32 Index = 0; Index < 32; ++Index)
	{
		TestEqual(TEXT("Integer draw matches seeded reference, reversed bounds"), Random->RandomIntRange(9, -4), Reference.RandRange(-4, 9));
		TestEqual(TEXT("Float draw matches seeded reference, reversed bounds"), Random->RandomFloatRange(8.f, -2.f), static_cast<float>(Reference.FRandRange(-2.f, 8.f)));
		const float Fraction = Random->GetFraction();
		TestEqual(TEXT("Fraction matches reference"), Fraction, Reference.GetFraction());
		TestTrue(TEXT("Fraction is half-open unit range"), Fraction >= 0.f && Fraction < 1.f);
	}
	Random->SetSeed(7391);
	const TArray<int32> First = Random->GenerateRandomUniqueNumbers(-3, 3, 7);
	Random->SetSeed(7391);
	const TArray<int32> Second = Random->GenerateRandomUniqueNumbers(3, -3, 7);
	TestTrue(TEXT("Reseeding reproduces unique sequence"), First == Second);
	TSet<int32> Unique;
	for (int32 Value : First)
	{
		Unique.Add(Value);
		TestTrue(TEXT("Unique values stay in bounds"), Value >= -3 && Value <= 3);
	}
	TestEqual(TEXT("Entire inclusive range returned once"), Unique.Num(), 7);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRandomEmptyRequestTest,
	"Limen.GlobalRandomStream.EmptyRequests",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenRandomEmptyRequestTest::RunTest(const FString& Parameters)
{
	auto* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!TestNotNull(TEXT("Engine random subsystem"), Random)) return false;
	FScopedLimenRandomState Restore(Random);
	Random->SetSeed(91);
	TestTrue(TEXT("Zero unique request on singleton is empty"), Random->GenerateRandomUniqueNumbers(5, 5, 0).IsEmpty());
	TestTrue(TEXT("Zero unique request on interval is empty"), Random->GenerateRandomUniqueNumbers(-5, 5, 0).IsEmpty());
	TestTrue(TEXT("Zero nonunique request is empty"), Random->GenerateRandomNumbers(5, 5, 0).IsEmpty());
	TestEqual(TEXT("Singleton unique request"), Random->GenerateRandomUniqueNumbers(5, 5, 1).Num(), 1);
	TestTrue(TEXT("Rejected singleton is empty"), Random->GenerateValidRandomUniqueNumbers(5, 5, 1, [](int32) { return false; }).IsEmpty());
	TestTrue(TEXT("Negative unique request is empty"), Random->GenerateRandomUniqueNumbers(5, 5, -1).IsEmpty());
	TestTrue(TEXT("Negative nonunique request is empty"), Random->GenerateRandomNumbers(5, 5, -1).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRandomFilteredBatchTest,
	"Limen.GlobalRandomStream.FilteredBatches",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenRandomFilteredBatchTest::RunTest(const FString& Parameters)
{
	auto* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!TestNotNull(TEXT("Engine random subsystem"), Random)) return false;
	FScopedLimenRandomState Restore(Random);
	Random->SetSeed(91);
	const TArray<int32> Repeated = Random->GenerateRandomNumbers(5, 5, 8);
	TestEqual(TEXT("Nonunique count may exceed range size"), Repeated.Num(), 8);
	for (int32 Value : Repeated) TestEqual(TEXT("Singleton repetitions stay in range"), Value, 5);
	const TArray<int32> Filtered = Random->GenerateValidRandomNumbers(-2, 2, 12, [](int32 Value) { return Value == -1; });
	TestEqual(TEXT("Nonunique filtering fills the requested batch"), Filtered.Num(), 12);
	for (int32 Value : Filtered) TestEqual(TEXT("Every repeated value satisfies filter"), Value, -1);
	Random->SetSeed(91);
	const TArray<int32> Batch = Random->GenerateRandomNumbers(2, -2, 20);
	Random->SetSeed(91);
	TestTrue(TEXT("Reseeding reproduces nonunique batches"), Batch == Random->GenerateRandomNumbers(-2, 2, 20));
	TestEqual(TEXT("Nonunique multi-value range fills batch"), Batch.Num(), 20);
	for (int32 Value : Batch) TestTrue(TEXT("Nonunique values respect reversed bounds"), Value >= -2 && Value <= 2);

	int32 Calls = 0;
	// The escape makes even the old retry loop finite, without a timing assertion.
	const TArray<int32> Rejected = Random->GenerateValidRandomUniqueNumbers(0, 1, 1,
		[&Calls](int32) { return ++Calls > 64; });
	TestTrue(TEXT("Unsatisfiable unique filter returns empty"), Rejected.IsEmpty());
	TestTrue(TEXT("Each candidate is checked at most once"), Calls <= 2);
	Calls = 0;
	const TArray<int32> Partial = Random->GenerateValidRandomUniqueNumbers(0, 2, 3,
		[&Calls](int32 Value) { return ++Calls > 64 || Value == 1; });
	TestEqual(TEXT("Insufficient eligible values return partial result"), Partial.Num(), 1);
	if (!Partial.IsEmpty()) TestEqual(TEXT("Partial result satisfies filter"), Partial[0], 1);
	TestTrue(TEXT("Insufficient unique filter checks finite population"), Calls <= 3);
	Calls = 0;
	const TArray<int32> RejectedBatch = Random->GenerateValidRandomNumbers(0, 1, 1,
		[&Calls](int32) { return ++Calls > 64; });
	TestTrue(TEXT("Unsatisfiable nonunique filter returns empty"), RejectedBatch.IsEmpty());
	TestTrue(TEXT("Nonunique rejection is bounded"), Calls <= 2);
	Calls = 0;
	const TArray<int32> HugeRejected = Random->GenerateValidRandomUniqueNumbers(MIN_int32, MAX_int32, 1,
		[&Calls](int32) { return ++Calls > 4096; });
	TestTrue(TEXT("Huge rejected range returns empty"), HugeRejected.IsEmpty());
	TestTrue(TEXT("Huge rejected range has a practical attempt bound"), Calls <= 1024);
	TestEqual(TEXT("Oversized unique request returns available population"), Random->GenerateRandomUniqueNumbers(1, 2, 4).Num(), 2);
	return true;
}

#endif