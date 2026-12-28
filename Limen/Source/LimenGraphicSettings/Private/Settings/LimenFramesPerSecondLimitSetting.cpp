// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenFramesPerSecondLimitSetting.h"

#include "BlueprintLibraries/LimenMath.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"


ULimenFramesPerSecondLimitSetting::ULimenFramesPerSecondLimitSetting()
{
	Category = FText::FromString(TEXT("Display"));
	DisplayName = FText::FromString(TEXT("FPS Limit"));
	Description = FText::FromString(TEXT("Limits the amount of frames displayed each second. Zero is unlimited."));
	DecimalsDisplayed = 0;
	
	FPSRange.SetLowerBound(FFloatRangeBound::Inclusive(30.f));
	FPSRange.SetUpperBound(FFloatRangeBound::Inclusive(360.f));
}

void ULimenFramesPerSecondLimitSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (FPSRange.IsDegenerate())
	{
		FPSRange.SetLowerBound(FFloatRangeBound::Inclusive(30.f));
		FPSRange.SetUpperBound(FFloatRangeBound::Inclusive(360.f));
	}
	else
	{
		if (!FPSRange.HasLowerBound())
		{
			FPSRange.SetLowerBound(FFloatRangeBound::Inclusive(30.f));
		}
		if (!FPSRange.HasUpperBound())
		{
			FPSRange.SetUpperBound(FFloatRangeBound::Inclusive(360.f));
		}
	}
	
	MinClampRange.SetLowerBound(FFloatRangeBound::Inclusive(0.f));
	MinClampRange.SetUpperBound(FPSRange.GetLowerBound());

	ValueRange.Reserve(2);
	ValueRange.Push(0.f);
	ValueRange.Push(FPSRange.GetUpperBoundValue());

	DefaultSettingValue = 60.f;
}

void ULimenFramesPerSecondLimitSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	
	const float FlooredValue = FMath::Floor(GetCurrentValue());
	const float ClampedValue = Limen::Math::Clamp(FlooredValue, FPSRange);
	const float FinalValue = MinClampRange.Contains(ClampedValue) ? 0.f : ClampedValue;

	GEngine->GetGameUserSettings()->SetFrameRateLimit(FinalValue);
	GEngine->GetGameUserSettings()->ApplySettings(false);
}
