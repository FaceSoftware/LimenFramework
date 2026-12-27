// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenVolumeLevelSetting.h"

#include "FMODStudioModule.h"
#include "fmod_errors.h"
#include "fmod_studio.hpp"
#include "Kismet/GameplayStatics.h"
#include "LogMacros/LimenLogMacros.h"
#include "Modules/ModuleManager.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"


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
	FmodBus = nullptr;
	
	if (!FmodBusName.IsEmpty())
	{
		const FString BusPath = FmodBusName.Contains(FmodBusPrefix) ? FmodBusName : (FmodBusPrefix + FmodBusName);
				
		IFMODStudioModule* Module = FModuleManager::GetModulePtr<IFMODStudioModule>(TEXT("FMODStudio"));
		const FMOD::Studio::System* FmodSystem = Module ? Module->GetStudioSystem(EFMODSystemContext::Runtime) : nullptr;
		if (!FmodSystem) { return; }
		
		if (const FMOD_RESULT Result = FmodSystem->getBus(TCHAR_TO_UTF8(*BusPath), &FmodBus); Result != FMOD_OK)
		{
			FmodBus = nullptr;
			const FString ErrorMessage = UTF8_TO_TCHAR(FMOD_ErrorString(Result));
			LIMEN_LOG(LogTemp, Error, this, TEXT("Failed to get Bus (name: '%s')! %s"), *BusPath, *ErrorMessage);
		}
	}
}

bool ULimenVolumeLevelSetting::ShouldReApplyOnPlayerControllerChange() const
{
	return (SoundMix && SoundClass) || Super::ShouldReApplyOnPlayerControllerChange();
}

void ULimenVolumeLevelSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
	IFMODStudioModule* Module = FModuleManager::GetModulePtr<IFMODStudioModule>(TEXT("FMODStudio"));
	if (!Module || !Module->GetStudioSystem(EFMODSystemContext::Runtime)) { FmodBus = nullptr; }
	if (FmodBus) { FmodBus->setVolume(GetCurrentValue()); }
	if (!SoundClass) { return; }
	
	if (!SoundMix)
	{
		SoundClass->Properties.Volume = GetCurrentValue();
	}
	else if (GetWorld())
	{
		// Without a world this is skipped; the player controller change re-apply picks the value up.
		UGameplayStatics::SetSoundMixClassOverride(this, SoundMix, SoundClass, GetCurrentValue(), 1.0f, 0.0f, true);
		UGameplayStatics::PushSoundMixModifier(this, SoundMix);
	}
}
