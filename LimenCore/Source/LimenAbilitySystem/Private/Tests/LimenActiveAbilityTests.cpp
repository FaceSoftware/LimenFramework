// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenActiveAbilityTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/AutomationTest.h"
#include "TimerManager.h"

namespace
{
	/** @brief Owns a minimal game world and actor for active-ability lifecycle tests. */
	struct FActiveAbilityTestWorld
	{
		/** @brief Test world used for ability timers and world lookups. */
		UWorld* World;
		/** @brief Actor that owns test abilities. */
		AActor* Owner;
		/** @brief Creates the world, owner actor, and initial timer tick. */
		FActiveAbilityTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			Owner = World->SpawnActor<AActor>();
			Advance(0.f);
		}

		/** @brief Destroys the test world. */
		~FActiveAbilityTestWorld() { World->DestroyWorld(false); }

		/** @brief Advances the frame counter and ticks world timers. */
		void Advance(float Seconds)
		{
			++GFrameCounter;
			World->GetTimerManager().Tick(Seconds);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAbilityOwnerWorldTest, "Limen.AbilitySystem.Active.OwnerWorld",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAbilityOwnerWorldTest::RunTest(const FString& Parameters)
{
	FActiveAbilityTestWorld Context;
	ULimenTestActiveAbility* Ability = NewObject<ULimenTestActiveAbility>(Context.Owner);
	TestFalse(TEXT("Uninitialized ability cannot activate"), Ability->CanActivateAbility());
	Ability->Initialize(Context.Owner);
	TestTrue(TEXT("Ability resolves its owner's world"), Ability->GetWorld() == Context.World);
	TestTrue(TEXT("Tickable ability resolves same world"), Ability->GetTickableGameObjectWorld() == Context.World);
	TestTrue(TEXT("Initialized ability can tick"), Ability->IsTickable());
	Ability->Deinitialize(Context.Owner);
	TestFalse(TEXT("Deinitialized ability stops ticking"), Ability->IsTickable());
	TestFalse(TEXT("Deinitialized ability cannot activate"), Ability->CanActivateAbility());
	TestNull(TEXT("Deinitialized ability releases owner world"), Ability->GetWorld());
	Ability->ActivateAbility(nullptr, nullptr);
	Ability->DeactivateAbility(nullptr, nullptr);
	TestEqual(TEXT("Calls after teardown do not activate"), Ability->ActivationCount, 0);
	TestEqual(TEXT("Calls after teardown do not cancel"), Ability->CancellationCount, 0);
	ULimenTestActiveAbility* DetachedAbility = NewObject<ULimenTestActiveAbility>();
	DetachedAbility->Initialize(Context.Owner);
	TestTrue(TEXT("Owner world does not depend on object outer"), DetachedAbility->GetWorld() == Context.World);
	TestTrue(TEXT("Detached tickable resolves owner world"), DetachedAbility->GetTickableGameObjectWorld() == Context.World);
	DetachedAbility->Deinitialize(Context.Owner);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAbilitySustainedCooldownTest, "Limen.AbilitySystem.Active.SustainedCooldown",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAbilitySustainedCooldownTest::RunTest(const FString& Parameters)
{
	FActiveAbilityTestWorld Context;
	ULimenTestActiveAbility* Ability = NewObject<ULimenTestActiveAbility>(Context.Owner);
	Ability->Configure(1.f);
	Ability->Initialize(Context.Owner);
	if (!TestTrue(TEXT("Timers require owner world"), Ability->GetWorld() == Context.World)) return false;
	Ability->ActivateAbility(nullptr, nullptr);
	TestTrue(TEXT("Sustained activation stays active"), Ability->IsActive());
	TestEqual(TEXT("Activation callback fires once"), Ability->ActivationCount, 1);
	if (!TestFalse(TEXT("Active sustained ability has not begun cooldown"), Ability->IsOnCooldown())) return false;
	TestEqual(TEXT("No running cooldown has zero remaining time"), Ability->GetRemainingCooldownTime(), 0.f);
	Ability->ActivateAbility(nullptr, nullptr);
	TestEqual(TEXT("Repeated activation is ignored"), Ability->ActivationCount, 1);
	Ability->DeactivateAbility(nullptr, nullptr);
	TestFalse(TEXT("Deactivation clears active state"), Ability->IsActive());
	TestTrue(TEXT("Deactivation begins cooldown"), Ability->IsOnCooldown());
	TestTrue(TEXT("Cooldown has positive remaining time"), Ability->GetRemainingCooldownTime() > 0.f);
	TestFalse(TEXT("Cooldown prevents activation"), Ability->CanActivateAbility());
	Context.Advance(1.1f);
	TestFalse(TEXT("Timer expires cooldown"), Ability->IsOnCooldown());
	TestEqual(TEXT("Expired cooldown has no remaining time"), Ability->GetRemainingCooldownTime(), 0.f);
	TestTrue(TEXT("Expired ability can activate again"), Ability->CanActivateAbility());
	Ability->ActivateAbility(nullptr, nullptr);
	Ability->DeactivateAbility(nullptr, nullptr);
	TestTrue(TEXT("Second deactivation starts another cooldown"), Ability->IsOnCooldown());
	Ability->Deinitialize(Context.Owner);
	TestFalse(TEXT("Teardown clears cooldown state"), Ability->IsOnCooldown());
	TestEqual(TEXT("Teardown leaves no remaining cooldown"), Ability->GetRemainingCooldownTime(), 0.f);
	Ability->Initialize(Context.Owner);
	TestTrue(TEXT("Reinitialized ability is ready immediately"), Ability->CanActivateAbility());
	Ability->ActivateAbility(nullptr, nullptr);
	TestTrue(TEXT("Reinitialized sustained ability stays active"), Ability->IsActive());
	Ability->Initialize(Context.Owner);
	TestFalse(TEXT("Reinitializing an active ability clears active state"), Ability->IsActive());
	TestTrue(TEXT("Repeated initialization resets readiness"), Ability->CanActivateAbility());
	Context.Advance(1.1f);
	TestTrue(TEXT("Previous cooldown cannot change new lifecycle"), Ability->CanActivateAbility());
	Ability->Deinitialize(Context.Owner);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAbilityDelayedCancellationTest, "Limen.AbilitySystem.Active.DelayedCancellation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAbilityDelayedCancellationTest::RunTest(const FString& Parameters)
{
	FActiveAbilityTestWorld Context;
	ULimenTestActiveAbility* Ability = NewObject<ULimenTestActiveAbility>(Context.Owner);
	Ability->Configure(1.f, 2.f);
	Ability->Initialize(Context.Owner);
	if (!TestTrue(TEXT("Timers require owner world"), Ability->GetWorld() == Context.World)) return false;
	Ability->ActivateAbility(nullptr, nullptr);
	TestTrue(TEXT("Pending activation reserves active state"), Ability->IsActive());
	TestEqual(TEXT("Delayed callback has not fired"), Ability->ActivationCount, 0);
	Ability->Disable();
	TestEqual(TEXT("Disable cancels pending activation once"), Ability->CancellationCount, 1);
	TestTrue(TEXT("Cancelling before activation still begins cooldown"), Ability->IsOnCooldown());
	Ability->Disable();
	Ability->DeactivateAbility(nullptr, nullptr);
	TestEqual(TEXT("Repeated cancellation is idempotent"), Ability->CancellationCount, 1);
	Context.Advance(3.f);
	TestEqual(TEXT("Cancelled delayed callback never fires"), Ability->ActivationCount, 0);
	TestFalse(TEXT("Disabled ability stays unavailable after cooldown"), Ability->CanActivateAbility());
	Ability->Enable();
	TestTrue(TEXT("Enabled ability becomes available"), Ability->CanActivateAbility());
	Ability->ActivateAbility(nullptr, nullptr);
	Ability->Deinitialize(Context.Owner);
	Context.Advance(3.f);
	TestEqual(TEXT("Deinitialization removes pending activation"), Ability->ActivationCount, 0);
	TestFalse(TEXT("Deinitialized ability is inactive"), Ability->IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAbilityOneShotTest, "Limen.AbilitySystem.Active.OneShotAndStartDisabled",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenAbilityOneShotTest::RunTest(const FString& Parameters)
{
	FActiveAbilityTestWorld Context;
	ULimenTestActiveAbility* Ability = NewObject<ULimenTestActiveAbility>(Context.Owner);
	Ability->Configure(1.f, 0.f, true);
	Ability->Initialize(Context.Owner);
	if (!TestTrue(TEXT("Timers require owner world"), Ability->GetWorld() == Context.World)) return false;
	Ability->Deinitialize(Context.Owner);
	Ability->Configure(1.f, 0.f, true, false);
	Ability->Initialize(Context.Owner);
	TestFalse(TEXT("Start-disabled setting is honored"), Ability->CanActivateAbility());
	TestEqual(TEXT("Starting disabled does not cancel an idle ability"), Ability->CancellationCount, 0);
	Ability->Enable();
	Ability->ActivateAbility(nullptr, nullptr);
	TestFalse(TEXT("One-shot does not stay active"), Ability->IsActive());
	TestTrue(TEXT("One-shot starts cooldown immediately"), Ability->IsOnCooldown());
	Context.Advance(1.1f);
	TestTrue(TEXT("One-shot becomes ready after cooldown"), Ability->CanActivateAbility());
	Ability->Configure(0.f, 0.f, true);
	Ability->ActivateAbility(nullptr, nullptr);
	TestFalse(TEXT("Zero cooldown is immediately complete"), Ability->IsOnCooldown());
	TestEqual(TEXT("Each one-shot activates once"), Ability->ActivationCount, 2);
	Ability->Deinitialize(Context.Owner);
	return true;
}

#endif