// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenWeaponTestTypes.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"

/** Exposes protected weapon state and operations to automation tests. */
struct FLimenWeaponTestAccess
{
	/** Assigns the owner and firing context without requiring pickup flow. */
	static void Attach(ALimenWeapon* Weapon, APlayerController* Controller, APawn* Pawn)
	{
		Weapon->SetOwner(Pawn);
		Weapon->WeaponOwnerController = Controller;
		Weapon->WeaponOwnerPawn = Pawn;
	}
	/** Returns the shot count recorded by the test fire method. */
	static int32 Shots(ALimenWeapon* Weapon)
	{
		return CastChecked<ULimenWeaponTestFireMethod>(Weapon->FireMethodObject)->Shots;
	}
	/** Expires the weapon's firing cooldown immediately. */
	static void Cooldown(ALimenWeapon* Weapon) { Weapon->HandleWeaponCooldown(); }
	/** Returns the weapon's instantiated fire method. */
	static ULimenWeaponFireMethod* Method(ALimenWeapon* Weapon) { return Weapon->FireMethodObject; }
};

namespace
{
struct FWeaponWorld
{
	/** Transient world used to exercise weapon and damage behavior. */
	UWorld* World = nullptr;
	/** Monotonic frame counter used when advancing timers. */
	uint64 TimerFrames = 0;
	/** Creates and initializes an isolated game world. */
	FWeaponWorld()
	{
		const UWorld::InitializationValues Values = UWorld::InitializationValues()
			.AllowAudioPlayback(false).CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
		World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		World->InitializeActorsForPlay(FURL());
	}
	/** Destroys the world and its engine context. */
	~FWeaponWorld() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
	/** Advances this world's timer manager by the requested duration. */
	void AdvanceTimers(float Seconds)
	{
		TGuardValue<uint64> Frame(GFrameCounter, GFrameCounter + ++TimerFrames);
		World->GetTimerManager().Tick(Seconds);
	}
	/** Spawns and initializes a configured test weapon. */
	ALimenWeaponTestActor* Weapon(int32 Ammo, int32 Capacity, bool bAutomatic = false)
	{
		auto* Result = World->SpawnActor<ALimenWeaponTestActor>();
		Result->Configure(Ammo, Capacity, bAutomatic);
		Result->DispatchBeginPlay();
		return Result;
	}
};
}

/** Verifies processed damage payloads retain source and hit metadata. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponProcessedDamageTest, "Limen.Weapons.Damage.ProcessedPayload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the processed-payload damage test. */
bool FLimenWeaponProcessedDamageTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Owner = Fixture.World->SpawnActor<AActor>();
	auto* Component = NewObject<ULimenDamageComponent>(Owner);
	Owner->AddInstanceComponent(Component);
	Component->RegisterComponent();
	Owner->DispatchBeginPlay();
	TStrongObjectPtr<ULimenWeaponDamageProbe> Probe(NewObject<ULimenWeaponDamageProbe>());
	Component->OnDamageReceived.AddDynamic(Probe.Get(), &ULimenWeaponDamageProbe::Damaged);
	Component->SetDamageCalculationFunction([](const FDamageParameters& Params, const ULimenDamageType*) { return Params.DamageValue + 3.0f; });
	FDamageParameters Damage;
	Damage.DamageValue = 10.0f;
	Damage.HitBoneName = TEXT("spine");
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponDoubleDamage::StaticClass(), Damage);
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponDoubleDamage::StaticClass(), FDamageParameters(Damage));
	Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
	if (!TestEqual(TEXT("Both const and movable payloads deliver"), Probe->Received.Num(), 2)) { return false; }
	for (const FDamageInfo& Info : Probe->Received)
	{
		TestEqual(TEXT("Type and component processing reach listeners"), Info.DamageParameters.DamageValue, 23.0f);
		TestEqual(TEXT("Processing preserves hit metadata"), Info.DamageParameters.HitBoneName, FName(TEXT("spine")));
		TestTrue(TEXT("Processing preserves causer identity"), Info.Causer.Get() == Owner);
	}
	Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("One-shot damage is not delivered twice"), Probe->Received.Num(), 2);
	return true;
}

