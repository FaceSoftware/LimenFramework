// Copyright Face Software. All Rights Reserved.

/** @brief Implementation of FLimenStringNumber: string-based arbitrary-precision decimal arithmetic. */

#include "Namespaces/LimenCoreMath.h"


FLimenStringNumber::FLimenStringNumber()
{
	Normalize();
}

FLimenStringNumber::FLimenStringNumber(const FString& InStr)
{
	FromString(InStr);
}

FLimenStringNumber::FLimenStringNumber(const FLimenStringNumber& Other)
{
	IntegerPart = Other.IntegerPart;
	DecimalPart = Other.DecimalPart;
	bIsNegative = Other.bIsNegative;
}

void FLimenStringNumber::FromString(const FString& InStr)
{
	FString Str = InStr.TrimStartAndEnd();

	bIsNegative = false;
	if (Str.StartsWith("-"))
	{
		bIsNegative = true;
		Str.RightChopInline(1);
	}
	else if (Str.StartsWith("+"))
	{
		Str.RightChopInline(1);
	}

	int32 Exponent = 0;
	const int32 ExponentIndex = Str.Find(TEXT("e"), ESearchCase::IgnoreCase);
	if (ExponentIndex != INDEX_NONE)
	{
		FString ExponentStr = Str.Mid(ExponentIndex + 1);
		const bool bNegativeExponent = ExponentStr.StartsWith(TEXT("-"));
		if (bNegativeExponent || ExponentStr.StartsWith(TEXT("+")))
		{
			ExponentStr.RightChopInline(1);
		}
		bool bValidExponent = !ExponentStr.IsEmpty();
		for (const TCHAR Digit : ExponentStr)
		{
			const int64 NextExponent = static_cast<int64>(Exponent) * 10 + (Digit - '0');
			if (Digit < '0' || Digit > '9' || NextExponent > static_cast<int64>(MAX_int32) - Str.Len() - 2)
			{
				bValidExponent = false;
				break;
			}
			Exponent = static_cast<int32>(NextExponent);
		}
		Str.LeftInline(ExponentIndex);
		bool bHasDigit = false;
		bool bHasDecimalPoint = false;
		for (const TCHAR Digit : Str)
		{
			if (Digit >= '0' && Digit <= '9')
			{
				bHasDigit = true;
			}
			else if (Digit == '.' && !bHasDecimalPoint)
			{
				bHasDecimalPoint = true;
			}
			else
			{
				bValidExponent = false;
			}
		}
		if (!bValidExponent || !bHasDigit)
		{
			Str = TEXT("NaN");
			Exponent = 0;
			bIsNegative = false;
		}
		else if (bNegativeExponent)
		{
			Exponent = -Exponent;
		}
	}

	TArray<FString> Parts;
	Str.ParseIntoArray(Parts, TEXT("."), false);
	IntegerPart = Parts.Num() > 0 ? Parts[0] : TEXT("0");
	DecimalPart = Parts.Num() > 1 ? Parts[1] : TEXT("0");

	Normalize();
	if (Exponent == 0 || (IntegerPart == TEXT("0") && DecimalPart == TEXT("0")))
	{
		return;
	}
	if (Exponent > 0)
	{
		const int32 DigitsToMove = FMath::Min(Exponent, DecimalPart.Len());
		IntegerPart += DecimalPart.Left(DigitsToMove) + FString::ChrN(Exponent - DigitsToMove, '0');
		DecimalPart.RightChopInline(DigitsToMove);
	}
	else
	{
		const int32 DigitsToMove = FMath::Min(-Exponent, IntegerPart.Len());
		DecimalPart = FString::ChrN(-Exponent - DigitsToMove, '0') + IntegerPart.Right(DigitsToMove) + DecimalPart;
		IntegerPart.LeftChopInline(DigitsToMove);
	}
	Normalize();
}

void FLimenStringNumber::Normalize()
{
	IntegerPart = TrimLeadingZeros(IntegerPart);
	DecimalPart = TrimTrailingZeros(DecimalPart);

	if (IntegerPart.IsEmpty()) IntegerPart = TEXT("0");
	if (DecimalPart.IsEmpty()) DecimalPart = TEXT("0");

	if (IntegerPart == TEXT("0") && DecimalPart == TEXT("0"))
	{
		bIsNegative = false;
	}
}

FString FLimenStringNumber::ToString() const
{
	FString Str = bIsNegative ? TEXT("-") : TEXT("");
	Str += IntegerPart;
	if (!DecimalPart.IsEmpty() && DecimalPart != TEXT("0"))
	{
		Str += TEXT(".") + DecimalPart;
	}
	return Str;
}

