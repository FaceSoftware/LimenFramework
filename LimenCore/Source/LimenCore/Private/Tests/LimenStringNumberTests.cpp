// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for FLimenStringNumber: parsing, numeric construction and arithmetic/comparison operators. */
#include "Namespaces/LimenCoreMath.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

/** @brief Verifies string parsing including signs, exponents and invalid input yielding NaN. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberParsingTest, "Limen.Core.StringNumber.Parsing",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberParsingTest::RunTest(const FString& Parameters)
{
	const struct
	{
		const TCHAR* Input;
		const TCHAR* Expected;
	} Cases[] = {
		{TEXT("  +00012.3400  "), TEXT("12.34")},
		{TEXT(".0050"), TEXT("0.005")},
		{TEXT("-.5"), TEXT("-0.5")},
		{TEXT("12."), TEXT("12")},
		{TEXT("-000.000"), TEXT("0")},
		{TEXT(""), TEXT("0")},
		{TEXT("1e20"), TEXT("100000000000000000000")},
		{TEXT("1e-20"), TEXT("0.00000000000000000001")},
		{TEXT(" -1.25E+003 "), TEXT("-1250")},
		{TEXT("12.34e-1"), TEXT("1.234")},
		{TEXT("1.234e2"), TEXT("123.4")},
		{TEXT("1e-00002"), TEXT("0.01")},
		{TEXT(".005e+2"), TEXT("0.5")},
		{TEXT("001.2300e0"), TEXT("1.23")},
		{TEXT("-0e-20"), TEXT("0")},
		{TEXT("1e"), TEXT("NaN")},
		{TEXT("1e+"), TEXT("NaN")},
		{TEXT("1e2x"), TEXT("NaN")},
		{TEXT("e2"), TEXT("NaN")},
		{TEXT("1.2.3e1"), TEXT("NaN")},
		{TEXT("1e999999999999999999999"), TEXT("NaN")},
		{TEXT("123456789012345678901234567890.0001"), TEXT("123456789012345678901234567890.0001")}
	};
	for (const auto& Case : Cases)
	{
		TestEqual(FString::Printf(TEXT("Parse '%s'"), Case.Input),
			FLimenStringNumber(FString(Case.Input)).ToString(), FString(Case.Expected));
	}
	TestTrue(TEXT("Default zero equals parsed zero"), FLimenStringNumber() == FLimenStringNumber(FString(TEXT("0"))));
	return true;
}

/** @brief Verifies construction from integral and floating point values without precision loss. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberNumericConstructionTest, "Limen.Core.StringNumber.NumericConstruction",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberNumericConstructionTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("int32 minimum"), FLimenStringNumber(MIN_int32).ToString(), FString(TEXT("-2147483648")));
	TestEqual(TEXT("int32 maximum"), FLimenStringNumber(MAX_int32).ToString(), FString(TEXT("2147483647")));
	TestEqual(TEXT("int64 minimum"), FLimenStringNumber(MIN_int64).ToString(), FString(TEXT("-9223372036854775808")));
	TestEqual(TEXT("int64 maximum"), FLimenStringNumber(MAX_int64).ToString(), FString(TEXT("9223372036854775807")));
	TestEqual(TEXT("uint64 maximum"), FLimenStringNumber(MAX_uint64).ToString(), FString(TEXT("18446744073709551615")));
	TestEqual(TEXT("uint64 zero"), FLimenStringNumber(uint64(0)).ToString(), FString(TEXT("0")));
	TestEqual(TEXT("float fraction"), FLimenStringNumber(-1.25f).ToString(), FString(TEXT("-1.25")));
	TestEqual(TEXT("float promoted without losing precision"), FLimenStringNumber(0.1f).ToString(), FString(TEXT("0.10000000149011612")));
	TestEqual(TEXT("double precision"), FLimenStringNumber(1.2345678901234567).ToString(), FString(TEXT("1.2345678901234567")));
	TestEqual(TEXT("double positive exponent"), FLimenStringNumber(1e20).ToString(), FString(TEXT("100000000000000000000")));
	TestEqual(TEXT("double negative exponent"), FLimenStringNumber(1e-20).ToString(), FString(TEXT("0.0000000000000000000099999999999999995")));
	TestEqual(TEXT("negative floating zero"), FLimenStringNumber(-0.0).ToString(), FString(TEXT("0")));
	return true;
}

/** @brief Verifies addition and subtraction across sign combinations and magnitudes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberAdditionSubtractionTest, "Limen.Core.StringNumber.AdditionSubtraction",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberAdditionSubtractionTest::RunTest(const FString& Parameters)
{
	const struct
	{
		const TCHAR* A;
		const TCHAR* B;
		const TCHAR* Sum;
		const TCHAR* Difference;
	} Cases[] = {
		{TEXT("1.25"), TEXT("2.8"), TEXT("4.05"), TEXT("-1.55")},
		{TEXT("-1.25"), TEXT("-2.8"), TEXT("-4.05"), TEXT("1.55")},
		{TEXT("1.2"), TEXT("-0.35"), TEXT("0.85"), TEXT("1.55")},
		{TEXT("0.19"), TEXT("-0.2"), TEXT("-0.01"), TEXT("0.39")},
		{TEXT("-0.2"), TEXT("0.19"), TEXT("-0.01"), TEXT("-0.39")},
		{TEXT("5.125"), TEXT("-5.125"), TEXT("0"), TEXT("10.25")},
		{TEXT("0"), TEXT("0"), TEXT("0"), TEXT("0")},
		{TEXT("999999999999999999999999.999"), TEXT("0.001"), TEXT("1000000000000000000000000"), TEXT("999999999999999999999999.998")}
	};
	for (const auto& Case : Cases)
	{
		const FLimenStringNumber A{FString(Case.A)};
		const FLimenStringNumber B{FString(Case.B)};
		TestEqual(FString::Printf(TEXT("%s + %s"), Case.A, Case.B), (A + B).ToString(), FString(Case.Sum));
		TestEqual(FString::Printf(TEXT("%s - %s"), Case.A, Case.B), (A - B).ToString(), FString(Case.Difference));
	}
	return true;
}

/** @brief Verifies multiplication including fractional and large-digit cases. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberMultiplicationTest, "Limen.Core.StringNumber.Multiplication",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberMultiplicationTest::RunTest(const FString& Parameters)
{
	const struct
	{
		const TCHAR* A;
		const TCHAR* B;
		const TCHAR* Expected;
	} Cases[] = {
		{TEXT("0.01"), TEXT("0.02"), TEXT("0.0002")},
		{TEXT("-0.001"), TEXT("0.001"), TEXT("-0.000001")},
		{TEXT("-1.25"), TEXT("-8"), TEXT("10")},
		{TEXT("0"), TEXT("-0.002"), TEXT("0")},
		{TEXT("99999999999999999999"), TEXT("9"), TEXT("899999999999999999991")}
	};
	for (const auto& Case : Cases)
	{
		const FLimenStringNumber A{FString(Case.A)};
		const FLimenStringNumber B{FString(Case.B)};
		TestEqual(FString::Printf(TEXT("%s * %s"), Case.A, Case.B), (A * B).ToString(), FString(Case.Expected));
	}
	return true;
}

/** @brief Verifies division, including repeating quotients and NaN on division by zero. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberDivisionTest, "Limen.Core.StringNumber.Division",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberDivisionTest::RunTest(const FString& Parameters)
{
	const struct
	{
		const TCHAR* A;
		const TCHAR* B;
		const TCHAR* Expected;
	} Cases[] = {
		{TEXT("1"), TEXT("0.02"), TEXT("50")},
		{TEXT("1"), TEXT("0.000000000000000000000001"), TEXT("1000000000000000000000000")},
		{TEXT("0.001"), TEXT("100"), TEXT("0.00001")},
		{TEXT("0.01"), TEXT("0.02"), TEXT("0.5")},
		{TEXT("-10"), TEXT("4"), TEXT("-2.5")},
		{TEXT("-10"), TEXT("-4"), TEXT("2.5")},
		{TEXT("0"), TEXT("-0.02"), TEXT("0")},
		{TEXT("1"), TEXT("0"), TEXT("NaN")},
		{TEXT("-1"), TEXT("-000.000"), TEXT("NaN")},
		{TEXT("0"), TEXT("0"), TEXT("NaN")},
		{TEXT("1"), TEXT("3"), TEXT("0.33333333333333333333")},
		{TEXT("0.00000000000000000001"), TEXT("1"), TEXT("0.00000000000000000001")}
	};
	for (const auto& Case : Cases)
	{
		const FLimenStringNumber A{FString(Case.A)};
		const FLimenStringNumber B{FString(Case.B)};
		TestEqual(FString::Printf(TEXT("%s / %s"), Case.A, Case.B), (A / B).ToString(), FString(Case.Expected));
	}
	return true;
}

/** @brief Verifies ordering and equality comparisons over a sorted set of values. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringNumberComparisonTest, "Limen.Core.StringNumber.Comparison",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenStringNumberComparisonTest::RunTest(const FString& Parameters)
{
	const TCHAR* Ordered[] = {
		TEXT("-100000000000000000000"), TEXT("-1.2"), TEXT("-1.19"), TEXT("-0.001"),
		TEXT("0"), TEXT("0.001"), TEXT("1.19"), TEXT("1.2"), TEXT("100000000000000000000")
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Ordered); ++i)
	{
		for (int32 j = 0; j < UE_ARRAY_COUNT(Ordered); ++j)
		{
			const FLimenStringNumber A{FString(Ordered[i])};
			const FLimenStringNumber B{FString(Ordered[j])};
			const FString Label = FString::Printf(TEXT("%s compared with %s"), Ordered[i], Ordered[j]);
			TestEqual(Label + TEXT(" <"), A < B, i < j);
			TestEqual(Label + TEXT(" >"), A > B, i > j);
			TestEqual(Label + TEXT(" =="), A == B, i == j);
			TestEqual(Label + TEXT(" !="), A != B, i != j);
		}
	}
	TestTrue(TEXT("Normalized values compare equal"),
		FLimenStringNumber(FString(TEXT("+001.2000"))) == FLimenStringNumber(FString(TEXT("1.2"))));
	return true;
}

#endif