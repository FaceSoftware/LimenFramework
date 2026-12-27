// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenCoreMath.generated.h"

/**
 * @brief Describes a right circular cone used for cone traces and volume queries.
 * Derived values (base center, radius, hypotenuse length, volume) are lazily cached.
 */
struct FConeData
{
	/** @brief Default constructor; produces an invalid (zeroed) cone. */
	FConeData() = default;
	/** @brief Copy constructor. */
	FConeData(const FConeData& Other) = default;
	
	/**
	 * @brief Builds a cone from its apex, orientation, full angle and height.
	 * @param InApex The apex point of the cone.
	 * @param InOrientation Orientation of the cone axis (forward vector points from apex toward the base).
	 * @param InAngle Full angle of the cone in degrees; must be between 0 and 180.
	 * @param InHeight Height of the cone; must be positive.
	 * @return The constructed cone.
	 */
	static FConeData FromAngle(const FVector& InApex, const FQuat& InOrientation, const float InAngle, const float InHeight)
	{
		FConeData Out;
		Out.Apex = InApex;
		Out.Orientation = InOrientation;
		Out.Angle = InAngle;
		Out.Height = InHeight;
		return Out;
	}
	
	/** @brief Default destructor. */
	~FConeData() = default;

	/**
	 * @brief Checks whether the cone parameters are valid.
	 * @return True if the apex is finite, the orientation normalized, the angle within (0, 180) and the height positive.
	 */
	bool IsPossible() const
	{
		return !Apex.ContainsNaN() && Orientation.IsNormalized() &&
			FMath::IsFinite(Angle) && Angle > 0.f && Angle < 180.f &&
			FMath::IsFinite(Height) && Height > 0.f;
	}
	
	/** @brief Returns the apex point of the cone. */
	const FVector& GetApex() const { return Apex; }
	/** @brief Returns the orientation of the cone. */
	const FQuat& GetOrientation() const { return Orientation; }
	/** @brief Returns the full angle of the cone in degrees. */
	float GetAngle() const { return Angle; }
	/** @brief Returns the height of the cone. */
	float GetHeight() const { return Height; }
	/**
	 * @brief Returns the center point of the cone base, computing and caching it on first use.
	 * @return The base center point.
	 */
	const FVector& GetBaseCenterPoint() const
	{
		if (!BaseCenterPoint.IsSet())
		{
			BaseCenterPoint = GetSafeBaseCenterPoint();
		}

		return BaseCenterPoint.GetValue();
	}
	/**
	 * @brief Computes the base center point without caching it.
	 * @return Apex plus the orientation forward vector scaled by the height.
	 */
	FVector GetSafeBaseCenterPoint() const
	{
		return Apex + Orientation.GetForwardVector() * Height;
	}
	
	/**
	 * @brief Returns the length of the cone's hypotenuse (slant height), computing and caching it on first use.
	 * @return The hypotenuse length.
	 */
	float GetHypotenuseLength() const
	{
		if (!HypotenuseLength.IsSet())
		{
			HypotenuseLength = FMath::Sqrt(FMath::Square(GetBaseRadius()) + FMath::Square(GetHeight()));
		}

		return HypotenuseLength.GetValue();
	}
	/**
	 * @brief Returns the cone's volume, computing and caching it on first use.
	 * @return The cone volume.
	 */
	float GetVolume() const
	{
		if (!Volume.IsSet())
		{
			Volume = (1.f / 3.f) * PI * FMath::Square(GetBaseRadius()) * Height;
		}

		return Volume.GetValue();
	}
	/**
	 * @brief Returns the base radius of the cone, computing and caching it on first use.
	 * @return The base radius.
	 */
	float GetBaseRadius() const
	{
		if (!BaseRadius.IsSet())
		{
			BaseRadius = GetRadiusAtHeight(Height);
		}

		return BaseRadius.GetValue();	
	}
	/**
	 * @brief Returns the cone radius at a given distance from the apex along the axis.
	 * @param TestHeight Distance from the apex.
	 * @return The radius at that height.
	 */
	float GetRadiusAtHeight(const float TestHeight) const
	{
		return TestHeight * FMath::Tan(FMath::DegreesToRadians(Angle / 2));
	}
	

private:
	/** @brief The apex point of the cone. */
	FVector Apex = FVector::ZeroVector;
	/** @brief The orientation of the cone. */
	FQuat Orientation = FQuat::Identity;
	/** @brief The full angle of the cone in degrees. */
	float Angle = 0.f;
	/** @brief The height of the cone. */
	float Height = 0.f;
	/** @brief Cached base center point. */
	mutable TOptional<FVector> BaseCenterPoint;
	/** @brief Cached length of the cone's hypotenuse. */
	mutable TOptional<float> HypotenuseLength;
	/** @brief Cached cone volume. */
	mutable TOptional<float> Volume;
	/** @brief Cached base radius. */
	mutable TOptional<float> BaseRadius;

	/** @brief Cached 2D point describing the hypotenuse in local space (height on X, tan of half angle on Y). */
	mutable TOptional<FVector2D> LocalHypotenuseBasePoint;
	
