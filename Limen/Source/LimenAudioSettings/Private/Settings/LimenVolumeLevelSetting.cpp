// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenVolumeLevelSetting.h"

#include "FMODStudioModule.h"
#include "fmod_errors.h"
#include "fmod_studio.hpp"
#include "LogMacros/LimenLogMacros.h"
#include "Sound/SoundClass.h"


ULimenVolumeLevelSetting::ULimenVolumeLevelSetting()
{
	DevelopmentName = FName(TEXT("setting_"));
	DisplayName = FText();
	Category = FText();
	DecimalsDisplayed = 2;
	FmodBusName = FmodBusPrefix;
	FmodBus = nullptr;
	
	ValueRange.Reserve(2);
	ValueRange.Push(0.f);
	ValueRange.Push(1.f);
	
	DefaultSettingValue = 1.f;
}

void ULimenVolumeLevelSetting::PreDataSaved()
{
	Super::PreDataSaved();
}

void ULimenVolumeLevelSetting::PostDataLoaded()
{
	Super::PostDataLoaded();
}

void ULimenVolumeLevelSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (!FmodBusName.IsEmpty())
	{
		const FString BusPath = FmodBusName.Contains(FmodBusPrefix) ? FmodBusName : (FmodBusPrefix + FmodBusName);
				
		const FMOD::Studio::System* FmodSystem = IFMODStudioModule::Get().GetStudioSystem(EFMODSystemContext::Runtime);
		checkf(FmodSystem, TEXT("FMOD Runtime System failed to initialize!"))
		
		if (const FMOD_RESULT Result = FmodSystem->getBus(TCHAR_TO_UTF8(*BusPath), &FmodBus); Result != FMOD_OK)
		{
			const FString ErrorMessage = UTF8_TO_TCHAR(FMOD_ErrorString(Result));
			LIMEN_LOG(LogTemp, Error, this, TEXT("Failed to get Bus (name: '%s')! %s"), *BusPath, *ErrorMessage);
		}
	}
}

void ULimenVolumeLevelSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	if (FmodBus) { FmodBus->setVolume(GetCurrentValue()); }
	if (SoundClass) { SoundClass->Properties.Volume = GetCurrentValue(); }
}
