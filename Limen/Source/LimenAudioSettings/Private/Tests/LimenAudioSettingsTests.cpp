// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"
#include "FMODStudioModule.h"
#include "Modules/ModuleManager.h"
#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"
#include "Settings/LimenVolumeLevelSetting.h"
#include "Sound/SoundClass.h"
#include "UObject/UnrealType.h"

namespace
{

#if UE_VERSION_OLDER_THAN(5, 5, 0)
constexpr auto LimenApplicationContextMask = EAutomationTestFlags::ApplicationContextMask;
#else
constexpr auto LimenApplicationContextMask = EAutomationTestFlags_ApplicationContextMask;
#endif

bool HasLimenAudioTestRuntime()
{
	IFMODStudioModule* Module = FModuleManager::GetModulePtr<IFMODStudioModule>(TEXT("FMODStudio"));
	return Module && Module->GetStudioSystem(EFMODSystemContext::Runtime);
}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAudioVolumeNoRuntimeTest, "Limen.Settings.Audio.NoRuntime.Volume",
	LimenApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAudioVolumeNoRuntimeTest::RunTest(const FString& Parameters)
{
	if (HasLimenAudioTestRuntime())
	{
		AddError(TEXT("No-runtime regression requires a separate process without FMOD Runtime (for example -game -nosound)."));
		return false;
	}

	ULimenVolumeLevelSetting* Setting = NewObject<ULimenVolumeLevelSetting>();
	USoundClass* SoundClass = NewObject<USoundClass>();
	FObjectProperty* SoundClassProperty = FindFProperty<FObjectProperty>(Setting->GetClass(), TEXT("SoundClass"));
	if (!TestNotNull(TEXT("SoundClass property exists"), SoundClassProperty)) { return false; }
	SoundClassProperty->SetObjectPropertyValue_InContainer(Setting, SoundClass);

	// Keep the default nonempty FMOD bus name: this is the startup crash path.
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	Setting->ApplySetting();
	TestEqual(TEXT("Default volume remains available without FMOD"), Setting->GetCurrentValue(), 1.f);
	TestEqual(TEXT("SoundClass receives the default volume"), SoundClass->Properties.Volume, 1.f);
	TestTrue(TEXT("Volume can be changed without FMOD"), Setting->SetNewValue(0.25f));
	Setting->ApplySetting(true);
	TestEqual(TEXT("Applied value is retained"), Setting->GetAppliedValue(), 0.25f);
	TestEqual(TEXT("SoundClass still receives volume changes"), SoundClass->Properties.Volume, 0.25f);
	Setting->SetDefaults();
	TestTrue(TEXT("Mute remains selectable after repeated defaults"), Setting->SetNewValue(0.f));
	Setting->ApplySetting();
	TestEqual(TEXT("SoundClass can be muted without FMOD"), SoundClass->Properties.Volume, 0.f);
	TestFalse(TEXT("Settings do not initialize an FMOD runtime"), HasLimenAudioTestRuntime());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAudioDynamicRangeNoRuntimeTest, "Limen.Settings.Audio.NoRuntime.DynamicRange",
	LimenApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAudioDynamicRangeNoRuntimeTest::RunTest(const FString& Parameters)
{
	if (HasLimenAudioTestRuntime())
	{
		AddError(TEXT("No-runtime regression requires a separate process without FMOD Runtime (for example -game -nosound)."));
		return false;
	}

	ULimenDynamicAudioRangeCompressionSetting* Setting = NewObject<ULimenDynamicAudioRangeCompressionSetting>();
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	Setting->ApplySetting();
	TestEqual(TEXT("Normal range is the default"), Setting->GetAppliedValue().Id, FName(TEXT("0")));
	TestTrue(TEXT("Night mode can be selected without FMOD"), Setting->SetNewValue(FName(TEXT("1"))));
	Setting->ApplySetting(true);
	TestEqual(TEXT("Night mode is retained without FMOD"), Setting->GetAppliedValue().Id, FName(TEXT("1")));
	Setting->SetDefaultValue();
	Setting->ApplySetting();
	TestEqual(TEXT("Normal range can be restored"), Setting->GetAppliedValue().Id, FName(TEXT("0")));
	TestFalse(TEXT("Settings do not initialize an FMOD runtime"), HasLimenAudioTestRuntime());
	return true;
}

#endif