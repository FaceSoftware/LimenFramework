// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Tests/LimenProceduralMapTestTypes.h"
#include "Async/TaskGraphInterfaces.h"
#include "HAL/RunnableThread.h"
#include "UObject/GarbageCollection.h"

struct FLimenMapAlgorithmTestAccess
{
	static void Join(ULimenMapAlgorithm* Algorithm)
	{
		if (Algorithm->MapGenerationThread) { Algorithm->MapGenerationThread->WaitForCompletion(); }
	}

	static bool HasThread(ULimenMapAlgorithm* Algorithm) { return Algorithm->MapGenerationThread.IsValid(); }
};

namespace
{
	struct FLimenAlgorithmFixture
	{
		TStrongObjectPtr<ULimenAutomationMapAlgorithm> Algorithm{NewObject<ULimenAutomationMapAlgorithm>()};
		TStrongObjectPtr<ULimenAutomationMapParameters> Parameters{NewObject<ULimenAutomationMapParameters>()};
		TSharedPtr<FLimenAlgorithmThreadState, ESPMode::ThreadSafe> State = MakeShared<FLimenAlgorithmThreadState, ESPMode::ThreadSafe>();

		FLimenAlgorithmFixture() { Algorithm->State = State; }
		~FLimenAlgorithmFixture()
		{
			static_cast<FRunnable*>(Algorithm.Get())->Stop();
			State->Release->Trigger();
			FLimenMapAlgorithmTestAccess::Join(Algorithm.Get());
			Algorithm->ConditionalBeginDestroy();
			Drain();
		}

