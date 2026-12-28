// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "FMODStudioModule.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeExit.h"
#include "Settings/LimenDynamicAudioRangeCompressionSetting.h"
#include "Settings/LimenVolumeLevelSetting.h"
#include "Sound/SoundClass.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "fmod_studio.hpp"

namespace LimenRuntimeAudioSettingsTests
{
FMOD::Studio::System* RequireRuntime(FAutomationTestBase* Test)
{
	FMOD::Studio::System* System = IFMODStudioModule::IsAvailable() ? IFMODStudioModule::Get().GetStudioSystem(EFMODSystemContext::Runtime) : nullptr;
	if (!System || !System->isValid()) { Test->AddError(TEXT("Requires audio-enabled -game/PIE with normal FMOD runtime and loaded Master bank; not -nosound.")); return nullptr; }
	return System;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAudioRuntimeVolumeTest, "LimenIntegration.Audio.Settings.VolumeBus",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenAudioRuntimeVolumeTest::RunTest(const FString& Parameters)
{
	FMOD::Studio::System* System = LimenRuntimeAudioSettingsTests::RequireRuntime(this);
	if (!System) { return false; }
	FString BusPath = TEXT("bus:/");
	FParse::Value(FCommandLine::Get(), TEXT("LimenAudioBus="), BusPath);
	FMOD::Studio::Bus* Bus = nullptr;
	if (!TestTrue(TEXT("Authored bus exists in runtime bank"), System->getBus(TCHAR_TO_UTF8(*BusPath), &Bus) == FMOD_OK) || !Bus) { return false; }
	float Original = 0.f;
	if (!TestTrue(TEXT("Read original bus volume"), Bus->getVolume(&Original) == FMOD_OK)) { return false; }
	ON_SCOPE_EXIT { if (Bus->isValid()) { Bus->setVolume(Original); System->flushCommands(); } };
	TStrongObjectPtr<ULimenVolumeLevelSetting> Setting(NewObject<ULimenVolumeLevelSetting>());
	TStrongObjectPtr<USoundClass> SoundClass(NewObject<USoundClass>());
	auto* BusProperty = FindFProperty<FStrProperty>(Setting->GetClass(), TEXT("FmodBusName"));
	auto* ClassProperty = FindFProperty<FObjectProperty>(Setting->GetClass(), TEXT("SoundClass"));
	if (!TestNotNull(TEXT("Bus fixture property"), BusProperty) || !TestNotNull(TEXT("Sound class fixture property"), ClassProperty)) { return false; }
	BusProperty->SetPropertyValue_InContainer(Setting.Get(), BusPath);
	ClassProperty->SetObjectPropertyValue_InContainer(Setting.Get(), SoundClass.Get());
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	for (float Value : {0.25f, 0.f, 1.f})
	{
		if (!TestTrue(TEXT("Runtime volume accepted"), Setting->SetNewValue(Value))) { return false; }
		Setting->ApplySetting();
		if (!TestTrue(TEXT("Process bus command"), System->flushCommands() == FMOD_OK)) { return false; }
		float Actual = -1.f;
		TestTrue(TEXT("Read bus from native runtime"), Bus->getVolume(&Actual) == FMOD_OK);
		TestTrue(TEXT("Native bus reflects real setting"), FMath::IsNearlyEqual(Actual, Value));
		TestEqual(TEXT("Transient Unreal sound class also receives setting"), SoundClass->Properties.Volume, Value);
	}
	AddInfo(TEXT("Real runtime bus values verified at 0.25, 0, 1; original shared bus volume restored; no subjective audio-output assertion."));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAudioRuntimeDynamicRangeTest, "LimenIntegration.Audio.Settings.DynamicRange",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenAudioRuntimeDynamicRangeTest::RunTest(const FString& Parameters)
{
	FMOD::Studio::System* System = LimenRuntimeAudioSettingsTests::RequireRuntime(this);
	if (!System) { return false; }
	FString ParameterName = TEXT("PA_DynamicRangeCompression");
	FParse::Value(FCommandLine::Get(), TEXT("LimenDynamicRangeParameter="), ParameterName);
	FMOD_STUDIO_PARAMETER_DESCRIPTION Description = {};
	if (System->getParameterDescriptionByName(TCHAR_TO_UTF8(*ParameterName), &Description) != FMOD_OK ||
		!(Description.flags & FMOD_STUDIO_PARAMETER_GLOBAL) ||
		(Description.flags & (FMOD_STUDIO_PARAMETER_READONLY | FMOD_STUDIO_PARAMETER_AUTOMATIC)) || Description.minimum > 0.f || Description.maximum < 1.f)
	{
		AddError(TEXT("Requires authored writable global parameter covering 0 and 1. Default PA_DynamicRangeCompression; override -LimenDynamicRangeParameter=<name>. No invented parameter fallback."));
		return false;
	}
	float Original = 0.f;
	if (!TestTrue(TEXT("Read original global parameter"), System->getParameterByID(Description.id, &Original) == FMOD_OK)) { return false; }
	ON_SCOPE_EXIT { if (System->isValid()) { System->setParameterByID(Description.id, Original, true); System->flushCommands(); } };
	TStrongObjectPtr<ULimenDynamicAudioRangeCompressionSetting> Setting(NewObject<ULimenDynamicAudioRangeCompressionSetting>());
	auto* Property = FindFProperty<FNameProperty>(Setting->GetClass(), TEXT("FMODParameter"));
	if (!TestNotNull(TEXT("Global parameter fixture property"), Property)) { return false; }
	Property->SetPropertyValue_InContainer(Setting.Get(), FName(*ParameterName));
	Setting->SetDefaults();
	Setting->SetDefaultValue();
	for (int32 Value : {1, 0, 1, 0})
	{
		if (!TestTrue(TEXT("Dynamic range choice accepted"), Setting->SetNewValue(FName(*FString::FromInt(Value))))) { return false; }
		Setting->ApplySetting();
		if (!TestTrue(TEXT("Process global parameter setting"), System->flushCommands() == FMOD_OK)) { return false; }
		float Actual = -1.f;
		TestTrue(TEXT("Read native global parameter, not setting cache"), System->getParameterByID(Description.id, &Actual) == FMOD_OK);
		TestTrue(TEXT("Native requested range value matches choice"), FMath::IsNearlyEqual(Actual, static_cast<float>(Value)));
	}
	return true;
}

#endif