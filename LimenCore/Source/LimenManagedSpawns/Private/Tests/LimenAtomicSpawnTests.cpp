// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LimenAtomicSpawner.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Managers/LimenAtomicSpawnManager.h"
#include "Misc/AutomationTest.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

namespace
{
	struct FAtomicSpawnTestWorld
	{
		UWorld* World;
		ALimenAtomicSpawnManager* Manager;

		FAtomicSpawnTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			Manager = World->SpawnActor<ALimenAtomicSpawnManager>();
		}

		~FAtomicSpawnTestWorld() { World->DestroyWorld(false); }

		ULimenAtomicSpawner* AddSpawner(FName Tag)
		{
			AActor* Owner = World->SpawnActor<AActor>();
			ULimenAtomicSpawner* Spawner = NewObject<ULimenAtomicSpawner>(Owner);
			Owner->AddInstanceComponent(Spawner);
			if (!Tag.IsNone()) Spawner->ComponentTags.Add(Tag);
			Spawner->RegisterComponent();
			Spawner->Activate();
			return Spawner;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAtomicSpawnBatchTest, "Limen.ManagedSpawns.BatchesAndTags",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAtomicSpawnBatchTest::RunTest(const FString& Parameters)
{
	ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!TestNotNull(TEXT("Global random subsystem exists"), Random)) return false;
	TGuardValue<FRandomStream> Restore(Random->GetGlobalRandomStream().Get(), FRandomStream(173));
	FAtomicSpawnTestWorld Context;
	ULimenAtomicSpawner* Default = Context.AddSpawner(NAME_None);
	ULimenAtomicSpawner* First = Context.AddSpawner(TEXT("Loot"));
	ULimenAtomicSpawner* Second = Context.AddSpawner(TEXT("Loot"));
	ULimenAtomicSpawner* Third = Context.AddSpawner(TEXT("Loot"));
	ULimenAtomicSpawner* Disabled = Context.AddSpawner(TEXT("Loot"));
	Disabled->Deactivate();
	FAtomicSpawnParameters Request;
	TestEqual(TEXT("Default positive minimum permits a single spawn"), Context.Manager->SpawnItems({ Request }).Num(), 1);
	TestEqual(TEXT("Default tag uses untagged spawner"), Default->GetSpawnedItemsCount(), 1);
	Request.SpawnTag = TEXT("Loot");
	Request.TotalAmount = 5;
	Request.MinAmountPerSpawner = 2;
	Request.MaxAmountPerSpawner = 2;
	const TArray<AActor*> Spawned = Context.Manager->SpawnItems({ Request });
	TestEqual(TEXT("Final batch clamps to requested total"), Spawned.Num(), 5);
	TSet<AActor*> Unique;
	for (AActor* Actor : Spawned)
	{
		TestTrue(TEXT("Returned actors are valid"), IsValid(Actor));
		Unique.Add(Actor);
	}
	TestEqual(TEXT("Returned actors are distinct"), Unique.Num(), Spawned.Num());
	TestEqual(TEXT("Tagged spawners account for every returned actor"),
		First->GetSpawnedItemsCount() + Second->GetSpawnedItemsCount() + Third->GetSpawnedItemsCount(), 5);
	TestTrue(TEXT("Each spawner stays within batch maximum"), First->GetSpawnedItemsCount() <= 2 &&
		Second->GetSpawnedItemsCount() <= 2 && Third->GetSpawnedItemsCount() <= 2);
	TestEqual(TEXT("Inactive spawner is excluded"), Disabled->GetSpawnedItemsCount(), 0);
	TestEqual(TEXT("Tagged request excludes untagged spawner"), Default->GetSpawnedItemsCount(), 1);
	const int32 FirstBefore = First->GetSpawnedItemsCount();
	const int32 SecondBefore = Second->GetSpawnedItemsCount();
	const int32 ThirdBefore = Third->GetSpawnedItemsCount();
	Request.TotalAmount = 6;
	Request.MinAmountPerSpawner = 1;
	TestEqual(TEXT("Repeated passes fill exact available capacity"), Context.Manager->SpawnItems({ Request }).Num(), 6);
	TestEqual(TEXT("First spawner cap applies across passes"), First->GetSpawnedItemsCount() - FirstBefore, 2);
	TestEqual(TEXT("Second spawner cap applies across passes"), Second->GetSpawnedItemsCount() - SecondBefore, 2);
	TestEqual(TEXT("Third spawner cap applies across passes"), Third->GetSpawnedItemsCount() - ThirdBefore, 2);
	Request.bUseMaxAmountPerSpawner = false;
	Request.MinAmountPerSpawner = 2;
	Request.MaxAmountPerSpawner = 0;
	Request.TotalAmount = 1;
	TestEqual(TEXT("Disabled maximum does not constrain the minimum or final remainder"),
		Context.Manager->SpawnItems({ Request }).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAtomicSpawnEmptyTest, "Limen.ManagedSpawns.EmptyRequests",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAtomicSpawnEmptyTest::RunTest(const FString& Parameters)
{
	FAtomicSpawnTestWorld Context;
	TestEqual(TEXT("Empty request has no output"), Context.Manager->SpawnItems(TArray<FAtomicSpawnParameters>()).Num(), 0);
	FAtomicSpawnParameters Request;
	Request.TotalAmount = 0;
	TestEqual(TEXT("Zero requested actors needs no spawner"), Context.Manager->SpawnItems({ Request }).Num(), 0);
	ULimenAtomicSpawner* Spawner = Context.AddSpawner(NAME_None);
	TestEqual(TEXT("Null class is a safe spawner no-op"), Spawner->SpawnItem(nullptr, 1, true).Num(), 0);
	Spawner->Deactivate();
	TestEqual(TEXT("Inactive spawner does not spawn"), Spawner->SpawnItem(AActor::StaticClass(), 1, true).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAtomicSpawnFailureTest, "Limen.ManagedSpawns.FailedSpawnWithFloorSnap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAtomicSpawnFailureTest::RunTest(const FString& Parameters)
{
	ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get();
	if (!TestNotNull(TEXT("Global random subsystem exists"), Random)) return false;
	TGuardValue<FRandomStream> Restore(Random->GetGlobalRandomStream().Get(), FRandomStream(173));
	ULimenAtomicSpawner* Detached = NewObject<ULimenAtomicSpawner>();
	Detached->Activate();
	TestEqual(TEXT("Spawner without a world is a safe no-op"), Detached->SpawnItem(AActor::StaticClass(), 1, true).Num(), 0);
	FAtomicSpawnTestWorld Context;
	ULimenAtomicSpawner* Spawner = Context.AddSpawner(NAME_None);
	TestTrue(TEXT("Failure fixture uses an abstract actor class"), AController::StaticClass()->HasAnyClassFlags(CLASS_Abstract));
	AddExpectedError(TEXT("SpawnActor failed because class Controller is abstract"), EAutomationExpectedErrorFlags::Contains, 2);
	TestEqual(TEXT("Failed spawn is not passed to floor snapping"), Spawner->SpawnItem(AController::StaticClass(), 1, true).Num(), 0);
	FAtomicSpawnParameters Request;
	Request.ActorClass = AController::StaticClass();
	Request.bSnapToFloor = true;
	TestEqual(TEXT("Manager stops when every spawn fails"), Context.Manager->SpawnItems({ Request }).Num(), 0);
	TestEqual(TEXT("Failed actors are not recorded"), Spawner->GetSpawnedItemsCount(), 0);
	return true;
}

#endif