/** Verifies persistent damage tick limits and teardown behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponPersistentDamageTest, "Limen.Weapons.Damage.PersistentAndTeardown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the persistent-damage lifecycle test. */
bool FLimenWeaponPersistentDamageTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Owner = Fixture.World->SpawnActor<AActor>();
	auto* Component = NewObject<ULimenDamageComponent>(Owner);
	Owner->AddInstanceComponent(Component);
	Component->RegisterComponent();
	Owner->DispatchBeginPlay();
	TStrongObjectPtr<ULimenWeaponDamageProbe> Probe(NewObject<ULimenWeaponDamageProbe>());
	Component->OnDamageReceived.AddDynamic(Probe.Get(), &ULimenWeaponDamageProbe::Damaged);
	FDamageParameters Damage;
	Damage.DamageValue = 10.0f;
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponPersistentDamage::StaticClass(), Damage);
	for (int32 Tick = 1; Tick <= 4; ++Tick) { Component->TickComponent(Tick * 0.1f, LEVELTICK_All, nullptr); }
	if (!TestEqual(TEXT("Persistent damage terminates after third processing tick"), Probe->Received.Num(), 3)) { return false; }
	for (int32 Index = 0; Index < 3; ++Index)
	{
		TestEqual(TEXT("Each persistent tick publishes that tick's processed value"), Probe->Received[Index].DamageParameters.DamageValue, float(Index + 1));
	}
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponPersistentDamage::StaticClass(), Damage);
	Component->EndPlay(EEndPlayReason::RemovedFromWorld);
	Component->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Teardown drops pending damage"), Probe->Received.Num(), 3);
	return true;
}

/** Verifies ammunition limits and infinite-ammo policies. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponAmmoBoundsTest, "Limen.Weapons.Ammo.Bounds",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the ammunition-bounds test. */
bool FLimenWeaponAmmoBoundsTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Weapon = Fixture.Weapon(20, 10);
	TestEqual(TEXT("Initial ammo cannot exceed capacity"), Weapon->GetCurrentAmmo(), 10);
	Weapon->Consume(100);
	TestEqual(TEXT("Consumption cannot make ammo negative"), Weapon->GetCurrentAmmo(), 0);
	Weapon->Consume(-5);
	TestEqual(TEXT("Negative consumption cannot manufacture ammo"), Weapon->GetCurrentAmmo(), 0);
	Weapon->SetInfiniteAmmoType(EInfiniteAmmoType::InfiniteMagazines);
	Weapon->Refill();
	TestEqual(TEXT("Infinite magazine reload fills capacity"), Weapon->GetCurrentAmmo(), 10);
	Weapon->SetInfiniteAmmoType(EInfiniteAmmoType::InfiniteBullets);
	Weapon->Consume(1);
	TestEqual(TEXT("Infinite bullets do not consume ammo"), Weapon->GetCurrentAmmo(), 10);
	return true;
}

/** Verifies semi-automatic trigger handling and cooldown behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponTriggerTest, "Limen.Weapons.Trigger.SemiAutomatic",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the semi-automatic trigger test. */
bool FLimenWeaponTriggerTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Weapon = Fixture.Weapon(3, 3);
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	auto* Pawn = Fixture.World->SpawnActor<APawn>();
	FLimenWeaponTestAccess::Attach(Weapon, Controller, Pawn);
	Weapon->HoldTrigger();
	Weapon->Tick(0.01f);
	FLimenWeaponTestAccess::Cooldown(Weapon);
	Weapon->Tick(0.01f);
	TestEqual(TEXT("Holding a semi-auto trigger fires only once"), FLimenWeaponTestAccess::Shots(Weapon), 1);
	TestEqual(TEXT("Semi-auto hold consumes one round"), Weapon->GetCurrentAmmo(), 2);
	Weapon->StopHoldingTrigger();
	Weapon->Tick(0.01f);
	Weapon->HoldTrigger();
	Weapon->Tick(0.01f);
	TestEqual(TEXT("Releasing trigger permits the next shot"), FLimenWeaponTestAccess::Shots(Weapon), 2);
	return true;
}

