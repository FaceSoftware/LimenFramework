// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "LimenToolTestTypes.h"
#include "Actors/LimenBattery.h"
#include "Attributes/LimenBatteryAttribute.h"
#include "Components/LimenConeTraceComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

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

#endif