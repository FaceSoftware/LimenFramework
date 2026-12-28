// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for core math: rounding, cones, transforms, angles, directions, string splitting and grid coordinates. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "BlueprintLibraries/LimenMath.h"
#include "BlueprintLibraries/LimenString.h"
#include "GridArray/GridArray.h"
#include "Namespaces/LimenCoreMath.h"

/** @brief Verifies integer/double rounding helpers and large-magnitude edge cases. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenRoundingTest, "Limen.Core.Math.Rounding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::SmokeFilter)

bool FLimenRoundingTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Positive half rounds up"), ULimenMath::RoundToNearestInteger(2.5), int64(3));
	TestEqual(TEXT("Negative fraction rounds down when closer"), ULimenMath::RoundToNearestInteger(-1.8), int64(-2));
	TestEqual(TEXT("Negative half follows Unreal rounding"), ULimenMath::RoundToNearestInteger(-1.5), int64(-1));
	TestEqual(TEXT("Positive decimal precision"), ULimenMath::RoundToNearestDouble(12.345, 2), 12.35);
	TestEqual(TEXT("Negative decimal precision"), ULimenMath::RoundToNearestDouble(-12.346, 2), -12.35);
	TestEqual(TEXT("Zero decimal precision"), ULimenMath::RoundToNearestDouble(2.5, 0), 3.0);
	TestEqual(TEXT("Large decimal count preserves finite input"), ULimenMath::RoundToNearestDouble(1.25, 255), 1.25);
	TestEqual(TEXT("Large magnitude does not overflow scaling"), ULimenMath::RoundToNearestDouble(1.e300, 30), 1.e300);
	TestTrue(TEXT("Large integers are recognized"), ULimenMath::IsInteger(5000000000.0));
	TestFalse(TEXT("Fraction is not an integer"), ULimenMath::IsInteger(1.25));
	return true;
}

/** @brief Verifies FConeData geometry: validity, radii, slant height, volume and orientation. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenConeTest, "Limen.Core.Math.Cone",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenConeTest::RunTest(const FString& Parameters)
{
	TestFalse(TEXT("Default cone is invalid"), FConeData().IsPossible());
	const FConeData Cone = FConeData::FromAngle(FVector::ZeroVector, FQuat::Identity, 90.f, 3.f);
	TestTrue(TEXT("Cone at the origin is valid"), Cone.IsPossible());
	TestEqual(TEXT("Radius at full height"), Cone.GetBaseRadius(), 3.f);
	TestEqual(TEXT("Radius at half height"), Cone.GetRadiusAtHeight(1.5f), 1.5f);
	TestEqual(TEXT("Slant height"), Cone.GetHypotenuseLength(), FMath::Sqrt(18.f));
	TestEqual(TEXT("Volume"), Cone.GetVolume(), 9.f * PI);
	TestEqual(TEXT("Identity orientation points forward"), Cone.GetBaseCenterPoint(), FVector(3, 0, 0));
	TestEqual(TEXT("Uncached base agrees"), Cone.GetSafeBaseCenterPoint(), Cone.GetBaseCenterPoint());
	TestEqual(TEXT("Cached volume is stable"), Cone.GetVolume(), 9.f * PI);
	const FConeData Rotated = FConeData::FromAngle(FVector(10, 20, 30), FRotator(0, 90, 0).Quaternion(), 60.f, 4.f);
	TestTrue(TEXT("Orientation rotates cone axis"), Rotated.GetBaseCenterPoint().Equals(FVector(10, 24, 30)));
	TestFalse(TEXT("Zero angle is invalid"), FConeData::FromAngle(FVector::ZeroVector, FQuat::Identity, 0.f, 3.f).IsPossible());
	TestFalse(TEXT("Negative height is invalid"), FConeData::FromAngle(FVector::ZeroVector, FQuat::Identity, 60.f, -1.f).IsPossible());
	TestFalse(TEXT("Flat cone is invalid"), FConeData::FromAngle(FVector::ZeroVector, FQuat::Identity, 180.f, 3.f).IsPossible());
	return true;
}

/** @brief Verifies rotation of a transform around an offset pivot, preserving scale. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenTransformTest, "Limen.Core.Math.Transform",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenTransformTest::RunTest(const FString& Parameters)
{
	const FVector Pivot(10, 20, 30);
	const FTransform Input(FRotator(20, 30, 40), Pivot + FVector(2, 0, 0), FVector(2, 3, 4));
	const FTransform Result = ULimenMath::RotateTransform(Input, Pivot, 90, FVector::UpVector);
	TestTrue(TEXT("Location rotates about offset pivot"), Result.GetLocation().Equals(Pivot + FVector(0, 2, 0)));
	TestTrue(TEXT("Orientation rotates in world space"), Result.GetRotation().Equals(FRotator(0, 90, 0).Quaternion() * Input.GetRotation()));
	TestEqual(TEXT("Scale is preserved"), Result.GetScale3D(), Input.GetScale3D());
	TestTrue(TEXT("Point and transform rotation agree"), Result.GetLocation().Equals(
		ULimenMath::RotatePointAroundPoint(Input.GetLocation(), Pivot, 90, FVector::UpVector).GetLocation()));
	return true;
}

/** @brief Verifies major-axis clamping and signed angle computation around an axis. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAngleTest, "Limen.Core.Math.Angles",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::SmokeFilter)

bool FLimenAngleTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Near zero snaps to zero"), ULimenMath::ClampToMajorAxis(FRotator(10, -10, 350)).IsNearlyZero());
	TestTrue(TEXT("Major axes snap independently"), ULimenMath::ClampToMajorAxis(FRotator(80, 170, 260)).Equals(FRotator(90, 180, 270)));
	const FVector To(1, 1, 0);
	TestEqual(TEXT("Signed angle is 45 degrees"), ULimenMath::SignedAngleAroundAxis(FVector::ForwardVector, To, FVector::UpVector), 45.f);
	TestEqual(TEXT("Angle ignores vector magnitudes"), ULimenMath::SignedAngleAroundAxis(FVector(3, 0, 7), To * 4, FVector(0, 0, 2)), 45.f);
	TestEqual(TEXT("Reversing axis reverses sign"), ULimenMath::SignedAngleAroundAxis(FVector::ForwardVector, To, -FVector::UpVector), -45.f);
	return true;
}

/** @brief Verifies 3D direction opposites and wrapped clamping behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenDirectionTest, "Limen.Core.Math.Directions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenDirectionTest::RunTest(const FString& Parameters)
{
	for (EDirection3D Direction : AllDirections)
	{
		TestTrue(TEXT("Opposite is involutive"), GetOppositeDirection(GetOppositeDirection(Direction)) == Direction);
		TestEqual(TEXT("Opposite vector is negated"), GetDirectionVector(GetOppositeDirection(Direction)), -GetDirectionVector(Direction));
	}
	TestTrue(TEXT("None has no opposite"), GetOppositeDirection(EDirection3D::None) == EDirection3D::None);
	TestEqual(TEXT("Positive wrap"), ULimenMath::WrappedClamp(12, 0, 10), 2);
	TestEqual(TEXT("Negative wrap"), ULimenMath::WrappedClamp(-2, 0, 10), 8);
	TestEqual(TEXT("Floating wrap"), ULimenMath::WrappedClamp(-0.5, 0.0, 10.0), 9.5);
	TestEqual(TEXT("Single-value integral range"), ULimenMath::WrappedClamp(12, 3, 3), 3);
	TestEqual(TEXT("Single-value floating range"), ULimenMath::WrappedClamp(12.0, 3.0, 3.0), 3.0);
	TestFalse(TEXT("Null controller cannot rotate a pawn"), ULimenMath::RotatePawnAroundPoint(nullptr, FVector::ZeroVector, 90));
	return true;
}

/** @brief Verifies ULimenString::SplitStringAtIndex edge cases (bounds, empty input). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStringTest, "Limen.Core.String.Split",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::SmokeFilter)

bool FLimenStringTest::RunTest(const FString& Parameters)
{
	FString Left, Right;
	ULimenString::SplitStringAtIndex(TEXT("1234x5678"), 4, Left, Right);
	TestEqual(TEXT("Left excludes separator"), Left, FString(TEXT("1234")));
	TestEqual(TEXT("Right excludes separator"), Right, FString(TEXT("5678")));
	ULimenString::SplitStringAtIndex(TEXT("abc"), 0, Left, Right);
	TestTrue(TEXT("First-character split has empty left"), Left.IsEmpty());
	TestEqual(TEXT("First-character split keeps tail"), Right, FString(TEXT("bc")));
	ULimenString::SplitStringAtIndex(TEXT("abc"), 2, Left, Right);
	TestEqual(TEXT("Last-character split keeps prefix"), Left, FString(TEXT("ab")));
	TestTrue(TEXT("Last-character split has empty right"), Right.IsEmpty());
	ULimenString::SplitStringAtIndex(TEXT("x"), 0, Left, Right);
	TestTrue(TEXT("Single character is removed"), Left.IsEmpty() && Right.IsEmpty());
	Left = Right = TEXT("stale");
	ULimenString::SplitStringAtIndex(TEXT(""), 0, Left, Right);
	TestTrue(TEXT("Empty input clears outputs"), Left.IsEmpty() && Right.IsEmpty());
	return true;
}

/** @brief Verifies TGridArray row-major coordinate/index conversion and resize behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridTest, "Limen.Core.Grid.Coordinates",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::SmokeFilter)

bool FLimenGridTest::RunTest(const FString& Parameters)
{
	TGridArray<int32> Grid;
	Grid.Reserve(FIntVector2(3, 2));
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const FIntVector2 Coordinate(Index % 3, Index / 3);
		TestEqual(TEXT("Row-major index"), Grid.CoordinateToIndex(Coordinate), Index);
		TestTrue(TEXT("Row-major coordinate"), Grid.IndexToCoordinate(Index) == Coordinate);
	}
	TGridArray<int32> Copy = Grid;
	Grid.Reserve(FIntVector2(2, 4));
	TestEqual(TEXT("Resize updates width"), Grid.CoordinateToIndex(FIntVector2(1, 3)), 7);
	TestEqual(TEXT("Copy retains its dimensions"), Copy.CoordinateToIndex(FIntVector2(2, 1)), 5);
	Grid.Reserve(FIntVector2(0, 0));
	Grid.Reserve(FIntVector2(1, 1));
	TestTrue(TEXT("Reserve after empty reset"), Grid.IndexToCoordinate(0) == FIntVector2(0, 0));
	return true;
}

#endif