FString FLimenStringNumber::TrimLeadingZeros(const FString& Str)
{
	int32 i = 0;
	while (i < Str.Len() - 1 && Str[i] == '0') ++i;
	return Str.Mid(i);
}

FString FLimenStringNumber::TrimTrailingZeros(const FString& Str)
{
	int32 i = Str.Len();
	while (i > 1 && Str[i - 1] == '0') --i;
	return Str.Left(i);
}

bool FLimenStringNumber::IsLessThan(const FString& A, const FString& B)
{
	if (A.Len() != B.Len())
		return A.Len() < B.Len();
	return A < B;
}

void FLimenStringNumber::AlignDecimals(FString& ADec, FString& BDec)
{
	int32 MaxLen = FMath::Max(ADec.Len(), BDec.Len());
	ADec = ADec + FString::ChrN(MaxLen - ADec.Len(), '0');
	BDec = BDec + FString::ChrN(MaxLen - BDec.Len(), '0');
}

FString FLimenStringNumber::AddStrings(const FString& A, const FString& B)
{
	FString Result;
	int32 Carry = 0;
	int32 i = A.Len() - 1, j = B.Len() - 1;

	while (i >= 0 || j >= 0 || Carry)
	{
		int32 DigitA = i >= 0 ? A[i--] - '0' : 0;
		int32 DigitB = j >= 0 ? B[j--] - '0' : 0;
		int32 Sum = DigitA + DigitB + Carry;
		Result.InsertAt(0, TCHAR('0' + (Sum % 10)));
		Carry = Sum / 10;
	}

	return Result;
}

FString FLimenStringNumber::SubtractStrings(const FString& A, const FString& B)
{
	FString Result;
	int32 Borrow = 0;
	int32 i = A.Len() - 1, j = B.Len() - 1;

	while (i >= 0)
	{
		int32 DigitA = A[i--] - '0';
		int32 DigitB = j >= 0 ? B[j--] - '0' : 0;
		int32 Sub = DigitA - DigitB - Borrow;

		if (Sub < 0)
		{
			Sub += 10;
			Borrow = 1;
		}
		else
		{
			Borrow = 0;
		}

		Result.InsertAt(0, TCHAR('0' + Sub));
	}

	return TrimLeadingZeros(Result);
}

FString FLimenStringNumber::MultiplyStrings(const FString& A, const FString& B)
{
	TArray<int32> Result;
	Result.AddZeroed(A.Len() + B.Len());

	for (int32 i = A.Len() - 1; i >= 0; --i)
	{
		for (int32 j = B.Len() - 1; j >= 0; --j)
		{
			int32 Mul = (A[i] - '0') * (B[j] - '0');
			int32 p1 = i + j, p2 = i + j + 1;
			int32 Sum = Mul + Result[p2];

			Result[p2] = Sum % 10;
			Result[p1] += Sum / 10;
		}
	}

	FString Out;
	for (int32 Num : Result)
	{
		Out += FString::FromInt(Num);
	}

	return TrimLeadingZeros(Out);
}

FString FLimenStringNumber::DivideStrings(const FString& A, const FString& B, int32 Precision)
{
	const FString Denominator = TrimLeadingZeros(B);
	if (Denominator.IsEmpty() || Denominator == TEXT("0"))
		return "NaN";

	FString Dividend = A + FString::ChrN(Precision, '0'); // shift for decimal
	FString Result;
	FString Current;

	for (int32 i = 0; i < Dividend.Len(); ++i)
	{
		Current += Dividend[i];

		Current = TrimLeadingZeros(Current);
		int32 Count = 0;

		while (!IsLessThan(Current, Denominator))
		{
			Current = SubtractStrings(Current, Denominator);
			++Count;
		}

		Result += FString::FromInt(Count);
	}

	if (Result.Len() <= Precision)
	{
		Result = "0." + FString::ChrN(Precision - Result.Len(), '0') + Result;
	}
	else
	{
		Result.InsertAt(Result.Len() - Precision, '.');
	}

	return TrimTrailingZeros(Result);
}

