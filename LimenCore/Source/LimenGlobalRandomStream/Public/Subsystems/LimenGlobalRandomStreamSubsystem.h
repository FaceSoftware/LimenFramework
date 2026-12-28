// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Subsystems/EngineSubsystem.h"
#include "LimenGlobalRandomStreamSubsystem.generated.h"


/** Shared reference to the global random stream. */
typedef TSharedRef<FRandomStream, ESPMode::NotThreadSafe> FRandomStreamRef;
/** Optional shared pointer to the global random stream. */
typedef TSharedPtr<FRandomStream, ESPMode::NotThreadSafe> FRandomStreamPtr;

/**
 * @brief Engine subsystem providing a synchronized, globally shared random stream.
 */
UCLASS()
class LIMENGLOBALRANDOMSTREAM_API ULimenGlobalRandomStreamSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	/** @brief Returns the engine's global random stream subsystem. */
	static ULimenGlobalRandomStreamSubsystem* Get()
	{
		return GEngine->GetEngineSubsystem<ULimenGlobalRandomStreamSubsystem>();
	}

	/** @brief Initializes the shared random stream. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Releases the subsystem's random stream state. */
	virtual void Deinitialize() override;

	/** @brief Sets the seed used by subsequent random draws. */
	UFUNCTION(BlueprintCallable)
	void SetSeed(const int32 Seed);

	/** @brief Seeds the stream using the current time. */
	UFUNCTION(BlueprintCallable)
	void SetSeedWithCurrentTime();
	
	/** @brief Returns a shared reference to the underlying stream. */
	UE_DEPRECATED(5.5, "GetGlobalRandomStream() lets the stream escape its lock. Use WithLockedStream() instead.")
	FRandomStreamRef GetGlobalRandomStream();

	/** @brief Invokes the callback while holding the stream lock. The stream reference must not outlive the call. */
	void WithLockedStream(TFunctionRef<void(FRandomStream&)> Callback);
	
	/** @brief Generates a random floating-point value in the stream's default range. */
	float RandomFloat();

	/** @brief Generates a random fraction in the range [0, 1]. */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	float GetFraction();
	/** @brief Generates a random integer between the supplied bounds. */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	int32 RandomIntRange(const int32 RangeStart, const int32 RangeEnd);
	/** @brief Casts a random integer in the supplied bounds to the requested arithmetic type. */
	template <typename T>
	T RandomIntRange(const int32 RangeStart, const int32 RangeEnd)
	{
		return static_cast<T>(RandomIntRange(RangeStart, RangeEnd));
	}
	/** @brief Generates a random floating-point value between the supplied bounds. */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	float RandomFloatRange(const float RangeStart, const float RangeEnd);
	
	/** @brief Generates the requested number of unique random integers in the bounds. */
	UFUNCTION(BlueprintCallable)
	TArray<int32> GenerateRandomUniqueNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count);

	/** @brief Generates the requested number of random integers in the bounds, allowing repeats. */
	UFUNCTION(BlueprintCallable)
	TArray<int32> GenerateRandomNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count);
	
	/** Generates unique valid numbers; returns partial results after exhausting the range or Max(1024, Count * 64) candidate checks. */
	TArray<int32> GenerateValidRandomUniqueNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count, const TFunction<bool(const int32)>& IsNumberValid = [] (const int32) { return true; });

	/** Generates valid numbers with repeats allowed; each bounded draw stops if no valid result is found. */
	TArray<int32> GenerateValidRandomNumbers(const int32 RangeStart, const int32 RangeEnd, const int32 Count, const TFunction<bool(const int32)>& IsNumberValid = [] (const int32) { return true; });

protected:
	
private:
	/** Shared random stream used for all subsystem draws. */
	FRandomStreamPtr GlobalRandomStream;
	/** Guards access to the shared stream while generating values. */
	FCriticalSection RandomStreamSection;


	template <typename T>
	struct  TRange
	{
		static_assert(TIsArithmetic<T>::Value, "T must be an arithmetic type");
		
		/** Normalizes the supplied endpoints into ascending order. */
		TRange(T RangeStart, T RangeEnd)
		{
			Min = FMath::Min(RangeStart, RangeEnd);
			Max = FMath::Max(RangeStart, RangeEnd);
		}

		/** Inclusive lower endpoint. */
		T Min;
		/** Inclusive upper endpoint. */
		T Max;
	};
};
