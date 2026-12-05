// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Utils/LimenUtils.h"
#include "Math/MathFwd.h"
#include "LimenMath.generated.h"


struct FCollisionQueryParams;
struct FHitResult;
struct FCollisionResponseParams;
struct FConeData;

UENUM(BlueprintType)
enum class EDirection3D : uint8
{
	None		= 0u,
	Forward		= 1u,
	Backward	= 2u,
	Left		= 3u,
	Right		= 4u,
	Up			= 5u,
	Down		= 6u,

	MAX UMETA(Hidden),
};

inline static TArray AllDirections = {
	EDirection3D::Forward,
	EDirection3D::Backward,
	EDirection3D::Left,
	EDirection3D::Right,
	EDirection3D::Up,
	EDirection3D::Down
};

inline static TArray TopViewDirections = {
	EDirection3D::Forward,
	EDirection3D::Backward,
	EDirection3D::Left,
	EDirection3D::Right
};

inline static TArray SideViewDirections = {
	EDirection3D::Left,
	EDirection3D::Right,
	EDirection3D::Up,
	EDirection3D::Down
};

FORCEINLINE static uint8 DirectionAsInt(const EDirection3D Direction)
{
	return static_cast<uint8>(Direction);
}

FORCEINLINE static EDirection3D GetOppositeDirection(const EDirection3D Direction)
{
	if (Direction == EDirection3D::None || Direction >= EDirection3D::MAX)
	{
		return EDirection3D::None;
	}
	const uint8 DirectionValue = DirectionAsInt(Direction);
	const bool bIsEven = DirectionValue % 2u == 0.f;
	const uint8 Result = bIsEven ? DirectionValue - 1 : DirectionValue + 1;
	return static_cast<EDirection3D>(Result);
}

FORCEINLINE static EDirection3D GetDirectionFromOrientation(const FRotator& Orientation)
{
	const FVector Direction = Orientation.Vector();
	
	EDirection3D Result = EDirection3D::None;
	if (Direction.Equals(FVector::ForwardVector))
	{
		Result = EDirection3D::Forward;
	}
	else if (Direction.Equals(FVector::BackwardVector))
	{
		Result = EDirection3D::Backward;
	}
	else if (Direction.Equals(FVector::RightVector))
	{
		Result = EDirection3D::Right;
	}
	else if (Direction.Equals(FVector::LeftVector))
	{
		Result = EDirection3D::Left;
	}
	else if (Direction.Equals(FVector::UpVector))
	{
		Result = EDirection3D::Up;
	}
	else if (Direction.Equals(FVector::DownVector))
	{
		Result = EDirection3D::Down;
	}
	
	return Result;
}

FORCEINLINE static FVector GetDirectionVector(const EDirection3D Direction)
{	
	switch (Direction)
	{
	case EDirection3D::Forward: return FVector::ForwardVector;
	case EDirection3D::Backward: return FVector::BackwardVector;
	case EDirection3D::Left: return FVector::LeftVector;
	case EDirection3D::Right: return FVector::RightVector;
	case EDirection3D::Up:	return FVector::UpVector;
	case EDirection3D::Down: return FVector::DownVector;
	default: break;
	}
	return FVector::ZeroVector;
}

USTRUCT(meta = (HasNativeMake = "/Script/Engine.KismetMathLibrary.MakeRotator", HasNativeBreak = "/Script/Engine.KismetMathLibrary.BreakRotator"))
struct FRotator_NetQuantize : public FRotator
{
	GENERATED_USTRUCT_BODY()

	FRotator_NetQuantize() = default;

	explicit inline FRotator_NetQuantize(EForceInit E)
		: FRotator(E)
	{}

	inline FRotator_NetQuantize(double InPitch, double InYaw, double InRoll)
		: FRotator(InPitch, InYaw, InRoll)
	{}

	inline FRotator_NetQuantize(const FRotator& InRot)
		: FRotator(InRot)
	{}

	inline FRotator_NetQuantize(const FQuat& InQuat)
		: FRotator(InQuat)
	{}

	// Custom 16-bit compressed NetSerializer (6 Bytes on wire)
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
	{
		bOutSuccess = true;
		SerializeCompressedShort(Ar);
		return true;
	}
};

template<>
struct TStructOpsTypeTraits<FRotator_NetQuantize> : public TStructOpsTypeTraitsBase2<FRotator_NetQuantize>
{
	enum
	{
		WithNetSerializer = true,
	};
};


