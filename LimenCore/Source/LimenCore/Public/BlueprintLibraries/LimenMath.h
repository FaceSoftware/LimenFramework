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

/**
 * @brief Axis-aligned directions in 3D space, encoded so that opposite pairs differ by one.
 */
UENUM(BlueprintType)
enum class EDirection3D : uint8
{
	/** @brief No direction. */
	None		= 0u,
	/** @brief Positive X axis direction. */
	Forward		= 1u,
	/** @brief Negative X axis direction; opposite of Forward. */
	Backward	= 2u,
	/** @brief Negative Y axis direction. */
	Left		= 3u,
	/** @brief Positive Y axis direction; opposite of Left. */
	Right		= 4u,
	/** @brief Positive Z axis direction. */
	Up			= 5u,
	/** @brief Negative Z axis direction; opposite of Up. */
	Down		= 6u,

	/** @brief Sentinel marking the end of the valid range; hidden from pickers. */
	MAX UMETA(Hidden),
};

/** @brief All six axis-aligned directions. */
inline static TArray AllDirections = {
	EDirection3D::Forward,
	EDirection3D::Backward,
	EDirection3D::Left,
	EDirection3D::Right,
	EDirection3D::Up,
	EDirection3D::Down
};

/** @brief The four horizontal directions (top-down view), excluding Up and Down. */
inline static TArray TopViewDirections = {
	EDirection3D::Forward,
	EDirection3D::Backward,
	EDirection3D::Left,
	EDirection3D::Right
};

/** @brief The four vertical directions (side view), excluding Forward and Backward. */
inline static TArray SideViewDirections = {
	EDirection3D::Left,
	EDirection3D::Right,
	EDirection3D::Up,
	EDirection3D::Down
};

/**
 * @brief Returns the underlying integer value of a direction.
 * @param Direction Direction to convert.
 * @return The direction's numeric value.
 */
FORCEINLINE static uint8 DirectionAsInt(const EDirection3D Direction)
{
	return static_cast<uint8>(Direction);
}

/**
 * @brief Returns the direction opposite to the given one (Forward <-> Backward, Left <-> Right, Up <-> Down).
 * @param Direction Direction to invert.
 * @return The opposite direction, or None for invalid inputs.
 */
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

/**
 * @brief Maps an orientation to the axis-aligned direction it points at.
 * @param Orientation Rotator to evaluate.
 * @return The matching EDirection3D, or None if the orientation is not axis-aligned.
 */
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

/**
 * @brief Returns the unit vector corresponding to a direction.
 * @param Direction Direction to convert.
 * @return The axis-aligned unit vector, or ZeroVector for None/invalid directions.
 */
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

/**
 * @brief Rotator variant with a custom 16-bit-per-component network serializer (6 bytes on the wire).
 * Use it for replicated rotation properties where bandwidth matters and full FRotator precision is not required.
 */
USTRUCT(meta = (HasNativeMake = "/Script/Engine.KismetMathLibrary.MakeRotator", HasNativeBreak = "/Script/Engine.KismetMathLibrary.BreakRotator"))
struct FRotator_NetQuantize : public FRotator
{
	GENERATED_USTRUCT_BODY()

	/** @brief Default constructor. */
	FRotator_NetQuantize() = default;

	/** @brief Force-init constructor forwarded to FRotator. */
	explicit inline FRotator_NetQuantize(EForceInit E)
		: FRotator(E)
	{}

	/** @brief Constructs from pitch, yaw, and roll in degrees. */
	inline FRotator_NetQuantize(double InPitch, double InYaw, double InRoll)
		: FRotator(InPitch, InYaw, InRoll)
	{}

	/** @brief Copy-constructs from a standard rotator. */
	inline FRotator_NetQuantize(const FRotator& InRot)
		: FRotator(InRot)
	{}

	/** @brief Constructs from a quaternion. */
	inline FRotator_NetQuantize(const FQuat& InQuat)
		: FRotator(InQuat)
	{}

	// Custom 16-bit compressed NetSerializer (6 Bytes on wire)
	/**
	 * @brief Serializes the rotator using the custom compressed format.
	 * @param Ar Archive to serialize to or from.
	 * @param Map Package map associated with the network serialization context.
	 * @param bOutSuccess Set to true when serialization succeeds.
	 * @return True to indicate that the serializer handled the value.
	 */
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess)
	{
		bOutSuccess = true;
		SerializeCompressedShort(Ar);
		return true;
	}
};

