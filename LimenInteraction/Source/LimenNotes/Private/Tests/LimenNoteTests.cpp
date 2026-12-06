// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenNoteTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenNoteWorldTest, "Limen.Interaction.Notes.WorldTextAndMissingClass",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenNoteWorldTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Missing note class returns empty text"), ALimenNote::GetNoteText(nullptr).IsEmpty());
	TestTrue(TEXT("Default note text empty"), ALimenNote::GetNoteText(ALimenNote::StaticClass()).IsEmpty());
	TestEqual(TEXT("Class lookup returns configured default text"), ALimenNote::GetNoteText(ALimenNoteTestActor::StaticClass()).ToString(), FString(TEXT("Headless note text")));
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	ALimenNoteTestActor* First = World->SpawnActor<ALimenNoteTestActor>();
	ALimenNoteTestActor* Second = World->SpawnActor<ALimenNoteTestActor>();
	bool bSpawned = TestNotNull(TEXT("First note spawned"), First) && TestNotNull(TEXT("Second note spawned"), Second);
	if (bSpawned)
	{
		First->DispatchBeginPlay();
		Second->DispatchBeginPlay();
		TestTrue(TEXT("Note enters play headlessly"), First->HasActorBegunPlay());
		TestEqual(TEXT("Instance starts with class text"), First->GetNoteText().ToString(), FString(TEXT("Headless note text")));
		First->SetTestText(FText::FromString(TEXT("Instance override")));
		TestEqual(TEXT("Instance text override returned"), First->GetNoteText().ToString(), FString(TEXT("Instance override")));
		TestEqual(TEXT("Other actor retains its text"), Second->GetNoteText().ToString(), FString(TEXT("Headless note text")));
		TestEqual(TEXT("Instance override leaves class default unchanged"), ALimenNote::GetNoteText(ALimenNoteTestActor::StaticClass()).ToString(), FString(TEXT("Headless note text")));
	}
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return bSpawned;
}

#endif