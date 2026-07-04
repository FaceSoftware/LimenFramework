// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenAntiAliasingSetting.h"

#include "BlueprintLibraries/LimenCoreStatics.h"


using namespace Limen::ModularSettings;

ULimenAntiAliasingSetting::ULimenAntiAliasingSetting()
{
	DevelopmentName = TEXT("setting_antialiasing");
	Category = FText::FromString(TEXT("Graphics"));
	DisplayName = FText::FromString(TEXT("Anti Aliasing Method"));
	Description = FText::FromString(TEXT("Anti-aliasing reduces visual artifacts such as jagged edges by smoothing the transitions between contrasting pixels."));
	
	NONE.Entry = FSelectionSettingEntry(TEXT("Disabled"), TEXT("No Anti-Aliasing"));
	NONE.CVars.Add("r.AntiAliasingMethod", 0);
	
	FXAA.Entry = FSelectionSettingEntry(TEXT("FXAA"), TEXT("Fast Approximate Anti-Aliasing"));
	FXAA.CVars.Add("r.AntiAliasingMethod", 1);
	FXAA.CVars.Add("r.FXAA.Quality", 5);
	
	MSAA.Entry = FSelectionSettingEntry(TEXT("MSAA"), TEXT("Multi-Sample Anti-Aliasing"));
	MSAA.CVars.Add("r.AntiAliasingMethod", 3);
	MSAA.CVars.Add("r.MSAACount", 8);
	
	TAA.Entry = FSelectionSettingEntry(TEXT("TAA"), TEXT("Temporal Anti-Aliasing"));
	TAA.CVars.Add("r.AntiAliasingMethod", 2);
	TAA.CVars.Add("r.TemporalAA.Quality", 2);
	
	TSR.Entry = FSelectionSettingEntry(TEXT("TSR"), TEXT("Temporal Super Resolution"));
	TSR.CVars.Add("r.AntiAliasingMethod", 4);
	TSR.CVars.Add("r.TemporalAA.Quality", 2);
	TSR.CVars.Add("r.TSR.History.R11G11B10", 1);
	TSR.CVars.Add("r.TSR.History.ScreenPercentage", 100);
	TSR.CVars.Add("r.TSR.History.UpdateQuality", 2);
	TSR.CVars.Add("r.TSR.ShadingRejection.Flickering", 1);
	TSR.CVars.Add("r.TSR.RejectionAntiAliasingQuality", 1);
	TSR.CVars.Add("r.TSR.Resurrection", 1);
}

void ULimenAntiAliasingSetting::SetDefaults()
{
	Super::SetDefaults();
	
	PossibleSelections.Reserve(8);
	
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<int32>(NONE.Entry.Id.ToString());
		Setting->AddCVars(NONE.CVars);
		SettingsCVars.Push(Setting);
		PossibleSelections.Push(NONE.Entry);
	}
	
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<int32>(FXAA.Entry.Id.ToString());
		Setting->AddCVars(FXAA.CVars);
		SettingsCVars.Push(Setting);
		PossibleSelections.Push(FXAA.Entry);
	}
	
	if (IsMSAASupported())
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<int32>(MSAA.Entry.Id.ToString());
		Setting->AddCVars(MSAA.CVars);
		SettingsCVars.Push(Setting);
		PossibleSelections.Push(MSAA.Entry);
	}
	
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<int32>(TAA.Entry.Id.ToString());
		Setting->AddCVars(TAA.CVars);
		SettingsCVars.Push(Setting);
		PossibleSelections.Push(TAA.Entry);
	}
	
	{
		const TConsoleSettingPtr Setting = MakeConsoleSetting<int32>(TSR.Entry.Id.ToString());
		Setting->AddCVars(TSR.CVars);
		SettingsCVars.Push(Setting);
		PossibleSelections.Push(TSR.Entry);
	}
	
	DefaultSelectionId = TSR.Entry.Id;
}

void ULimenAntiAliasingSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation();
	
	const FConsoleSettingPtr* ArrayElementPtr = SettingsCVars.FindByPredicate([&] (const FConsoleSettingPtr& Test)
	{
		return Test->GetName() == GetCurrentValue().Id;
	});
	
	checkf(ArrayElementPtr != nullptr, InvalidSelectionApplyAttemptMessage)	
	(*ArrayElementPtr)->ApplyCVars();
}

bool ULimenAntiAliasingSetting::IsMSAASupported() const
{
	static IConsoleVariable* CVarForwardShading = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ForwardShading"));
	return CVarForwardShading && CVarForwardShading->GetInt() != 0;
}