FLimenStringNumber FLimenStringNumber::operator+(const FLimenStringNumber& Other) const
{
	FString DecA = DecimalPart, DecB = Other.DecimalPart;
	AlignDecimals(DecA, DecB);
	const int32 DecimalCount = DecA.Len();
	const FString A = TrimLeadingZeros(IntegerPart + DecA);
	const FString B = TrimLeadingZeros(Other.IntegerPart + DecB);

	FLimenStringNumber Result;
	FString Magnitude;
	if (bIsNegative == Other.bIsNegative)
	{
		Magnitude = AddStrings(A, B);
		Result.bIsNegative = bIsNegative;
	}
	else if (IsLessThan(A, B))
	{
		Magnitude = SubtractStrings(B, A);
		Result.bIsNegative = Other.bIsNegative;
	}
	else
	{
		Magnitude = SubtractStrings(A, B);
		Result.bIsNegative = bIsNegative;
	}

	if (Magnitude.Len() <= DecimalCount)
	{
		Magnitude = FString::ChrN(DecimalCount + 1 - Magnitude.Len(), '0') + Magnitude;
	}
	Result.IntegerPart = Magnitude.Left(Magnitude.Len() - DecimalCount);
	Result.DecimalPart = Magnitude.Right(DecimalCount);
	Result.Normalize();
	return Result;
}

FLimenStringNumber FLimenStringNumber::operator-(const FLimenStringNumber& Other) const
{
	FLimenStringNumber NegOther = Other;
	NegOther.bIsNegative = !Other.bIsNegative;
	return *this + NegOther;
}

FLimenStringNumber FLimenStringNumber::operator*(const FLimenStringNumber& Other) const
{
	FString A = IntegerPart + DecimalPart;
	FString B = Other.IntegerPart + Other.DecimalPart;
	int32 TotalDecimals = DecimalPart.Len() + Other.DecimalPart.Len();

	FString Mul = MultiplyStrings(A, B);
	if (Mul.Len() <= TotalDecimals)
	{
		Mul = FString::ChrN(TotalDecimals + 1 - Mul.Len(), '0') + Mul;
	}

	FString IntPart = Mul.Left(Mul.Len() - TotalDecimals);
	FString DecPart = Mul.Right(TotalDecimals);

	FLimenStringNumber Result;
	Result.IntegerPart = IntPart.IsEmpty() ? "0" : TrimLeadingZeros(IntPart);
	Result.DecimalPart = TrimTrailingZeros(DecPart);
	Result.bIsNegative = bIsNegative != Other.bIsNegative;
	Result.Normalize();
	return Result;
}

FLimenStringNumber FLimenStringNumber::operator/(const FLimenStringNumber& Other) const
{
	FString DecA = DecimalPart, DecB = Other.DecimalPart;
	AlignDecimals(DecA, DecB);
	const FString ARaw = TrimLeadingZeros(IntegerPart + DecA);
	const FString BRaw = TrimLeadingZeros(Other.IntegerPart + DecB);

	// Matching decimal scales keep the quotient at the requested precision.
	constexpr int32 Precision = 20;
	const FString Div = DivideStrings(ARaw, BRaw, Precision);
	if (Div == TEXT("NaN"))
	{
		return FLimenStringNumber(Div);
	}

	FLimenStringNumber Result(Div);
	Result.bIsNegative = bIsNegative != Other.bIsNegative;
	Result.Normalize();
	return Result;
}

bool FLimenStringNumber::operator==(const FLimenStringNumber& Other) const
{
	return bIsNegative == Other.bIsNegative &&
		   IntegerPart == Other.IntegerPart &&
		   DecimalPart == Other.DecimalPart ;
}

bool FLimenStringNumber::operator!=(const FLimenStringNumber& Other) const
{
	return !(*this == Other);
}

bool FLimenStringNumber::operator<(const FLimenStringNumber& Other) const
{
	// Handle sign
	if (bIsNegative != Other.bIsNegative)
		return bIsNegative;

	// Same sign: compare magnitude
	bool bBothNegative = bIsNegative;
	// compare integer lengths
	if (IntegerPart.Len() != Other.IntegerPart.Len())
		return bBothNegative
			? IntegerPart.Len() > Other.IntegerPart.Len()
			: IntegerPart.Len() < Other.IntegerPart.Len();

	// integer parts equal length
	if (IntegerPart != Other.IntegerPart)
		return bBothNegative
			? IntegerPart > Other.IntegerPart
			: IntegerPart < Other.IntegerPart;

	// compare decimals
	FString DecA = DecimalPart, DecB = Other.DecimalPart;
	AlignDecimals(DecA, DecB);
	if (DecA != DecB)
		return bBothNegative
			? DecA > DecB
			: DecA < DecB;

	return false; // equal
}

bool FLimenStringNumber::operator>(const FLimenStringNumber& Other) const
{
	return Other < *this;
}