/** @brief Enables the custom NetSerialize implementation for FRotator_NetQuantize replication. */
template<>
struct TStructOpsTypeTraits<FRotator_NetQuantize> : public TStructOpsTypeTraitsBase2<FRotator_NetQuantize>
{
	enum
	{
		WithNetSerializer = true,
	};
};


/**
 * @brief Blueprint math function library: rounding, rotation around points, closest-actor queries,
 * cone tracing helpers, and angle utilities.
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
	
	/**
	 * @brief Rounds a floating point number to the nearest value with the specified number of decimals.
	 * @param Value The number to round.
	 * @param NumDecimals The number of decimals to round to.
	 * @return The rounded value.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library", BlueprintPure)
	static float RoundToNearestFloat(const float Value, const uint8 NumDecimals = 2);

	/**
	 * @brief Rotates an actor's location and rotation around a point by the given degrees.
	 * @param Actor Actor to rotate; ignored if null.
	 * @param Point World-space center of rotation.
	 * @param DegreeRotation Degrees to rotate around the axis.
	 * @param Axis Rotation axis; defaults to the Z (up) axis.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static void RotateActorAroundPoint(AActor* Actor, const FVector Point, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	/**
	 * @brief Rotates a controller's pawn around a point, updating both its transform and control rotation.
	 * @param Controller Controller possessing the pawn to rotate.
	 * @param Point World-space center of rotation.
	 * @param DegreeRotation Degrees to rotate around the axis.
	 * @param Axis Rotation axis; defaults to the Z (up) axis.
	 * @return True if the pawn was rotated, false if the controller or its pawn was invalid.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static bool RotatePawnAroundPoint(AController* Controller, const FVector Point, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	/**
	 * @brief Rotates a point around another point and returns the resulting transform (identity rotation, unit scale).
	 * @param Point Point to rotate.
	 * @param RotationCenter Center of rotation.
	 * @param DegreeRotation Degrees to rotate around the axis.
	 * @param Axis Rotation axis; defaults to the Z (up) axis.
	 * @return Transform located at the rotated point.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static FTransform RotatePointAroundPoint(const FVector Point, const FVector RotationCenter, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	/**
	 * @brief Rotates a full transform around a point, preserving its own rotation and scale.
	 * @param TransformToRotate Transform to rotate.
	 * @param RotationCenter Center of rotation.
	 * @param DegreeRotation Degrees to rotate around the axis.
	 * @param Axis Rotation axis; defaults to the Z (up) axis.
	 * @return The rotated transform.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static FTransform RotateTransform(const FTransform TransformToRotate, const FVector RotationCenter, const double DegreeRotation, const FVector Axis = FVector(0.f, 0.f, 1.f));

	/**
	 * @brief Finds the actor closest to a location by actor location distance.
	 * @param Location Reference location.
	 * @param ActorsList Candidate actors; invalid entries are skipped.
	 * @return The closest valid actor, or nullptr if the list was empty.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static AActor* GetClosestActorTo(const FVector& Location, const TArray<AActor*>& ActorsList);

	/**
	 * @brief Finds the closest actor of a given class to a location, measuring distance via its primitive components.
	 * @param Location Reference location.
	 * @param ActorsList Candidate actors; entries not of InClass are skipped.
	 * @param InClass Class the candidates must belong to.
	 * @return The closest matching actor, or nullptr if none qualified.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static AActor* GetClosestActorOfClassTo(const FVector& Location, const TArray<AActor*>& ActorsList, const TSubclassOf<AActor>& InClass);

	/**
	 * @brief Finds the primitive component closest to a location using collision-body distance when available.
	 * @param Location Reference location.
	 * @param ComponentsList Candidate components; invalid entries are skipped.
	 * @param OutClosestDistanceSquared Squared distance from the location to the closest component.
	 * @return The closest valid component, or nullptr if the list was empty.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Math Library")
	static UPrimitiveComponent* GetClosestComponentTo(const FVector& Location, const TArray<UPrimitiveComponent*>& ComponentsList, float& OutClosestDistanceSquared);

	/**
	 * @brief Typed generic version of GetClosestComponentTo that casts the result to ReturnType.
	 * Prefers physics-body distance (GetSquaredDistanceToBody) and falls back to component location distance.
	 * @tparam ReturnType Type to cast the closest component to; must derive from UPrimitiveComponent.
	 * @tparam ArrayClass Component type stored in the list; must derive from UPrimitiveComponent.
	 * @param Location Reference location.
	 * @param ComponentsList Candidate components; invalid entries are skipped.
	 * @param OutClosestDistanceSquared Optional output receiving the squared distance to the closest component.
	 * @return The closest component cast to ReturnType, or nullptr if none was valid.
	 */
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
	
	/**
	 * @brief Sweeps spheres along a cone's axis to collect all actors overlapping the cone volume.
	 * The cone is approximated by a series of sphere sweeps spaced according to TraceResolution;
	 * each actor appears at most once in OutHits.
	 * @param World World performing the sweeps.
	 * @param InConeData Cone geometry (apex, orientation, height, angle); must be valid.
	 * @param ProfileName Collision profile used for the sweeps.
	 * @param OutHits Collected hits, deduplicated per actor.
	 * @param QueryParams Collision query parameters applied to each sweep.
	 * @param ResponseParams Collision response parameters (currently unused by the sweep call).
	 * @param TraceResolution Number of sphere sweeps per unit of cone height; must be finite and positive.
	 * @param bThreadSafe Whether the call may run off the game thread; disables debug drawing when false.
	 * @return True if any sweep produced a blocking hit.
	 */
	static bool ConeTraceMultiByProfile(const UWorld* World, const FConeData& InConeData,
											const FName& ProfileName,
											TArray<FHitResult>& OutHits,
											const FCollisionQueryParams& QueryParams,
											const FCollisionResponseParams& ResponseParams,
											const float TraceResolution,
											const bool bThreadSafe = true);

	/**
	 * @brief Checks whether a double is (within floating point tolerance) a whole number.
	 * @param Test Value to test.
	 * @return True if the value is an integer, false otherwise.
	 */
	static bool IsInteger(const double Test);

	/**
	 * @brief Clamps a value into the [Min, Max) range by wrapping it around when out of bounds.
	 * Useful for cyclic values such as angles or grid coordinates.
	 * @tparam T Arithmetic type.
	 * @param Value Value to wrap.
	 * @param Min Lower bound of the range; must be less than or equal to Max.
	 * @param Max Upper bound of the range (exclusive).
	 * @return The wrapped value inside [Min, Max); returns Min when Min == Max.
	 */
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
	 * @param InRotator Rotator to snap; each component is rounded to the nearest 90 degrees.
	 * @return The snapped rotator.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static FRotator ClampToMajorAxis(const FRotator InRotator);
	/**
	 * @brief Quantizes an angle to the nearest step while keeping it stable inside a hysteresis band.
	 * While the input stays within HysteresisDegrees of the snapped value, that snapped value is held;
	 * once it leaves the band, the raw angle passes through until a new snap zone is entered.
	 * @param AngleDegrees Current angle in degrees.
	 * @param StepDegrees Size of each quantization step.
	 * @param HysteresisDegrees Half-width of the sticky zone around each snap point.
	 * @param LastSnapDegrees In/out value tracking the last snapped output.
	 * @return The snapped angle inside the sticky zone, otherwise the raw input angle.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static float QuantizeWithHysteresis(float AngleDegrees, float StepDegrees, float HysteresisDegrees, float& LastSnapDegrees);

	/**
	 * @brief Computes the signed angle in degrees from one vector to another around an axis.
	 * Both vectors are projected onto the plane perpendicular to the axis first.
	 * @param From Vector the angle is measured from.
	 * @param To Vector the angle is measured to.
	 * @param Axis Rotation axis; positive angles follow its right-hand rule.
	 * @return Signed angle in degrees, in the range (-180, 180].
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category="Limen|Math Library")
	static float SignedAngleAroundAxis(const FVector& From, const FVector& To, const FVector& Axis);
};


namespace Limen::Math
{
	/**
	 * @brief Component-wise near-equality test for vectors using ULP-style tolerance.
	 * @param A First vector.
	 * @param B Second vector.
	 * @param Units Number of decimal digits of precision used as the tolerance.
	 * @return True if all components are nearly equal, false otherwise.
	 */
	FORCEINLINE bool IsNearlyEqualByULP(const FVector& A, const FVector& B, int32 Units = 4)
	{
		return FMath::IsNearlyEqualByULP(A.X, B.X, Units) &&
			   FMath::IsNearlyEqualByULP(A.Y, B.Y, Units) &&
			   FMath::IsNearlyEqualByULP(A.Z, B.Z, Units);
	}
	/**
	 * @brief Near-equality test for quaternions based on their component tolerance.
	 * @param A First quaternion.
	 * @param B Second quaternion.
	 * @param Units Number of decimal digits of precision used as the tolerance.
	 * @return True if the quaternions are nearly equal, false otherwise.
	 */
	FORCEINLINE bool IsNearlyEqualByULP(const FQuat& A, const FQuat& B, int32 Units = 4)
	{
		return A.Equals(B, FMath::Pow(10.f, static_cast<float>(-Units)));
	}
	/**
	 * @brief Component-wise near-equality test for rotators using ULP-style tolerance.
	 * @param A First rotator.
	 * @param B Second rotator.
	 * @param Units Number of decimal digits of precision used as the tolerance.
	 * @return True if all components are nearly equal, false otherwise.
	 */
	FORCEINLINE bool IsNearlyEqualByULP(const FRotator& A, const FRotator& B, int32 Units = 4)
	{
		return FMath::IsNearlyEqualByULP(A.Roll, B.Roll, Units) &&
			   FMath::IsNearlyEqualByULP(A.Pitch, B.Pitch, Units) &&
			   FMath::IsNearlyEqualByULP(A.Yaw, B.Yaw, Units);
	}

	/**
	 * @brief Swaps the X and Y components of a 2D vector.
	 * @tparam T Component type.
	 * @param InVector Vector to swizzle.
	 * @return A copy of the vector with X and Y exchanged.
	 */
	template<typename T>
	FORCEINLINE UE::Math::TVector2<T> SwizzleVector2(const UE::Math::TVector2<T>& InVector)
	{
		UE::Math::TVector2<T> Out;
		Out.X = InVector.Y;
		Out.Y = InVector.X;
		return Out;
	}
	/**
	 * @brief Swaps the X and Y components of an integer 2D vector.
	 * @param InVector Vector to swizzle.
	 * @return A copy of the vector with X and Y exchanged.
	 */
	FORCEINLINE FIntVector2 SwizzleIntVector2(const FIntVector2 InVector)
	{
		FIntVector2 Out;
		Out.X = InVector.Y;
		Out.Y = InVector.X;
		return Out;
	}

	/**
	 * @brief Rounds a value to the specified number of decimal places.
	 * @tparam T Arithmetic type.
	 * @param Value Value to round.
	 * @param NumDecimals Number of decimals to keep.
	 * @return The rounded value; returned unchanged if the scaled result would be non-finite.
	 */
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

	/**
	 * @brief Returns a random float within the range's bounds.
	 * @param Range Range with both lower and upper bounds set.
	 * @return A random value inside the range, or -1 if the range was incomplete (also triggers an ensure).
	 */
	FORCEINLINE float RandRange(const FFloatRange& Range)
	{
		if (!ensureAlways(Range.HasLowerBound() && Range.HasUpperBound()))
		{
			return -1.f;
		}
		
		return FMath::RandRange(Range.GetLowerBoundValue(), Range.GetUpperBoundValue());
	}
	
	/**
	 * @brief Clamps each component of a vector-like type between the corresponding Min and Max components.
	 * @tparam T Supported vector type (FVector2D, FIntVector2, FVector, FIntVector, FVector4, FIntVector4).
	 * @param In Value to clamp.
	 * @param Min Per-component lower bounds.
	 * @param Max Per-component upper bounds.
	 * @return The clamped value.
	 */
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
	
	/**
	 * @brief Clamps an arithmetic value to the bounds of a TRange.
	 * @tparam T Arithmetic type.
	 * @param Value Value to clamp.
	 * @param Range Range providing the lower and upper bounds.
	 * @return The clamped value.
	 */
	template<typename T>
	FORCEINLINE T Clamp(const T& Value, const TRange<T>& Range)
	{
		static_assert(TIsArithmetic<T>::Value, "Unsupported type.");
		return FMath::Clamp<T>(Value, Range.GetLowerBoundValue(), Range.GetUpperBoundValue());
	}
}