/** Verifies the fire-rate cooldown does not restart automatic firing between shots. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponAutomaticTriggerTest, "Limen.Weapons.Trigger.Automatic",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the automatic-trigger notification test. */
bool FLimenWeaponAutomaticTriggerTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	auto* Pawn = Fixture.World->SpawnActor<APawn>();
	auto* Weapon = Fixture.Weapon(5, 5, true);
	FLimenWeaponTestAccess::Attach(Weapon, Controller, Pawn);
	Weapon->HoldTrigger();
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		Weapon->Tick(0.01f);
		Weapon->Tick(0.01f);
		FLimenWeaponTestAccess::Cooldown(Weapon);
	}
	TestEqual(TEXT("Held automatic trigger fires once per cooldown"), FLimenWeaponTestAccess::Shots(Weapon), 3);
	TestEqual(TEXT("Automatic firing starts once"), Weapon->StartFireCount, 1);
	TestEqual(TEXT("Cooldown does not stop automatic firing"), Weapon->StopFireCount, 0);
	Weapon->StopHoldingTrigger();
	TestEqual(TEXT("Releasing the trigger stops firing once"), Weapon->StopFireCount, 1);

	auto* EmptyingWeapon = Fixture.Weapon(2, 2, true);
	FLimenWeaponTestAccess::Attach(EmptyingWeapon, Controller, Pawn);
	EmptyingWeapon->HoldTrigger();
	for (int32 Shot = 0; Shot < 2; ++Shot)
	{
		EmptyingWeapon->Tick(0.01f);
		EmptyingWeapon->Tick(0.01f);
		FLimenWeaponTestAccess::Cooldown(EmptyingWeapon);
	}
	EmptyingWeapon->Tick(0.01f);
	TestEqual(TEXT("Emptying the magazine starts firing once"), EmptyingWeapon->StartFireCount, 1);
	TestEqual(TEXT("Emptying the magazine stops firing once"), EmptyingWeapon->StopFireCount, 1);
	return true;
}

/** Verifies independently timed projectile cleanup and teardown. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponProjectileLifetimeTest, "Limen.Weapons.Projectile.IndependentLifetimes",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the projectile-lifetime test. */
bool FLimenWeaponProjectileLifetimeTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Weapon = Fixture.Weapon(1, 1);
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	auto* Pawn = Fixture.World->SpawnActor<APawn>();
	auto* Method = NewObject<ULimenWeaponTestProjectileMethod>(Weapon);
	Method->SetProjectileClass(ALimenWeaponTestProjectile::StaticClass());
	Method->ConfigureLifetime(0.1f);
	Method->Initialize();
	Method->ProcessFire(Controller, Pawn, Weapon, 1);
	Method->ProcessFire(Controller, Pawn, Weapon, 1);
	TArray<TWeakObjectPtr<AActor>> Projectiles;
	for (TActorIterator<ALimenWeaponTestProjectile> It(Fixture.World); It; ++It) { Projectiles.Add(*It); }
	TestEqual(TEXT("Two requests spawn two projectiles"), Projectiles.Num(), 2);
	Fixture.AdvanceTimers(0.01f);
	Fixture.AdvanceTimers(0.2f);
	for (const auto& Projectile : Projectiles) { TestFalse(TEXT("Every projectile expires, not just the last"), Projectile.IsValid()); }
	Method->ProcessFire(Controller, Pawn, Weapon, 1);
	TWeakObjectPtr<AActor> Pending;
	for (TActorIterator<ALimenWeaponTestProjectile> It(Fixture.World); It; ++It) { Pending = *It; }
	TestTrue(TEXT("New projectile is active"), Pending.IsValid());
	Method->Deinitialize();
	TestFalse(TEXT("Deinitialization releases active projectiles"), Pending.IsValid());
	return true;
}

