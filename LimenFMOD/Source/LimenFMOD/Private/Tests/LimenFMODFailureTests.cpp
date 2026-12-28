// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenFMODRuntimeTestFixture.h"
#include "LimenFMODVolumeTestAccess.h"
#include "Components/BoxComponent.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODMissingContentTest, "LimenIntegration.Audio.FMOD.Failures.MissingEventAndBank",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenFMODMissingContentTest::RunTest(const FString& Parameters)
{
	LimenFMODRuntimeTests::FFixture Fixture;
	if (!Fixture.Initialize(this, false)) { return false; }
	TStrongObjectPtr<UFMODEvent> Missing(NewObject<UFMODEvent>());
	Missing->AssetGuid = FGuid::NewGuid();
	// One explicit lookup plus component and volume lookups in each of eight cycles.
	AddExpectedMessage(FString::Printf(TEXT("Lookup failed for EventModel: %s"), *Missing->AssetGuid.ToString(EGuidFormats::DigitsWithHyphensInBraces).ToLower()), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 17, false);
	if (!TestNull(TEXT("Controlled event GUID is absent from real runtime"), IFMODStudioModule::Get().GetEventDescription(Missing.Get(), EFMODSystemContext::Runtime))) { return false; }
	const FString BankPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / (TEXT("LimenMissing_") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".bank")));
	if (!TestFalse(TEXT("Controlled bank path does not exist"), IFileManager::Get().FileExists(*BankPath))) { return false; }
	FMOD::Studio::Bank* Bank = nullptr;
	AddExpectedError(FString::Printf(TEXT("Failed to open file '[^']*[/\\\\]%s'"), *FPaths::GetCleanFilename(BankPath).Replace(TEXT("."), TEXT("\\."))), EAutomationExpectedErrorFlags::Contains, 1);
	const FMOD_RESULT Result = Fixture.System->loadBankFile(TCHAR_TO_UTF8(*BankPath), FMOD_STUDIO_LOAD_BANK_NORMAL, &Bank);
	TestTrue(TEXT("Missing-bank load reports file-not-found"), Result == FMOD_ERR_FILE_NOTFOUND);
	TestNull(TEXT("Missing bank never supplies a bank handle"), Bank);
	if (Bank) { Bank->unload(); }
	ULimenFMODAudioComponent* Component = Fixture.AddEmitter(this, Missing.Get());
	if (!Component) { return false; }
	auto* Volume = Fixture.World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Trigger = Fixture.World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Transient missing-event volume"), Volume) || !TestNotNull(TEXT("Transient trigger"), Trigger)) { return false; }
	Fixture.Owners.Add(Volume);
	Volume->FindComponentByClass<UBoxComponent>()->SetGenerateOverlapEvents(false);
	FLimenFMODVolumeTestAccess::SetEvent(Volume, Missing.Get());
	Volume->DispatchBeginPlay();
	for (int32 Cycle = 0; Cycle < 8; ++Cycle)
	{
		Component->Play();
		TestNull(TEXT("Missing event creates no component handle"), Component->StudioInstance);
		Component->Stop();
		FLimenFMODVolumeTestAccess::Enter(Volume, Trigger);
		TestNull(TEXT("Missing event creates no volume handle"), FLimenFMODVolumeTestAccess::Instance(Volume));
		FLimenFMODVolumeTestAccess::Leave(Volume, Trigger);
	}
	TestTrue(TEXT("Runtime remains valid after missing content requests"), Fixture.System->isValid());
	AddInfo(TEXT("Eight real component/volume attempts with a transient missing-event GUID; isolated nonexistent bank path. Shared banks were never unloaded."));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFMODUnavailableRuntimeTest, "LimenIntegration.NoAudio.FMOD.RuntimeUnavailable",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenFMODUnavailableRuntimeTest::RunTest(const FString& Parameters)
{
	IFMODStudioModule* Module = FModuleManager::GetModulePtr<IFMODStudioModule>(TEXT("FMODStudio"));
	if (!GEngine || !Module || Module->GetStudioSystem(EFMODSystemContext::Runtime))
	{
		AddError(TEXT("Requires engine + loaded FMOD module but NO Runtime Studio system; launch separately with -game -nosound. Never shuts down a shared runtime."));
		return false;
	}
	LimenFMODRuntimeTests::FFixture Fixture;
	if (!Fixture.CreateWorld(this)) { return false; }
	TStrongObjectPtr<UFMODEvent> Event(NewObject<UFMODEvent>());
	if (!LimenFMODRuntimeTests::EventGuid(this, Event->AssetGuid)) { return false; }
	ULimenFMODAudioComponent* Component = Fixture.AddEmitter(this, Event.Get());
	if (!Component) { return false; }
	auto* Volume = Fixture.World->SpawnActor<ALimenFMODAudioVolume>();
	auto* Trigger = Fixture.World->SpawnActor<AActor>();
	if (!TestNotNull(TEXT("Volume without runtime"), Volume) || !TestNotNull(TEXT("Trigger without runtime"), Trigger)) { return false; }
	Fixture.Owners.Add(Volume);
	Volume->FindComponentByClass<UBoxComponent>()->SetGenerateOverlapEvents(false);
	FLimenFMODVolumeTestAccess::SetEvent(Volume, Event.Get());
	Volume->DispatchBeginPlay();
	for (int32 Cycle = 0; Cycle < 8; ++Cycle)
	{
		Component->Play();
		TestNull(TEXT("No-runtime component has no native handle"), Component->StudioInstance);
		Component->Stop();
		FLimenFMODVolumeTestAccess::Enter(Volume, Trigger);
		TestNull(TEXT("No-runtime volume has no native handle"), FLimenFMODVolumeTestAccess::Instance(Volume));
		FLimenFMODVolumeTestAccess::Leave(Volume, Trigger);
	}
	TestNull(TEXT("Requests never create a substitute runtime"), Module->GetStudioSystem(EFMODSystemContext::Runtime));
	return true;
}

#endif