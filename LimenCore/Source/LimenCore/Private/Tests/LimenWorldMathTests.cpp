// Copyright Face Software. All Rights Reserved.

/** @brief Automation tests for world-aware math: actor/pawn rotation, closest-object queries and cone traces. */
#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "BlueprintLibraries/LimenMath.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Namespaces/LimenCoreMath.h"

namespace
{
	/** @brief RAII fixture creating a physics-enabled game world with a helper to add blocking box components. */
	struct FLimenTestWorld
	{
		/** @brief Physics-enabled game world owned by this fixture. */
		UWorld* World;

		/** @brief Creates the physics-enabled game world. */
		FLimenTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
		}

		/** @brief Destroys the game world owned by this fixture. */
		~FLimenTestWorld()
		{
			World->DestroyWorld(false);
		}

		/**
		 * @brief Adds a registered 1-unit blocking box as the actor's root component and positions the actor.
		 * @param Actor Actor to attach the box to.
		 * @param Location Final actor location.
		 * @return The created box component.
		 */
		UBoxComponent* AddBox(AActor* Actor, const FVector& Location)
		{
			UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
			Box->SetBoxExtent(FVector(1));
			Actor->SetRootComponent(Box);
			Actor->AddInstanceComponent(Box);
			Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
			Box->RegisterComponent();
			Actor->SetActorLocation(Location);
			return Box;
		}
	};
}

/** @brief Verifies actor and pawn rotation around a point, including control rotation updates. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenActorRotationTest, "Limen.Core.Math.ActorRotation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenActorRotationTest::RunTest(const FString& Parameters)
{
	FLimenTestWorld Fixture;
	const FVector Pivot(10, 20, 30);
	const FTransform Input(FRotator(20, 30, 40), Pivot + FVector(10, 0, 0), FVector(2, 3, 4));
	const FTransform Expected = ULimenMath::RotateTransform(Input, Pivot, 90);
	AActor* Actor = Fixture.World->SpawnActor<AActor>();
	Fixture.AddBox(Actor, Input.GetLocation());
	Actor->SetActorTransform(Input);
	ULimenMath::RotateActorAroundPoint(Actor, Pivot, 90);
	TestTrue(TEXT("Actor matches transform rotation and preserves scale"), Actor->GetActorTransform().Equals(Expected));
	ULimenMath::RotateActorAroundPoint(nullptr, Pivot, 90);

	APlayerController* Controller = Fixture.World->SpawnActor<APlayerController>();
	TestFalse(TEXT("Unpossessed controller cannot rotate pawn"), ULimenMath::RotatePawnAroundPoint(Controller, Pivot, 90));
	APawn* Pawn = Fixture.World->SpawnActor<APawn>();
	Fixture.AddBox(Pawn, Input.GetLocation());
	Controller->Possess(Pawn);
	Pawn->SetActorTransform(Input);
	TestTrue(TEXT("Possessed pawn rotation succeeds"), ULimenMath::RotatePawnAroundPoint(Controller, Pivot, 90));
	TestTrue(TEXT("Pawn matches transform rotation and preserves scale"), Pawn->GetActorTransform().Equals(Expected));
	TestTrue(TEXT("Control rotation follows pawn"), Controller->GetControlRotation().Equals(Expected.Rotator()));
	return true;
}

/** @brief Verifies closest actor/component queries, null handling and class filtering. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenClosestObjectTest, "Limen.Core.Math.ClosestObjects",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenClosestObjectTest::RunTest(const FString& Parameters)
{
	FLimenTestWorld Fixture;
	AActor* Near = Fixture.World->SpawnActor<AActor>();
	UBoxComponent* NearBox = Fixture.AddBox(Near, FVector(10, 0, 0));
	AActor* Far = Fixture.World->SpawnActor<AActor>();
	UBoxComponent* FarBox = Fixture.AddBox(Far, FVector(100, 0, 0));
	const TArray<AActor*> Actors = {nullptr, Far, Near};
	TestTrue(TEXT("Closest actor ignores null entries"), ULimenMath::GetClosestActorTo(FVector::ZeroVector, Actors) == Near);
	TestTrue(TEXT("Closest class-filtered actor"), ULimenMath::GetClosestActorOfClassTo(FVector::ZeroVector, Actors, AActor::StaticClass()) == Near);
	TestNull(TEXT("Class filtering excludes unmatched actors"), ULimenMath::GetClosestActorOfClassTo(FVector::ZeroVector, Actors, APawn::StaticClass()));
	const TArray<UPrimitiveComponent*> Components = {nullptr, FarBox, NearBox};
	float DistanceSquared = -1;
	TestTrue(TEXT("Closest component ignores null entries"), ULimenMath::GetClosestComponentTo(FVector::ZeroVector, Components, DistanceSquared) == NearBox);
	TestEqual(TEXT("Distance is to box surface"), DistanceSquared, 81.f);
	const TArray<UBoxComponent*> Boxes = {nullptr, FarBox, NearBox};
	TestTrue(TEXT("Template closest component agrees"), ULimenMath::GetClosestComponentTo<UBoxComponent>(FVector::ZeroVector, Boxes, &DistanceSquared) == NearBox);
	TestEqual(TEXT("Template reports surface distance"), DistanceSquared, 81.f);
	return true;
}

/** @brief Verifies cone traces find blocking hits inside the cone and reject invalid inputs. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenConeTraceTest, "Limen.Core.Math.ConeTrace",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenConeTraceTest::RunTest(const FString& Parameters)
{
	FLimenTestWorld Fixture;
	const FVector Apex(1000, 2000, 3000);
	const FConeData Cone = FConeData::FromAngle(Apex, FRotator(0, 90, 0).Quaternion(), 20.f, 100.f);
	AActor* Inside = Fixture.World->SpawnActor<AActor>();
	Fixture.AddBox(Inside, Apex + FVector(0, 30, 0));
	AActor* Outside = Fixture.World->SpawnActor<AActor>();
	Fixture.AddBox(Outside, Apex + FVector(200, 30, 0));
	TArray<FHitResult> Hits;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(LimenConeTest), false);
	const FCollisionResponseParams ResponseParams;
	TestTrue(TEXT("Rotated translated cone finds an early blocking hit"), ULimenMath::ConeTraceMultiByProfile(
		Fixture.World, Cone, TEXT("BlockAllDynamic"), Hits, QueryParams, ResponseParams, 0.1f));
	TestEqual(TEXT("Repeated hits are deduplicated and outside actor excluded"), Hits.Num(), 1);
	if (Hits.Num() == 1)
	{
		TestTrue(TEXT("Found the inside actor"), Hits[0].GetActor() == Inside);
	}
	TestFalse(TEXT("Null world is rejected"), ULimenMath::ConeTraceMultiByProfile(
		nullptr, Cone, TEXT("BlockAllDynamic"), Hits, QueryParams, ResponseParams, 0.1f));
	TestTrue(TEXT("Rejected trace clears stale results"), Hits.IsEmpty());
	TestFalse(TEXT("Zero resolution is rejected"), ULimenMath::ConeTraceMultiByProfile(
		Fixture.World, Cone, TEXT("BlockAllDynamic"), Hits, QueryParams, ResponseParams, 0.f));
	TestFalse(TEXT("Default cone is rejected"), ULimenMath::ConeTraceMultiByProfile(
		Fixture.World, FConeData(), TEXT("BlockAllDynamic"), Hits, QueryParams, ResponseParams, 0.1f));
	return true;
}

#endif