/** Verifies reentrant damage callbacks defer newly queued damage. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponDamageReentrancyTest, "Limen.Weapons.Damage.ReentrantCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the damage-callback reentrancy test. */
bool FLimenWeaponDamageReentrancyTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	for (bool bFromCalculation : { true, false })
	{
		auto* Owner = Fixture.World->SpawnActor<AActor>();
		auto* Component = NewObject<ULimenDamageComponent>(Owner);
		Owner->AddInstanceComponent(Component);
		Component->RegisterComponent();
		Owner->DispatchBeginPlay();
		TStrongObjectPtr<ULimenWeaponDamageProbe> Probe(NewObject<ULimenWeaponDamageProbe>());
		Probe->ReentrantComponent = Component;
		Probe->bQueueOnCalculate = bFromCalculation;
		Probe->bQueueOnReceive = !bFromCalculation;
		Component->OnDamageReceived.AddDynamic(Probe.Get(), &ULimenWeaponDamageProbe::Damaged);
		Component->SetDamageCalculationFunction(Probe.Get(), &ULimenWeaponDamageProbe::Calculate);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			FDamageParameters Damage;
			Damage.DamageValue = 10.0f + Index;
			Component->ApplyDamage(nullptr, Owner, ULimenWeaponDoubleDamage::StaticClass(), Damage);
		}
		Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
		if (!TestEqual(TEXT("Callback-enqueued damage waits until next tick"), Probe->Received.Num(), 2)) { return false; }
		TestEqual(TEXT("First active entry survives reentrant growth"), Probe->Received[0].DamageParameters.DamageValue, 23.0f);
		TestEqual(TEXT("Second active entry survives reentrant growth"), Probe->Received[1].DamageParameters.DamageValue, 25.0f);
		Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
		if (!TestEqual(TEXT("Every callback-enqueued entry is delivered next tick"), Probe->Received.Num(), 66)) { return false; }
		for (int32 Index = 0; Index < 64; ++Index)
		{
			TestEqual(TEXT("Queued payload order and processing remain intact"), Probe->Received[Index + 2].DamageParameters.DamageValue, 103.0f + Index);
		}
		TestEqual(TEXT("Each entry is calculated once"), Probe->CalculationCalls, 66);
		Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
		TestEqual(TEXT("Reentrant one-shot entries do not repeat"), Probe->Received.Num(), 66);
	}
	return true;
}

/** Verifies UObject calculation callbacks are weakly retained. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponWeakCalculationTest, "Limen.Weapons.Damage.WeakCalculationLifetime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the weak calculation-callback lifetime test. */
bool FLimenWeaponWeakCalculationTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Owner = Fixture.World->SpawnActor<AActor>();
	auto* Component = NewObject<ULimenDamageComponent>(Owner);
	Owner->AddInstanceComponent(Component);
	Component->RegisterComponent();
	Owner->DispatchBeginPlay();
	TStrongObjectPtr<ULimenWeaponDamageProbe> Listener(NewObject<ULimenWeaponDamageProbe>());
	TStrongObjectPtr<ULimenWeaponDamageProbe> Calculator(NewObject<ULimenWeaponDamageProbe>());
	Component->OnDamageReceived.AddDynamic(Listener.Get(), &ULimenWeaponDamageProbe::Damaged);
	Component->SetDamageCalculationFunction(Calculator.Get(), &ULimenWeaponDamageProbe::Calculate);
	FDamageParameters Damage;
	Damage.DamageValue = 10.0f;
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponDoubleDamage::StaticClass(), Damage);
	Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
	if (!TestEqual(TEXT("Live calculator receives damage"), Listener->Received.Num(), 1)) { return false; }
	TestEqual(TEXT("Live UObject callback processes typed damage"), Listener->Received[0].DamageParameters.DamageValue, 23.0f);
	TestEqual(TEXT("Live calculator called once"), Calculator->CalculationCalls, 1);
	Component->ApplyDamage(nullptr, Owner, ULimenWeaponDoubleDamage::StaticClass(), Damage);
	TWeakObjectPtr<ULimenWeaponDamageProbe> WeakCalculator = Calculator.Get();
	Calculator.Reset();
	CollectGarbage(RF_NoFlags);
	TestFalse(TEXT("Calculation receiver has expired before processing queued damage"), WeakCalculator.IsValid());
	Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
	if (!TestEqual(TEXT("Expired callback does not discard queued damage"), Listener->Received.Num(), 2)) { return false; }
	TestEqual(TEXT("Expired callback falls back to type-processed value"), Listener->Received[1].DamageParameters.DamageValue, 20.0f);
	Component->SetDamageCalculationFunction(static_cast<ULimenWeaponDamageProbe*>(nullptr), &ULimenWeaponDamageProbe::Calculate);
	Component->ApplyDamage(nullptr, Owner, nullptr, Damage);
	Component->TickComponent(0.1f, LEVELTICK_All, nullptr);
	if (!TestEqual(TEXT("Null receiver is safe"), Listener->Received.Num(), 3)) { return false; }
	TestEqual(TEXT("Null receiver preserves raw value without a damage type"), Listener->Received[2].DamageParameters.DamageValue, 10.0f);
	return true;
}

