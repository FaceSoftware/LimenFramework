// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenFramesPerSecondLimitSetting.h"

#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"


ULimenFramesPerSecondLimitSetting::ULimenFramesPerSecondLimitSetting()
{
	Category = FText::FromString(TEXT("Display"));
	DisplayName = FText::FromString(TEXT("FPS Limit"));
	Description = FText::FromString(TEXT("Limits the amount of frames displayed each second. Zero is unlimited."));
	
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
	
	MinClampRange.SetLowerBound(FFloatRangeBound::Exclusive(0.f));
	MinClampRange.SetUpperBound(FPSRange.GetLowerBound());

	ValueRange.Reserve(2);
	ValueRange.Push(0.f);
	ValueRange.Push(FPSRange.GetUpperBoundValue());

	DefaultSettingValue = 60.f;
}

void ULimenFramesPerSecondLimitSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	float Value = FMath::Floor(GetCurrentValue());
	Value = FMath::Max(0.f, Value);
	
	if (MinClampRange.Contains(Value))
	{
		Value = FPSRange.GetLowerBoundValue();
		SetNewValue(Value);
	}

	GEngine->GetGameUserSettings()->SetFrameRateLimit(Value);
	GEngine->GetGameUserSettings()->ApplySettings(false);
}
