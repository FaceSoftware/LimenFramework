// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Attributes/LimenAttributeBase.h"
#include "Misc/AutomationTest.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	/** @brief Creates an attribute with an unrestricted recharge delay and known value. */
	ULimenAttributeBase* CreateAttribute()
	{
		ULimenAttributeBase* Attribute = NewObject<ULimenAttributeBase>();
		Attribute->SetRechargeDelay(FFloatRange::All());
		Attribute->SetValue(40.f);
		return Attribute;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAttributeValueLimitsTest,
	"Limen.AbilitySystem.Attributes.ValueLimits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAttributeValueLimitsTest::RunTest(const FString& Parameters)
{
	ULimenAttributeBase* Attribute = CreateAttribute();
	Attribute->SetValue(150.f);
	TestEqual(TEXT("SetValue clamps above maximum"), Attribute->GetCurrentValue(), 100.f);
	TestTrue(TEXT("Clamped attribute is full"), Attribute->IsFull());
	Attribute->ModifyValueBy(-150.f);
	TestEqual(TEXT("Negative modification clamps at minimum"), Attribute->GetCurrentValue(), 0.f);
	TestTrue(TEXT("Clamped attribute is empty"), Attribute->IsEmpty());
	Attribute->SetValue(-10.f);
	TestEqual(TEXT("SetValue clamps below minimum"), Attribute->GetCurrentValue(), 0.f);
	Attribute->ModifyValueBy(150.f);
	TestEqual(TEXT("Positive modification clamps at maximum"), Attribute->GetCurrentValue(), 100.f);
	Attribute->FreezeAttribute(true);
	Attribute->Empty();
	Attribute->SetValue(20.f);
	Attribute->ModifyValueBy(-10.f);
	TestEqual(TEXT("Frozen value does not change"), Attribute->GetCurrentValue(), 100.f);
	Attribute->FreezeAttribute(false);
	Attribute->Empty();
	Attribute->Full();
	TestEqual(TEXT("Unfrozen attribute can be filled"), Attribute->GetCurrentValue(), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAttributeModifyMaximumTest,
	"Limen.AbilitySystem.Attributes.ModifyMaximum",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAttributeModifyMaximumTest::RunTest(const FString& Parameters)
{
	ULimenAttributeBase* Attribute = CreateAttribute();
	Attribute->ModifyMaxValueBy(50.f);
	TestEqual(TEXT("Positive delta increases maximum"), Attribute->GetMaxValue(), 150.f);
	TestEqual(TEXT("Increasing maximum preserves current value"), Attribute->GetCurrentValue(), 40.f);
	Attribute->ModifyMaxValueBy(-120.f);
	TestEqual(TEXT("Negative delta decreases maximum"), Attribute->GetMaxValue(), 30.f);
	TestEqual(TEXT("Current value clamps to reduced maximum"), Attribute->GetCurrentValue(), 30.f);
	Attribute->ModifyMaxValueBy(0.f);
	TestEqual(TEXT("Zero delta preserves maximum"), Attribute->GetMaxValue(), 30.f);
	Attribute->ModifyMaxValueBy(-50.f);
	TestEqual(TEXT("Maximum cannot fall below minimum"), Attribute->GetMaxValue(), Attribute->GetMinValue());
	TestEqual(TEXT("Current value follows exhausted capacity"), Attribute->GetCurrentValue(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAttributeModifyMaximumPercentageTest,
	"Limen.AbilitySystem.Attributes.ModifyMaximumPercentage",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAttributeModifyMaximumPercentageTest::RunTest(const FString& Parameters)
{
	ULimenAttributeBase* Attribute = CreateAttribute();
	Attribute->ModifyMaxValuePercentageBy(0.5f);
	TestEqual(TEXT("Percentage increase modifies maximum"), Attribute->GetMaxValue(), 150.f);
	TestEqual(TEXT("Percentage increase preserves current value"), Attribute->GetCurrentValue(), 40.f);
	Attribute->ModifyMaxValuePercentageBy(-0.5f);
	TestEqual(TEXT("Percentage decrease uses updated maximum"), Attribute->GetMaxValue(), 75.f);
	TestEqual(TEXT("In-range current value is preserved"), Attribute->GetCurrentValue(), 40.f);
	Attribute->ModifyMaxValuePercentageBy(0.f);
	TestEqual(TEXT("Zero percentage preserves maximum"), Attribute->GetMaxValue(), 75.f);
	TestEqual(TEXT("Zero percentage preserves current value"), Attribute->GetCurrentValue(), 40.f);
	Attribute->ModifyMaxValuePercentageBy(-2.f);
	TestEqual(TEXT("Percentage reduction cannot make maximum negative"), Attribute->GetMaxValue(), 0.f);
	TestEqual(TEXT("Percentage reduction clamps current value"), Attribute->GetCurrentValue(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAttributeSafeModifyOverflowTest,
	"Limen.AbilitySystem.Attributes.SafeModifyOverflow",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAttributeSafeModifyOverflowTest::RunTest(const FString& Parameters)
{
	ULimenAttributeBase* Attribute = CreateAttribute();
	TestEqual(TEXT("In-range increase has no overflow"), Attribute->SafeModifyValueBy(10.f), 0.f);
	TestEqual(TEXT("In-range increase is applied"), Attribute->GetCurrentValue(), 50.f);
	TestEqual(TEXT("In-range decrease has no overflow"), Attribute->SafeModifyValueBy(-10.f), 0.f);
	TestEqual(TEXT("Upper overflow is the unapplied amount"), Attribute->SafeModifyValueBy(80.f), 20.f);
	TestEqual(TEXT("Upper overflow fills attribute"), Attribute->GetCurrentValue(), 100.f);
	TestEqual(TEXT("Full attribute returns entire increase"), Attribute->SafeModifyValueBy(10.f), 10.f);
	TestEqual(TEXT("Lower overflow is the unapplied magnitude"), Attribute->SafeModifyValueBy(-130.f), 30.f);
	TestEqual(TEXT("Lower overflow empties attribute"), Attribute->GetCurrentValue(), 0.f);
	TestEqual(TEXT("Empty attribute returns entire decrease"), Attribute->SafeModifyValueBy(-10.f), 10.f);
	TestEqual(TEXT("Exact maximum has no overflow"), Attribute->SafeModifyValueBy(100.f), 0.f);
	TestEqual(TEXT("Exact minimum has no overflow"), Attribute->SafeModifyValueBy(-100.f), 0.f);
	TestEqual(TEXT("Zero change has no overflow"), Attribute->SafeModifyValueBy(0.f), 0.f);
	Attribute->SetValue(40.f);
	Attribute->FreezeAttribute(true);
	TestEqual(TEXT("Frozen attribute returns entire unapplied change"), Attribute->SafeModifyValueBy(10.f), 10.f);
	TestEqual(TEXT("Safe modification respects freezing"), Attribute->GetCurrentValue(), 40.f);
	return true;
}

#endif