/** Verifies finite reload inventory, cancellation, and completion behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponFiniteReloadTest, "Limen.Weapons.Ammo.FiniteReload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the finite reload test. */
bool FLimenWeaponFiniteReloadTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	auto* Weapon = Fixture.Weapon(1, 4);
	Weapon->ConfigureAmmo(ALimenWeaponTestAmmo::StaticClass());
	TestFalse(TEXT("Finite reload requires an owning inventory"), Weapon->CanReload());
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	auto* Pawn = Fixture.World->SpawnActor<APawn>();
	auto* Inventory = NewObject<ULimenInventoryComponent>(Pawn);
	Pawn->AddInstanceComponent(Inventory);
	Inventory->RegisterComponent();
	Pawn->DispatchBeginPlay();
	FLimenWeaponTestAccess::Attach(Weapon, Controller, Pawn);
	auto* Incompatible = Fixture.World->SpawnActor<ALimenAmmo>();
	Incompatible->DispatchBeginPlay();
	TestTrue(TEXT("Unrelated ammo enters the real inventory"), Inventory->AddItem(Incompatible));
	TestFalse(TEXT("Incompatible ammo cannot enable reload"), Weapon->CanReload());
	TArray<TWeakObjectPtr<ALimenWeaponTestAmmo>> Rounds;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		auto* Round = Fixture.World->SpawnActor<ALimenWeaponTestAmmo>();
		Round->DispatchBeginPlay();
		if (!TestTrue(TEXT("Compatible round enters real inventory"), Inventory->AddItem(Round))) { return false; }
		Rounds.Add(Round);
	}
	TestTrue(TEXT("Available compatible ammo enables finite reload"), Weapon->CanReload());
	Weapon->StartReloading();
	TestTrue(TEXT("Positive duration enters reloading state"), Weapon->IsReloading());
	TestFalse(TEXT("Reload cannot restart while active"), Weapon->CanReload());
	TestFalse(TEXT("Weapon cannot fire during reload"), Weapon->CanFire());
	Fixture.AdvanceTimers(0.01f);
	TestEqual(TEXT("Ammo is not granted before completion"), Weapon->GetCurrentAmmo(), 1);
	Weapon->StopReloading();
	Fixture.AdvanceTimers(0.2f);
	TestFalse(TEXT("Cancel clears reload state"), Weapon->IsReloading());
	TestEqual(TEXT("Canceled timer cannot grant ammo later"), Weapon->GetCurrentAmmo(), 1);
	TestEqual(TEXT("Cancel preserves all reserve rounds"), Inventory->PeekItems(ALimenWeaponTestAmmo::StaticClass()).Num(), 5);
	Weapon->StartReloading();
	Fixture.AdvanceTimers(0.01f);
	Fixture.AdvanceTimers(0.2f);
	TestFalse(TEXT("Completed finite reload clears state"), Weapon->IsReloading());
	TestEqual(TEXT("Finite reload fills only missing magazine capacity"), Weapon->GetCurrentAmmo(), 4);
	TestEqual(TEXT("Surplus compatible reserve remains"), Inventory->PeekItems(ALimenWeaponTestAmmo::StaticClass()).Num(), 2);
	TestEqual(TEXT("Incompatible reserve remains untouched"), Inventory->PeekItems(ALimenAmmo::StaticClass()).Num(), 3);
	int32 DestroyedRounds = 0;
	for (const auto& Round : Rounds) { if (!Round.IsValid()) { ++DestroyedRounds; } }
	TestEqual(TEXT("Exactly the consumed round actors are destroyed"), DestroyedRounds, 3);
	TestTrue(TEXT("Unrelated ammo actor survives reload"), IsValid(Incompatible));
	TestFalse(TEXT("Full magazine cannot reload"), Weapon->CanReload());
	Weapon->Consume(4);
	Weapon->SetReloadTime(0.0f);
	Weapon->StartReloading();
	TestFalse(TEXT("Zero-duration reload completes synchronously"), Weapon->IsReloading());
	TestEqual(TEXT("Partial reserve grants only available rounds"), Weapon->GetCurrentAmmo(), 2);
	TestEqual(TEXT("Partial reload exhausts compatible reserve"), Inventory->PeekItems(ALimenWeaponTestAmmo::StaticClass()).Num(), 0);
	TestFalse(TEXT("Empty compatible reserve cannot reload"), Weapon->CanReload());
	Fixture.AdvanceTimers(1.0f);
	TestEqual(TEXT("Zero-duration reload leaves no delayed duplicate refill"), Weapon->GetCurrentAmmo(), 2);
	return true;
}