/**
 * 
 */
UCLASS()
class LIMENCORE_API ULimenMath : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * @brief Rounds a floating point number to the nearest integer value (2.5 == 3 and -1.1 == -1)
	 * @param Value The value to round to.
	 * @return The rounded value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library", BlueprintPure)
	static int64 RoundToNearestInteger(const double Value);

	/**
	 * @brief Rounds a floating point number to the nearest value specified number of decimals.
	 * @param Value The number to round.
	 * @param NumDecimals The number of decimals to round to.
	 * @return The rounded value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library", BlueprintPure)
	static double RoundToNearestDouble(const double Value, const uint8 NumDecimals = 2);
	
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library", BlueprintPure)
	static float RoundToNearestFloat(const float Value, const uint8 NumDecimals = 2);

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static void RotateActorAroundPoint(AActor* Actor, const FVector Point, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static bool RotatePawnAroundPoint(AController* Controller, const FVector Point, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));
	
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static FTransform RotatePointAroundPoint(const FVector Point, const FVector RotationCenter, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static FTransform RotateTransform(const FTransform TransformToRotate, const FVector RotationCenter, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static AActor* GetClosestActorTo(const FVector& Location, const TArray<AActor*>& ActorsList);

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static AActor* GetClosestActorOfClassTo(const FVector& Location, const TArray<AActor*>& ActorsList, const TSubclassOf<AActor>& InClass);

	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static UPrimitiveComponent* GetClosestComponentTo(const FVector& Location, const TArray<UPrimitiveComponent*>& ComponentsList, float& OutClosestDistanceSquared);
	
	template<typename ReturnType, typename ArrayClass>
	static ReturnType* GetClosestComponentTo(const FVector& Location, const TArray<ArrayClass*>& ComponentsList, float* OutClosestDistanceSquared = nullptr)
	{
		static_assert(TIsDerivedFrom<ArrayClass, UPrimitiveComponent>::Value);
		
		float ClosestDistance = TNumericLimits<float>::Max();
		ArrayClass* ClosestComponent = nullptr;
		
		for (ArrayClass* Test : ComponentsList)
		{
			if (!IsValid(Test)) { continue; }
			float CurrentDistance = -1.f;
			FVector ClosestPoint;
			const FBodyInstance* BodyInst = Test->GetBodyInstance();
			if (BodyInst == nullptr || !BodyInst->GetSquaredDistanceToBody(Location, CurrentDistance, ClosestPoint))
			{
				CurrentDistance = FVector::DistSquared(Location, Test->GetComponentLocation());
			}

			if (CurrentDistance < ClosestDistance)
			{
				ClosestDistance = CurrentDistance;
				ClosestComponent = Test;
			}
		}
		
		if (OutClosestDistanceSquared) { *OutClosestDistanceSquared = ClosestDistance; }
		return Cast<ReturnType>(ClosestComponent);
	}
	
	static bool ConeTraceMultiByProfile(const UWorld* World, const FConeData& InConeData,
											const FName& ProfileName,
											TArray<FHitResult>& OutHits,
											const FCollisionQueryParams& QueryParams,
											const FCollisionResponseParams& ResponseParams,
											const float TraceResolution,
											const bool bThreadSafe = true);

	static bool IsInteger(const double Test);

	template<typename T>
	static T WrappedClamp(T Value, T Min, T Max)
	{
		static_assert(TIsArithmetic<T>::Value);
		check(Min <= Max);

		if (Min == Max)
		{
			return Min;
		}
		T Range = Max - Min;
		
		if constexpr (TIsFloatingPoint<T>::Value)
		{
			T Remainder = FMath::Fmod(Value - Min, Range);
			return Min + FMath::Fmod(Remainder + Range, Range);
		}
		else
		{
			return Min + ((Value - Min) % Range + Range) % Range;
		}
	}
	
	/**
	 * @brief Clamp a rotator to the nearest major axis (10deg = 0deg; 150deg == 180deg).
	 * @param InRotator 
	 * @return 
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static FRotator ClampToMajorAxis(const FRotator InRotator);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static float QuantizeWithHysteresis(float AngleDegrees, float StepDegrees, float HysteresisDegrees, float& LastSnapDegrees);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static float SignedAngleAroundAxis(const FVector& From, const FVector& To, const FVector& Axis);
};


namespace Limen::Math
{
	FORCEINLINE bool IsNearlyEqualByULP(const FVector& A, const FVector& B, int32 Units = 4)
	{
		return FMath::IsNearlyEqualByULP(A.X, B.X, Units) &&
			   FMath::IsNearlyEqualByULP(A.Y, B.Y, Units) &&
			   FMath::IsNearlyEqualByULP(A.Z, B.Z, Units);
	}
	FORCEINLINE bool IsNearlyEqualByULP(const FQuat& A, const FQuat& B, int32 Units = 4)
	{
		return A.Equals(B, FMath::Pow(10.f, static_cast<float>(-Units)));
	}
	FORCEINLINE bool IsNearlyEqualByULP(const FRotator& A, const FRotator& B, int32 Units = 4)
	{
		return FMath::IsNearlyEqualByULP(A.Roll, B.Roll, Units) &&
			   FMath::IsNearlyEqualByULP(A.Pitch, B.Pitch, Units) &&
			   FMath::IsNearlyEqualByULP(A.Yaw, B.Yaw, Units);
	}
	
	template<typename T>
	FORCEINLINE UE::Math::TVector2<T> SwizzleVector2(const UE::Math::TVector2<T>& InVector)
	{
		UE::Math::TVector2<T> Out;
		Out.X = InVector.Y;
		Out.Y = InVector.X;
		return Out;
	}
	FORCEINLINE FIntVector2 SwizzleIntVector2(const FIntVector2 InVector)
	{
		FIntVector2 Out;
		Out.X = InVector.Y;
		Out.Y = InVector.X;
		return Out;
	}
	
	template<typename T>
	FORCEINLINE T RoundToNearestDecimal(const T Value, const uint8 NumDecimals = 2)
	{
		static_assert(TIsArithmetic<T>::Value);
		
		const double FloatingPointValue = static_cast<double>(Value);
		const double Multiplier = FMath::Pow(10.0f, static_cast<double>(NumDecimals));
		if (!FMath::IsFinite(FloatingPointValue * Multiplier))
		{
			return Value;
		}
		const double RoundedNumber = FMath::RoundToDouble(FloatingPointValue * Multiplier);
		return static_cast<T>(RoundedNumber / Multiplier);
	}

	FORCEINLINE float RandRange(const FFloatRange& Range)
	{
		if (!ensureAlways(Range.HasLowerBound() && Range.HasUpperBound()))
		{
			return -1.f;
		}
		
		return FMath::RandRange(Range.GetLowerBoundValue(), Range.GetUpperBoundValue());
	}
	
	template<typename T>
	FORCEINLINE T ClampAxis(const T& In, T Min, T Max)
	{
		if constexpr (std::is_same_v<T, FVector2D>)
		{
			FVector2D Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			return Result;
		}
		else if constexpr (std::is_same_v<T, FIntVector2>)
		{
			FIntVector2 Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			return Result;
		}
		else if constexpr (std::is_same_v<T, FVector>)
		{
			FVector Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			Result.Z = FMath::Clamp(In.Z, Min.Z, Max.Z);
			return Result;
		}
		else if constexpr (std::is_same_v<T, FIntVector>)
		{
			FIntVector Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			Result.Z = FMath::Clamp(In.Z, Min.Z, Max.Z);
			return Result;
		}
		else if constexpr (std::is_same_v<T, FVector4>)
		{
			FVector4 Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			Result.Z = FMath::Clamp(In.Z, Min.Z, Max.Z);
			Result.W = FMath::Clamp(In.W, Min.W, Max.W);
			return Result;
		}
		else if constexpr (std::is_same_v<T, FIntVector4>)
		{
			FIntVector4 Result;
			Result.X = FMath::Clamp(In.X, Min.X, Max.X);
			Result.Y = FMath::Clamp(In.Y, Min.Y, Max.Y);
			Result.Z = FMath::Clamp(In.Z, Min.Z, Max.Z);
			Result.W = FMath::Clamp(In.W, Min.W, Max.W);
			return Result;
		}
		else
		{
			static_assert(TAlwaysFalse<T>::value, "Unsupported type.");
			return T();
		}
	}
	
	template<typename T>
	FORCEINLINE T Clamp(const T& Value, const TRange<T>& Range)
	{
		static_assert(TIsArithmetic<T>::Value, "Unsupported type.");
		return FMath::Clamp<T>(Value, Range.GetLowerBoundValue(), Range.GetUpperBoundValue());
	}
}
