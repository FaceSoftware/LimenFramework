// Copyright Face Software. All Rights Reserved.


#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"


void ULimenGlobalRandomStreamSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	int32 Seed;
#if WITH_EDITOR
	Seed = 0;
#else
	Seed = FDateTime::UtcNow().ToUnixTimestamp() ^ FPlatformTime::Cycles();
#endif

	FScopeLock Lock(&RandomStreamSection);
	GlobalRandomStream = MakeShared<FRandomStream, ESPMode::NotThreadSafe>(Seed);
}

void ULimenGlobalRandomStreamSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void ULimenGlobalRandomStreamSubsystem::SetSeed(const int32 Seed)
{
	FScopeLock Lock(&RandomStreamSection);
	GlobalRandomStream->Initialize(Seed);
}

void ULimenGlobalRandomStreamSubsystem::SetSeedWithCurrentTime()
{
	FScopeLock Lock(&RandomStreamSection);
	GlobalRandomStream->Initialize(NAME_None);
}

FRandomStreamRef ULimenGlobalRandomStreamSubsystem::GetGlobalRandomStream()
{
	FScopeLock Lock(&RandomStreamSection);
	return GlobalRandomStream.ToSharedRef();
}

void ULimenGlobalRandomStreamSubsystem::WithLockedStream(TFunctionRef<void(FRandomStream&)> Callback)
{
	FScopeLock Lock(&RandomStreamSection);
	Callback(*GlobalRandomStream);
}

float ULimenGlobalRandomStreamSubsystem::RandomFloat()
{
	FScopeLock Lock(&RandomStreamSection);
	return GlobalRandomStream->FRand();
}

float ULimenGlobalRandomStreamSubsystem::GetFraction()
{
	FScopeLock Lock(&RandomStreamSection);
	return GlobalRandomStream->GetFraction();
}

int32 ULimenGlobalRandomStreamSubsystem::RandomIntRange(const int32 RangeStart, const int32 RangeEnd)
{
	FScopeLock Lock(&RandomStreamSection);

	const TRange Range(RangeStart, RangeEnd); 
	return GlobalRandomStream->RandRange(Range.Min, Range.Max);
}

float ULimenGlobalRandomStreamSubsystem::RandomFloatRange(const float RangeStart, const float RangeEnd)
{
	FScopeLock Lock(&RandomStreamSection);

	const TRange Range(RangeStart, RangeEnd); 
	return GlobalRandomStream->FRandRange(Range.Min, Range.Max);
}

TArray<int32> ULimenGlobalRandomStreamSubsystem::GenerateRandomUniqueNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count)
{
	const TRange Range(RangeStart, RangeEnd); 
	return GenerateValidRandomUniqueNumbers(Range.Min, Range.Max, Count);
}

TArray<int32> ULimenGlobalRandomStreamSubsystem::GenerateRandomNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count)
{
	const TRange Range(RangeStart, RangeEnd);
	return GenerateValidRandomNumbers(Range.Min, Range.Max, Count);
}

TArray<int32> ULimenGlobalRandomStreamSubsystem::GenerateValidRandomUniqueNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count, const TFunction<bool(const int32)>& IsNumberValid)
{
	const TRange Range(RangeStart, RangeEnd);
	TArray<int32> OutIndexes;
	if (Count <= 0) return OutIndexes;

	int64 Remaining = static_cast<int64>(Range.Max) - Range.Min + 1;
	const int32 TargetCount = static_cast<int32>(FMath::Min<int64>(Count, Remaining));
	OutIndexes.Reserve(TargetCount);
	// Sparse shuffle: visit each candidate at most once without allocating the whole range.
	// Bound predicate work on huge ranges too; exhausted searches return partial results.
	const int64 AttemptLimit = FMath::Min<int64>(Remaining, FMath::Max<int64>(1024, static_cast<int64>(TargetCount) * 64));
	TMap<int64, int64> Swaps;
	for (int64 Attempt = 0; Attempt < AttemptLimit && OutIndexes.Num() < TargetCount; ++Attempt)
	{
		int64 Slot;
		{
			FScopeLock Lock(&RandomStreamSection);
			const double Fraction = static_cast<double>(GlobalRandomStream->GetUnsignedInt()) / 4294967296.0;
			Slot = static_cast<int64>(Fraction * Remaining);
		}
		const int64* Mapped = Swaps.Find(Slot);
		const int64 Candidate = Mapped ? *Mapped : Slot;
		--Remaining;
		const int64* LastMapped = Swaps.Find(Remaining);
		const int64 Last = LastMapped ? *LastMapped : Remaining;
		Swaps.Remove(Remaining);
		if (Slot != Remaining) Swaps.Add(Slot, Last);

		const int32 Number = static_cast<int32>(static_cast<int64>(Range.Min) + Candidate);
		if (IsNumberValid(Number)) OutIndexes.Push(Number);
	}

	return OutIndexes;
}

TArray<int32> ULimenGlobalRandomStreamSubsystem::GenerateValidRandomNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count, const TFunction<bool(const int32)>& IsNumberValid)
{
	TArray<int> OutNumbers;
	if (Count <= 0) return OutNumbers;
	OutNumbers.Reserve(Count);
	
	for (int i = 0; i < Count; i++)
	{
		const TArray<int32> Number = GenerateValidRandomUniqueNumbers(RangeStart, RangeEnd, 1, IsNumberValid);
		if (Number.IsEmpty()) break;
		OutNumbers.Push(Number[0]);
	}

	return OutNumbers;
}