/** Verifies line-trace damage handling without AI and with invalid contexts. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWeaponLineTraceContextTest, "Limen.Weapons.LineTrace.NoAIAndInvalidContext",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the line-trace context test. */
bool FLimenWeaponLineTraceContextTest::RunTest(const FString& Parameters)
{
	FWeaponWorld Fixture;
	TestNull(TEXT("Trace world deliberately has no AI system"), Fixture.World->GetAISystem());
	auto* Weapon = Fixture.World->SpawnActor<ALimenWeaponTestLineTraceActor>();
	Weapon->Configure(2, 2);
	Weapon->SetBaseDamage(12.0f);
	Weapon->SetWeaponRange(1000.0f);
	Weapon->SetDamageType(ULimenWeaponDoubleDamage::StaticClass());
	Weapon->DispatchBeginPlay();
	auto* Controller = Fixture.World->SpawnActor<APlayerController>();
	auto* Pawn = Fixture.World->SpawnActor<APawn>();
	FLimenWeaponTestAccess::Attach(Weapon, Controller, Pawn);
	auto* Target = Fixture.World->SpawnActor<AActor>();
	auto* Sphere = NewObject<USphereComponent>(Target);
	Target->AddInstanceComponent(Sphere);
	Target->SetRootComponent(Sphere);
	Sphere->InitSphereRadius(50.0f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Sphere->RegisterComponent();
	Target->SetActorLocation(FVector(500.0f, 0.0f, 0.0f));
	auto* Damage = NewObject<ULimenDamageComponent>(Target);
	Target->AddInstanceComponent(Damage);
	Damage->RegisterComponent();
	Target->DispatchBeginPlay();
	TStrongObjectPtr<ULimenWeaponDamageProbe> Probe(NewObject<ULimenWeaponDamageProbe>());
	Damage->OnDamageReceived.AddDynamic(Probe.Get(), &ULimenWeaponDamageProbe::Damaged);
	Weapon->OnWeaponFired.AddDynamic(Probe.Get(), &ULimenWeaponDamageProbe::Fired);
	auto* Method = CastChecked<ULimenLineTraceFireMethod>(FLimenWeaponTestAccess::Method(Weapon));
	FHitResult Hit;
	TestTrue(TEXT("Real collision fixture intersects the firing ray"), Fixture.World->LineTraceSingleByChannel(Hit, FVector::ZeroVector, FVector(1000, 0, 0), ECC_Visibility));
	TestTrue(TEXT("Firing ray reaches the intended damage target"), Hit.GetActor() == Target);
	Weapon->Shoot();
	Damage->TickComponent(0.1f, LEVELTICK_All, nullptr);
	if (!TestEqual(TEXT("Real line trace delivers damage without AI"), Probe->Received.Num(), 1)) { return false; }
	TestEqual(TEXT("Real damage type processes traced base damage"), Probe->Received[0].DamageParameters.DamageValue, 24.0f);
	TestTrue(TEXT("Trace retains hit component"), Probe->Received[0].DamageParameters.HitComponent.Get() == Sphere);
	TestTrue(TEXT("Trace retains weapon causer"), Probe->Received[0].Causer.Get() == Weapon);
	TestTrue(TEXT("Trace retains controller instigator"), Probe->Received[0].Instigator.Get() == Controller);
	TestEqual(TEXT("Real WeaponFired path broadcasts without AI"), Probe->FiredCount, 1);
	TestEqual(TEXT("Real fire consumes one round"), Weapon->GetCurrentAmmo(), 1);
	Method->ProcessFire(nullptr, Pawn, Weapon, 1);
	Method->ProcessFire(Controller, nullptr, Weapon, 1);
	Method->ProcessFire(Controller, Pawn, nullptr, 1);
	Method->ProcessFire(Controller, Pawn, Weapon, 0);
	Weapon->bFiringViewValid = false;
	Method->ProcessFire(Controller, Pawn, Weapon, 1);
	Weapon->bFiringViewValid = true;
	Controller->Destroy();
	Method->ProcessFire(Controller, Pawn, Weapon, 1);
	Damage->TickComponent(0.1f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Invalid contexts and unavailable firing view do not queue damage"), Probe->Received.Num(), 1);
	Method->Deinitialize();
	Method->Deinitialize();
	TestFalse(TEXT("Trace teardown leaves no tickable tracers"), Method->IsTickable());
	return true;
}

#endif