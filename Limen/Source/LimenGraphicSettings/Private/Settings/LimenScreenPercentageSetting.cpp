// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenScreenPercentageSetting.h"


using namespace Limen::ModularSettings;

ULimenScreenPercentageSetting::ULimenScreenPercentageSetting()
{
	DevelopmentName = TEXT("setting_screenpercentage");
	Category = FText::FromString(TEXT("Display"));
	DisplayName = FText::FromString(TEXT("Screen Percentage"));
	Description = FText::FromString(TEXT(""));
	DecimalsDisplayed = 0;
}

void ULimenScreenPercentageSetting::SetDefaults()
{
	Super::SetDefaults();

	ValueRange.Reserve(2);
	ValueRange.Push(50.f);
	ValueRange.Push(100.f);
	DefaultSettingValue = 90.f;
	
	ScreenPercentageSetting = MakeConsoleSetting<float>(TEXT("ScreenPercentage"));
}

void ULimenScreenPercentageSetting::ApplySettingImplementation(bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	ScreenPercentageSetting->AddCVar(TEXT("r.ScreenPercentage"), GetCurrentValue());
	ScreenPercentageSetting->ApplyCVars();
}