		static void Drain() { FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread); }
		void Finish()
		{
			State->Release->Trigger();
			FLimenMapAlgorithmTestAccess::Join(Algorithm.Get());
			Drain();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDelegateOwnershipTest, "Limen.ProceduralGeneration.Algorithm.OwnsCompletionDelegate",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDelegateOwnershipTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	int32 Rebound = 0;
	FLimenAlgorithmFixture Fixture;
	const FGuid Id(1, 2, 3, 4);
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
	{
		++Completed;
		TestTrue(TEXT("Success"), bSuccess);
		TestTrue(TEXT("Request identity preserved"), MapId == Id);
		TestNotNull(TEXT("Generated map"), Map);
		TestTrue(TEXT("Completion runs on game thread"), IsInGameThread());
	});
	Fixture.Algorithm->CreateMap(Id, Fixture.Parameters.Get(), Callback);
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Rebound; });
	Fixture.Finish();
	TestTrue(TEXT("GenerateMap really ran on a worker"), Fixture.State->bOffGameThread.Load());
	TestEqual(TEXT("Original callback copied at dispatch"), Completed, 1);
	TestEqual(TEXT("Rebinding caller delegate does not redirect result"), Rebound, 0);
	Fixture.Drain();
	TestEqual(TEXT("Completion is delivered once"), Completed, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmSupersededRequestTest, "Limen.ProceduralGeneration.Algorithm.SupersededQueuedCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmSupersededRequestTest::RunTest(const FString& Parameters)
{
	int32 OldCompleted = 0;
	int32 NewCompleted = 0;
	FLimenAlgorithmFixture Fixture;
	const FGuid NewId(5, 6, 7, 8);
	ULimenMapAlgorithm::FAlgorithmFinish OldCallback;
	ULimenMapAlgorithm::FAlgorithmFinish NewCallback;
	OldCallback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++OldCompleted; });
	NewCallback.BindLambda([&](bool bSuccess, const FGuid& Id, ULimenProceduralMap* Map)
	{
		++NewCompleted;
		TestTrue(TEXT("Replacement succeeds"), bSuccess);
		TestTrue(TEXT("Replacement id"), Id == NewId);
		TestNotNull(TEXT("Replacement owns its result"), Map);
	});
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), OldCallback);
	FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
	Fixture.Algorithm->CreateMap(NewId, Fixture.Parameters.Get(), NewCallback);
	Fixture.Finish();
	TestEqual(TEXT("Superseded completion suppressed"), OldCompleted, 0);
	TestEqual(TEXT("Only replacement delivered"), NewCompleted, 1);
	TestEqual(TEXT("Both requests generated"), Fixture.State->GenerationCount.Load(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmCancellationTest, "Limen.ProceduralGeneration.Algorithm.StopSuppressesCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmCancellationTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	Fixture.Algorithm->bWaitForCancellation = true;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000));
	static_cast<FRunnable*>(Fixture.Algorithm.Get())->Stop();
	Fixture.Finish();
	TestTrue(TEXT("Worker observes cooperative cancellation"), Fixture.State->bObservedCancellation.Load());
	TestFalse(TEXT("Cancellation does not rely on timeout"), Fixture.State->bTimedOut.Load());
	TestTrue(TEXT("Stopped worker finished before teardown"), Fixture.State->bFinished.Load());
	TestEqual(TEXT("Cancelled request cannot publish success"), Completed, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDestructionTest, "Limen.ProceduralGeneration.Algorithm.DestroySuppressesQueuedCompletion",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDestructionTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	FLimenMapAlgorithmTestAccess::Join(Fixture.Algorithm.Get());
	Fixture.Algorithm->ConditionalBeginDestroy();
	TestFalse(TEXT("Destruction releases joined thread handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
	Fixture.Drain();
	TestEqual(TEXT("Destroyed algorithm cannot deliver queued completion"), Completed, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmParametersLifetimeTest, "Limen.ProceduralGeneration.Algorithm.ParametersSurviveWorkerGC",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmParametersLifetimeTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	TWeakObjectPtr<ULimenAutomationMapParameters> WeakParameters(Fixture.Parameters.Get());
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid&, ULimenProceduralMap*) { if (bSuccess) { ++Completed; } });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000));
	Fixture.Parameters.Reset();
	CollectGarbage(RF_NoFlags);
	TestTrue(TEXT("In-flight request retains parameters"), WeakParameters.IsValid());
	Fixture.Finish();
	TestEqual(TEXT("Request completes after collection"), Completed, 1);
	CollectGarbage(RF_NoFlags);
	TestFalse(TEXT("Completion releases parameters"), WeakParameters.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmActiveDestructionTest, "Limen.ProceduralGeneration.Algorithm.DestroyCancelsAndJoinsActiveWorker",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmActiveDestructionTest::RunTest(const FString& Parameters)
{
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	Fixture.State->Release->Reset();
	Fixture.Algorithm->bWaitForCancellation = true;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool, const FGuid&, ULimenProceduralMap*) { ++Completed; });
	Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get(), Callback);
	if (!TestTrue(TEXT("Worker reached generation gate"), Fixture.State->Started->Wait(5000))) { return false; }
	Fixture.Algorithm->ConditionalBeginDestroy();
	TestTrue(TEXT("Destruction requests cooperative cancellation"), Fixture.State->bObservedCancellation.Load());
	TestTrue(TEXT("Destruction joins before returning"), Fixture.State->bFinished.Load());
	TestFalse(TEXT("Destruction does not rely on timeout"), Fixture.State->bTimedOut.Load());
	TestFalse(TEXT("Destruction releases worker handle"), FLimenMapAlgorithmTestAccess::HasThread(Fixture.Algorithm.Get()));
	Fixture.Drain();
	TestEqual(TEXT("Destroyed active request never calls back"), Completed, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmDeterminismTest, "Limen.ProceduralGeneration.Algorithm.SyncThreadedDeterminismAndResultLifetime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmDeterminismTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenAutomationProceduralMap> First;
	TStrongObjectPtr<ULimenAutomationProceduralMap> Threaded;
	int32 Completed = 0;
	FLimenAlgorithmFixture Fixture;
	First.Reset(Cast<ULimenAutomationProceduralMap>(Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get())));
	if (!TestNotNull(TEXT("Synchronous result"), First.Get())) { return false; }
	const TArray<uint32> OriginalSamples = First->Samples;
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid&, ULimenProceduralMap* Map)
	{
		++Completed;
		TestTrue(TEXT("Threaded generation succeeds"), bSuccess);
		Threaded.Reset(Cast<ULimenAutomationProceduralMap>(Map));
	});
	Fixture.Algorithm->CreateMap(FGuid(5, 6, 7, 8), Fixture.Parameters.Get(), Callback);
	Fixture.Finish();
	TestEqual(TEXT("One threaded completion"), Completed, 1);
	if (!TestNotNull(TEXT("Threaded result"), Threaded.Get())) { return false; }
	TestTrue(TEXT("Same seed gives same sync and threaded output"), Threaded->Samples == OriginalSamples);
	TestTrue(TEXT("Requests have distinct map instances"), Threaded.Get() != First.Get());
	TestFalse(TEXT("Reusing algorithm must not destroy caller-owned result"), First->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed));
	Fixture.Parameters->Seed = 54321;
	ULimenAutomationProceduralMap* Different = Cast<ULimenAutomationProceduralMap>(Fixture.Algorithm->CreateMap(FGuid(9, 10, 11, 12), Fixture.Parameters.Get()));
	if (TestNotNull(TEXT("Different-seed result"), Different))
	{
		TestTrue(TEXT("Different seed changes generated payload"), Different->Samples != OriginalSamples);
	}
	TestTrue(TEXT("Retained result is immutable across reuse"), First->Samples == OriginalSamples);
	TestEqual(TEXT("Generation does not modify input seed"), Fixture.Parameters->Seed, 54321);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenAlgorithmInvalidRequestTest, "Limen.ProceduralGeneration.Algorithm.InvalidRequestsFailWithoutGeneration",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenAlgorithmInvalidRequestTest::RunTest(const FString& Parameters)
{
	FLimenAlgorithmFixture Fixture;
	TestNull(TEXT("Null parameters rejected synchronously"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), nullptr));
	TestNull(TEXT("Invalid id rejected synchronously"), Fixture.Algorithm->CreateMap(FGuid(), Fixture.Parameters.Get()));
	Fixture.Algorithm->bNullMapClass = true;
	TestNull(TEXT("Null map class rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Algorithm->bNullMapClass = false;
	Fixture.Algorithm->bAbstractMapClass = true;
	TestNull(TEXT("Abstract map class rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Algorithm->bAbstractMapClass = false;
#if WITH_EDITOR
	Fixture.Parameters->bInvalid = true;
	TestNull(TEXT("Invalid parameter validation rejected"), Fixture.Algorithm->CreateMap(FGuid(1, 2, 3, 4), Fixture.Parameters.Get()));
	Fixture.Parameters->bInvalid = false;
#endif
	int32 Failed = 0;
	const FGuid Id(1, 2, 3, 4);
	ULimenMapAlgorithm::FAlgorithmFinish Callback;
	Callback.BindLambda([&](bool bSuccess, const FGuid& MapId, ULimenProceduralMap* Map)
	{
		++Failed;
		TestFalse(TEXT("Invalid request reports failure"), bSuccess);
		TestTrue(TEXT("Failure preserves requested id"), MapId == Id);
		TestNull(TEXT("Failure has no map"), Map);
	});
	Fixture.Algorithm->CreateMap(Id, nullptr, Callback);
	Fixture.Finish();
	TestEqual(TEXT("Invalid request completes exactly once"), Failed, 1);
	TestEqual(TEXT("Invalid inputs never reach GenerateMap"), Fixture.State->GenerationCount.Load(), 0);
	return true;
}

#endif