	/**
	 * @brief Returns the cached local-space hypotenuse point, computing it on first use.
	 * @return The local hypotenuse point.
	 */
	const FVector2D& GetLocalHypotenusePoint() const
	{
		if (!LocalHypotenuseBasePoint.IsSet())
		{
			FVector2D HypotenusePoint;
			HypotenusePoint.Y = FMath::Tan(FMath::DegreesToRadians(GetAngle() / 2));
			HypotenusePoint.X = Height;

			LocalHypotenuseBasePoint = HypotenusePoint;
		}

		return LocalHypotenuseBasePoint.GetValue();
	}
};



/**
 * @brief Arbitrary-precision decimal number stored as digit strings.
 * Supports parsing (including scientific notation), arithmetic and comparison
 * without the precision limits of floating point types.
 */
USTRUCT(BlueprintType)
struct LIMENCORE_API FLimenStringNumber
{
	GENERATED_BODY()

public:
	/** @brief Default constructor; represents zero. */
	FLimenStringNumber();
	/**
	 * @brief Parses a number from its string representation.
	 * @param InStr Decimal string, optionally with sign and scientific notation (e.g. "1.25e-3"). Invalid input yields NaN.
	 */
	FLimenStringNumber(const FString& InStr);
	/** @brief Copy constructor. */
	FLimenStringNumber(const FLimenStringNumber& Other);

	/**
	 * @brief Constructs a number from an arithmetic value.
	 * @tparam T Arithmetic type (integral or floating point).
	 * @param InValue Value to convert; floats are printed with full precision (%.17g).
	 */
	template<typename T, typename = typename TEnableIf<TIsArithmetic<T>::Value>::Type>
	FLimenStringNumber(T InValue)
	{
		if constexpr (TIsIntegral<T>::Value)
		{
			FromString(LexToString(InValue));
		}
		else
		{
			FromString(FString::Printf(TEXT("%.17g"), static_cast<double>(InValue)));
		}
	}

	/** @brief Adds another number to this one. */
	FLimenStringNumber operator+(const FLimenStringNumber& Other) const;
	/** @brief Subtracts another number from this one. */
	FLimenStringNumber operator-(const FLimenStringNumber& Other) const;
	/** @brief Multiplies this number by another. */
	FLimenStringNumber operator*(const FLimenStringNumber& Other) const;
	/** @brief Divides this number by another; returns NaN when the divisor is zero. */
	FLimenStringNumber operator/(const FLimenStringNumber& Other) const;

	/** @brief Exact equality comparison of sign and digits. */
	bool operator==(const FLimenStringNumber& Other) const;
	/** @brief Inverse of operator==. */
	bool operator!=(const FLimenStringNumber& Other) const;
	/** @brief Less-than comparison honoring the sign of both operands. */
	bool operator<(const FLimenStringNumber& Other) const;
	/** @brief Greater-than comparison, implemented as Other < *this. */
	bool operator>(const FLimenStringNumber& Other) const;

	/**
	 * @brief Renders the number as a string (e.g. "-12.34").
	 * @return The decimal string representation.
	 */
	FString ToString() const;

private:
	/** @brief Digits before the decimal point. */
	FString IntegerPart = TEXT("0");
	/** @brief Digits after the decimal point. */
	FString DecimalPart = TEXT("");
	/** @brief Whether the number is negative. */
	bool bIsNegative = false;

	/** @brief Parses a string into sign, integer and decimal parts, applying any scientific exponent. */
	void FromString(const FString& InStr);
	/** @brief Trims redundant zeros and clears the sign of zero. */
	void Normalize();

	// Internal utilities
	/** @brief Adds two non-negative digit strings using schoolbook addition with carry. */
	static FString AddStrings(const FString& A, const FString& B);
	/** @brief Subtracts two non-negative digit strings (A >= B) using schoolbook subtraction with borrow. */
	static FString SubtractStrings(const FString& A, const FString& B);
	/** @brief Multiplies two non-negative digit strings using the schoolbook algorithm. */
	static FString MultiplyStrings(const FString& A, const FString& B);
	/**
	 * @brief Long-divides two non-negative digit strings to a fixed number of decimal places.
	 * @param A Dividend digits.
	 * @param B Divisor digits; zero yields "NaN".
	 * @param Precision Number of fractional digits to compute.
	 * @return The quotient as a string, or "NaN" on division by zero.
	 */
	static FString DivideStrings(const FString& A, const FString& B, int32 Precision = 10);

	/** @brief Compares two digit strings of possibly different lengths. */
	static bool IsLessThan(const FString& A, const FString& B);
	/** @brief Pads both decimal strings with trailing zeros so they have equal length. */
	static void AlignDecimals(FString& ADec, FString& BDec);
	/** @brief Removes leading zeros, keeping at least one digit. */
	static FString TrimLeadingZeros(const FString& Str);
	/** @brief Removes trailing zeros after the decimal point, keeping at least one digit. */
	static FString TrimTrailingZeros(const FString& Str);
};