// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenToolTestTypes.h"
#include "Actors/LimenBattery.h"
#include "Attributes/LimenBatteryAttribute.h"
#include "Components/LimenConeTraceComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "SaveGames/LimenSaveData.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "UObject/UnrealType.h"

namespace
{
struct FToolTestWorld
{
	/** World used to construct and run tool actors. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** Initializes the world for actor play. */
	FToolTestWorld()
	{
		if (World) { World->InitializeActorsForPlay(FURL()); }
	}
	/** Destroys the fixture world and its actors. */
	~FToolTestWorld() { if (World) { World->DestroyWorld(false); } }

	/** Spawns a concrete actor of the requested type in the fixture world. */
	template <typename T>
	T* Spawn()
	{
		if (T::StaticClass()->HasAnyClassFlags(CLASS_Abstract)) { return nullptr; }
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World ? World->SpawnActor<T>(Params) : nullptr;
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFlashlightLifecycleTest,
	"Limen.Tools.Flashlight.StartActiveAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies start-active behavior, transitions, and flashlight teardown. */
bool FLimenFlashlightLifecycleTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	TestFalse(TEXT("Native flashlight fixture is concrete"), ALimenTestFlashlight::StaticClass()->HasAnyClassFlags(CLASS_Abstract));
	const ALimenTestFlashlight* Defaults = GetDefault<ALimenTestFlashlight>();
	TestTrue(TEXT("Constructor sets spotlight root before spawn fixup"),
		Defaults->GetLight() && Defaults->GetRootComponent() == Defaults->GetLight());
	ALimenTestFlashlight* Tool = Context.Spawn<ALimenTestFlashlight>();
	if (!TestNotNull(TEXT("Flashlight"), Tool)) { return false; }
	if (!TestNotNull(TEXT("Native spotlight component"), Tool->GetLight())) { return false; }
	TestTrue(TEXT("Native spotlight is the actor root"), Tool->GetRootComponent() == Tool->GetLight());
	TestTrue(TEXT("Native spotlight is registered"), Tool->GetLight()->IsRegistered());
	TestTrue(TEXT("Native spotlight belongs to flashlight"), Tool->GetLight()->GetOwner() == Tool);
	Tool->SetStartActive(true);
	Tool->OnToolActiveStateChanged.AddDynamic(Tool, &ALimenTestFlashlight::RecordState);
	TestTrue(TEXT("Flashlight is initialized before play"), Tool->IsActorInitialized());
	Tool->DispatchBeginPlay();
	TestTrue(TEXT("Flashlight entered play"), Tool->HasActorBegunPlay());
	TestTrue(TEXT("Playing flashlight has cone listener"), Tool->GetConeTraceComponent()->OnConeCollisionUpdate.IsBound());
	TestTrue(TEXT("Start-active updates logical state"), Tool->IsActive());
	TestTrue(TEXT("Active light is visible"), Tool->GetLight()->IsVisible());
	TestTrue(TEXT("Active cone is enabled"), Tool->GetConeTraceComponent()->IsActive());
	TestEqual(TEXT("Startup broadcasts one transition"), Tool->StateChanges, 1);
	TestFalse(TEXT("Duplicate activation rejected"), Tool->ActivateTool());
	TestFalse(TEXT("Toggle disables start-active tool"), Tool->ToggleTool());
	TestFalse(TEXT("Disabled light is hidden"), Tool->GetLight()->IsVisible());
	TestFalse(TEXT("Disabled cone is inactive"), Tool->GetConeTraceComponent()->IsActive());
	Tool->DeactivateTool();
	TestEqual(TEXT("Repeated deactivation does not broadcast"), Tool->StateChanges, 2);
	TestTrue(TEXT("Can reactivate"), Tool->ActivateTool());
	Tool->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	TestFalse(TEXT("Flashlight exited play"), Tool->HasActorBegunPlay());
	TestFalse(TEXT("Teardown clears logical state"), Tool->IsActive());
	TestFalse(TEXT("Teardown hides light"), Tool->GetLight()->IsVisible());
	TestFalse(TEXT("Teardown disables cone"), Tool->GetConeTraceComponent()->IsActive());
	TestEqual(TEXT("Teardown broadcasts final transition"), Tool->StateChanges, 4);
	TestFalse(TEXT("Final event is inactive"), Tool->bLastActive);
	TestFalse(TEXT("Teardown removes flashlight cone listener"), Tool->GetConeTraceComponent()->OnConeCollisionUpdate.IsBound());
	Tool->OnToolActiveStateChanged.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFlashlightInactiveTest,
	"Limen.Tools.Flashlight.StartInactive",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies a flashlight starts inactive and can be activated by toggling. */
bool FLimenFlashlightInactiveTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	ALimenTestFlashlight* Tool = Context.Spawn<ALimenTestFlashlight>();
	if (!TestNotNull(TEXT("Flashlight"), Tool)) { return false; }
	if (!TestNotNull(TEXT("Native spotlight component"), Tool->GetLight())) { return false; }
	Tool->SetStartActive(false);
	TestTrue(TEXT("Inactive fixture is initialized before play"), Tool->IsActorInitialized());
	Tool->DispatchBeginPlay();
	TestTrue(TEXT("Inactive fixture entered play"), Tool->HasActorBegunPlay());
	TestFalse(TEXT("Starts inactive"), Tool->IsActive());
	TestFalse(TEXT("Initial light hidden"), Tool->GetLight()->IsVisible());
	TestFalse(TEXT("Initial cone disabled"), Tool->GetConeTraceComponent()->IsActive());
	TestTrue(TEXT("Toggle activates inactive tool"), Tool->ToggleTool());
	TestTrue(TEXT("Toggle enables light"), Tool->GetLight()->IsVisible());
	Tool->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBatteryBoundariesTest,
	"Limen.Tools.Battery.DrainAndRechargeBoundaries",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies battery drain, clamping, and explicitly enabled recharge behavior. */
bool FLimenBatteryBoundariesTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	ALimenBattery* Battery = Context.Spawn<ALimenBattery>();
	if (!TestNotNull(TEXT("Battery"), Battery)) { return false; }
	ULimenBatteryAttribute* Capacity = Battery->GetBatteryCapacity();
	Capacity->Initialize(Battery);
	TestEqual(TEXT("Battery begins full"), Battery->GetPercentage(), 100.f);
	Battery->Drain(-25.f);
	TestEqual(TEXT("Negative drain still consumes"), Battery->GetPercentage(), 75.f);
	Capacity->Tick(1.f);
	TestEqual(TEXT("Battery does not auto recharge by default"), Battery->GetPercentage(), 75.f);
	Battery->Drain(1000.f);
	TestTrue(TEXT("Overdrain clamps empty"), Battery->IsEmpty());
	Battery->Drain(1.f);
	TestEqual(TEXT("Repeated drain stays empty"), Battery->GetPercentage(), 0.f);
	Capacity->SetRechargeRate(20.f);
	Capacity->Tick(2.f);
	TestEqual(TEXT("Explicit recharge uses elapsed time"), Battery->GetPercentage(), 40.f);
	Capacity->Tick(10.f);
	TestEqual(TEXT("Recharge clamps full"), Battery->GetPercentage(), 100.f);
	Battery->Drain(0.f);
	TestEqual(TEXT("Zero drain preserves full battery"), Battery->GetPercentage(), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBatterySavePredicatesTest,
	"Limen.Tools.Battery.SavePredicatesFollowItemRules",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies the battery save and load predicates match the item rules it inherits. */
bool FLimenBatterySavePredicatesTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	ALimenBattery* Battery = Context.Spawn<ALimenBattery>();
	if (!TestNotNull(TEXT("Battery"), Battery)) { return false; }
	const FBoolProperty* WasInteracted = FindFProperty<FBoolProperty>(
		ALimenInteractable::StaticClass(), TEXT("bWasInteracted"));
	if (!TestNotNull(TEXT("Interaction history property"), WasInteracted)) { return false; }
	const bool States[] = {false, true};
	for (const bool bState : States)
	{
		WasInteracted->SetPropertyValue_InContainer(Battery, bState);
		TestEqual(TEXT("Load predicate follows the item rules"),
			Battery->ShouldLoadData(), Battery->ALimenItemBase::ShouldLoadData());
		TestEqual(TEXT("Save predicate follows the item rules"),
			Battery->ShouldSaveData(), Battery->ALimenItemBase::ShouldSaveData());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBatterySaveRestoreTest,
	"Limen.Tools.Battery.ChargeSurvivesSaveRestore",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies charge survives actor save records, including empty and pre-construction restores. */
bool FLimenBatterySaveRestoreTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	ALimenBattery* Source = Context.Spawn<ALimenBattery>();
	if (!TestNotNull(TEXT("Source battery"), Source)) { return false; }
	Source->GetBatteryCapacity()->Initialize(Source);
	Source->Drain(40.f);
	FActorSaveData PartialRecord(Source);

	ALimenBattery* Restored = Context.Spawn<ALimenBattery>();
	if (!TestNotNull(TEXT("Respawned battery"), Restored)) { return false; }
	TestTrue(TEXT("Partial record loads"), PartialRecord.LoadData(Restored));
	TestEqual(TEXT("Drained charge is restored"), Restored->GetPercentage(), 60.f);

	ALimenBattery* Deferred = Context.World->SpawnActorDeferred<ALimenBattery>(ALimenBattery::StaticClass(),
		FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!TestNotNull(TEXT("Deferred battery"), Deferred)) { return false; }
	TestTrue(TEXT("Record loads before construction"), PartialRecord.LoadData(Deferred));
	Deferred->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Construction keeps the restored charge"), Deferred->GetPercentage(), 60.f);

	Source->Drain(1000.f);
	FActorSaveData EmptyRecord(Source);
	TestTrue(TEXT("Empty record loads"), EmptyRecord.LoadData(Restored));
	TestTrue(TEXT("Empty charge is restored"), Restored->IsEmpty());

	// Serialize through the parent class to produce a record that predates the charge field.
	TArray<uint8> LegacyBytes;
	{
		FMemoryWriter Writer(LegacyBytes, true);
		FObjectAndNameAsStringProxyArchive Archive(Writer, false);
		Archive.ArIsSaveGame = true;
		Source->ALimenItemBase::Serialize(Archive);
	}
	ALimenBattery* Legacy = Context.Spawn<ALimenBattery>();
	if (!TestNotNull(TEXT("Legacy record target"), Legacy)) { return false; }
	FMemoryReader Reader(LegacyBytes, true);
	FObjectAndNameAsStringProxyArchive Archive(Reader, true);
	Archive.ArIsSaveGame = true;
	Legacy->Serialize(Archive);
	TestEqual(TEXT("Record without charge keeps the initial charge"), Legacy->GetPercentage(), 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFlashlightActivateBeforePlayTest,
	"Limen.Tools.Flashlight.ActivateBeforePlay",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies activation before play stays applied with either start-active setting. */
bool FLimenFlashlightActivateBeforePlayTest::RunTest(const FString& Parameters)
{
	const bool StartActiveValues[] = {false, true};
	for (const bool bStartActive : StartActiveValues)
	{
		FToolTestWorld Context;
		ALimenTestFlashlight* Tool = Context.Spawn<ALimenTestFlashlight>();
		if (!TestNotNull(TEXT("Flashlight"), Tool)) { return false; }
		Tool->SetStartActive(bStartActive);
		Tool->OnToolActiveStateChanged.AddDynamic(Tool, &ALimenTestFlashlight::RecordState);
		TestTrue(TEXT("Activates before play"), Tool->ActivateTool());
		Tool->DispatchBeginPlay();
		TestTrue(TEXT("Tool stays active"), Tool->IsActive());
		TestTrue(TEXT("Light stays visible"), Tool->GetLight()->IsVisible());
		TestTrue(TEXT("Cone stays enabled"), Tool->GetConeTraceComponent()->IsActive());
		TestEqual(TEXT("Play does not broadcast again"), Tool->StateChanges, 1);
		Tool->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
		Tool->OnToolActiveStateChanged.Clear();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenFlashlightSaveRestoreTest,
	"Limen.Tools.Flashlight.SaveRestoreAppliesState",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies restored state drives the light, cone trace, and notification. */
bool FLimenFlashlightSaveRestoreTest::RunTest(const FString& Parameters)
{
	FToolTestWorld Context;
	ALimenTestFlashlight* Source = Context.Spawn<ALimenTestFlashlight>();
	ALimenTestFlashlight* Playing = Context.Spawn<ALimenTestFlashlight>();
	ALimenTestFlashlight* Pending = Context.Spawn<ALimenTestFlashlight>();
	if (!TestNotNull(TEXT("Source"), Source) || !TestNotNull(TEXT("Playing target"), Playing) ||
		!TestNotNull(TEXT("Pending target"), Pending)) { return false; }
	Source->DispatchBeginPlay();
	FActorSaveData InactiveRecord(Source);
	TestTrue(TEXT("Source activates"), Source->ActivateTool());
	FActorSaveData ActiveRecord(Source);

	Playing->DispatchBeginPlay();
	Playing->OnToolActiveStateChanged.AddDynamic(Playing, &ALimenTestFlashlight::RecordState);
	TestTrue(TEXT("Active record loads"), ActiveRecord.LoadData(Playing));
	TestTrue(TEXT("Active state is restored"), Playing->IsActive());
	TestTrue(TEXT("Restored light is visible"), Playing->GetLight()->IsVisible());
	TestTrue(TEXT("Restored cone is enabled"), Playing->GetConeTraceComponent()->IsActive());
	TestEqual(TEXT("Restore broadcasts the change"), Playing->StateChanges, 1);
	TestTrue(TEXT("Restore reports active"), Playing->bLastActive);
	TestTrue(TEXT("Same record loads again"), ActiveRecord.LoadData(Playing));
	TestEqual(TEXT("Unchanged state does not broadcast"), Playing->StateChanges, 1);
	TestTrue(TEXT("Inactive record loads"), InactiveRecord.LoadData(Playing));
	TestFalse(TEXT("Inactive state is restored"), Playing->IsActive());
	TestFalse(TEXT("Restored light is hidden"), Playing->GetLight()->IsVisible());
	TestFalse(TEXT("Restored cone is disabled"), Playing->GetConeTraceComponent()->IsActive());
	TestEqual(TEXT("Restoring inactive broadcasts the change"), Playing->StateChanges, 2);
	TestFalse(TEXT("Restore reports inactive"), Playing->bLastActive);

	TestTrue(TEXT("Record loads before play"), ActiveRecord.LoadData(Pending));
	Pending->DispatchBeginPlay();
	TestTrue(TEXT("Pending restore stays active"), Pending->IsActive());
	TestTrue(TEXT("Pending restore shows light"), Pending->GetLight()->IsVisible());
	TestTrue(TEXT("Pending restore enables cone"), Pending->GetConeTraceComponent()->IsActive());

	Source->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	Playing->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	Pending->RouteEndPlay(EEndPlayReason::RemovedFromWorld);
	Playing->OnToolActiveStateChanged.Clear();
	return true;
}

#endif