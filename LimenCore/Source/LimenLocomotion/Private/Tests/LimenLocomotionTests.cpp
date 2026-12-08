#include "LimenLocomotionTestTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/Pawn.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

/** @brief Verifies step delay/volume interpolation is order-independent, clamped at both ends and silent when empty. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStepAudioInterpolationTest,
	"Limen.Locomotion.StepAudio.UnorderedSpeedInterpolation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Exercises empty, unordered, boundary and singleton step-speed interpolation curves. */
bool FLimenStepAudioInterpolationTest::RunTest(const FString& Parameters)
{
	auto* Component = NewObject<ULimenStepAudioTestComponent>();
	TestTrue(TEXT("Empty speed curve is silent"), Component->EvaluateSpeed(200).IsNearlyZero());
	FMapProperty* Property = FindFProperty<FMapProperty>(ULimenStepAudioComponent::StaticClass(), TEXT("StepsSoundDelayBySpeed"));
	if (!TestNotNull(TEXT("Authored speed map"), Property)) return false;
	auto* Curve = Property->ContainerPtrToValuePtr<TMap<double, FVector2D>>(Component);
	Curve->Add(0.0, FVector2D(1.0, 0.0));
	Curve->Add(800.0, FVector2D(0.2, 1.0));
	Curve->Add(400.0, FVector2D(0.6, 0.8));
	TestTrue(TEXT("Interpolation uses nearest keys, not map insertion order"), Component->EvaluateSpeed(200).Equals(FVector2D(0.8, 0.4)));
	TestTrue(TEXT("Exact interior key is returned"), Component->EvaluateSpeed(400).Equals(FVector2D(0.6, 0.8)));
	TestTrue(TEXT("Above maximum clamps to final key"), Component->EvaluateSpeed(1000).Equals(FVector2D(0.2, 1.0)));
	TestTrue(TEXT("Below minimum clamps to first key"), Component->EvaluateSpeed(-100).Equals(FVector2D(1.0, 0.0)));
	Curve->Empty();
	Curve->Add(200.0, FVector2D(0.7, 0.3));
	TestTrue(TEXT("Singleton curve clamps below a nonzero key"), Component->EvaluateSpeed(0).Equals(FVector2D(0.7, 0.3)));
	TestTrue(TEXT("Singleton curve clamps above key"), Component->EvaluateSpeed(500).Equals(FVector2D(0.7, 0.3)));
	Curve->Empty();
	Curve->Add(-200.0, FVector2D(0.8, 0.2));
	Curve->Add(-100.0, FVector2D(0.4, 0.6));
	TestTrue(TEXT("All negative keys still clamp to maximum"), Component->EvaluateSpeed(0).Equals(FVector2D(0.4, 0.6)));
	return true;
}

/** @brief Verifies the step audio component ticks at the expected 32 Hz throttle interval. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStepAudioTickIntervalTest,
	"Limen.Locomotion.StepAudio.TickInterval",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Checks the component's configured 32 Hz tick interval. */
bool FLimenStepAudioTickIntervalTest::RunTest(const FString& Parameters)
{
	const auto* Component = NewObject<ULimenStepAudioTestComponent>();
	TestTrue(TEXT("Step audio is throttled to 32 Hz"), FMath::IsNearlyEqual(Component->PrimaryComponentTick.TickInterval, 1.f / 32.f));
	return true;
}

/** @brief Verifies step playback tolerates a missing AI perception system and stays safe after EndPlay or when detached. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStepAudioMissingPerceptionTest,
	"Limen.Locomotion.StepAudio.MissingPerceptionAndMovement",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** @brief Checks safe step playback with missing AI perception, after end play and without an owner. */
bool FLimenStepAudioMissingPerceptionTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	if (!TestNotNull(TEXT("Test world"), World)) return false;
	World->InitializeActorsForPlay(FURL());
	APawn* Pawn = World->SpawnActor<APawn>();
	if (TestNotNull(TEXT("Test pawn"), Pawn))
	{
		auto* Movement = NewObject<UFloatingPawnMovement>(Pawn);
		Pawn->AddInstanceComponent(Movement);
		Movement->RegisterComponent();
		auto* Audio = NewObject<ULimenStepAudioTestComponent>(Pawn);
		Pawn->AddInstanceComponent(Audio);
		Audio->RegisterComponent();
		Audio->BeginPlay();
		TestNull(TEXT("No AI system in isolated world"), World->GetAISystem());
		Movement->Velocity = FVector(600.0, 0.0, 0.0);
		Audio->PlayStepAudio();
		TestTrue(TEXT("Audible movement tolerates missing perception system"), Audio->HasBegunPlay());
		Audio->EndPlay(EEndPlayReason::Destroyed);
		Audio->PlayStepAudio();
		TestFalse(TEXT("Ended component cannot restart playback"), Audio->IsPlaying());
	}
	auto* Detached = NewObject<ULimenStepAudioTestComponent>();
	Detached->PlayStepAudio();
	Detached->TickComponent(1.f / 32.f, LEVELTICK_All, nullptr);
	TestFalse(TEXT("Detached component remains stopped"), Detached->IsPlaying());
	World->DestroyWorld(false);
	return true;
}

#endif