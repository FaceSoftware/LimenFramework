// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenArchiveTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UMG/LimenArchiveDisplayWidget.h"
#include "UObject/StrongObjectPtr.h"

/** Verifies archive registration, notifications, and read-state saving. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenArchiveRegistrationTest, "Limen.Interaction.Archives.RegistrationAndReadSave",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises registration and read-state save behavior. */
bool FLimenArchiveRegistrationTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenArchiveTestSubsystem> Storage(NewObject<ULimenArchiveTestSubsystem>(GameInstance.Get()));
	TStrongObjectPtr<ULimenArchiveTestObserver> Observer(NewObject<ULimenArchiveTestObserver>());
	Storage->OnArchiveAdded.AddDynamic(Observer.Get(), &ULimenArchiveTestObserver::ArchiveAdded);
	TestTrue(TEXT("Archive storage is dynamic"), Storage->GetStorageType() == FLimenStorageSubsystem::EStorageType::Dynamic);
	TestNull(TEXT("Absent archive lookup"), Storage->GetItem(ULimenArchiveTestEntry::StaticClass()));
	Storage->AddArchive(nullptr);
	TestTrue(TEXT("Null archive leaves registry empty"), Storage->IsStorageEmpty());
	TestEqual(TEXT("Null archive does not save"), Storage->SaveCalls, 0);
	ULimenArchiveTestEntry* Entry = NewObject<ULimenArchiveTestEntry>(Storage.Get());
	Storage->AddArchive(Entry);
	TestTrue(TEXT("Registered archive can be found"), Storage->GetItem(ULimenArchiveTestEntry::StaticClass()) == Entry);
	TestEqual(TEXT("Registration saves once"), Storage->SaveCalls, 1);
	TestEqual(TEXT("Registration notifies once"), Observer->Added, 1);
	Storage->AddArchive(Entry);
	TestEqual(TEXT("Repeated registration preserves one entry"), Storage->GetItemCount(), 1);
	TestEqual(TEXT("Repeated registration does not save again"), Storage->SaveCalls, 1);
	TestEqual(TEXT("Repeated registration does not notify again"), Observer->Added, 1);
	Entry->SetHasBeenRead();
	TestTrue(TEXT("Read state changes"), Entry->HasBeenRead());
	TestEqual(TEXT("Read event triggers exactly one save subscription"), Storage->SaveCalls, 2);
	FObjectSaveData Record;
	if (TestTrue(TEXT("Read-triggered snapshot contains archive"), Storage->GetCurrentSaveData()->GetObjectSaveData(0, Record)))
	{
		ULimenArchiveTestEntry* Restored = NewObject<ULimenArchiveTestEntry>(Storage.Get());
		TestTrue(TEXT("Read-triggered snapshot deserializes"), Record.LoadData(Restored));
		TestTrue(TEXT("Read-triggered snapshot contains current read state"), Restored->HasBeenRead());
	}
	return true;
}

/** Verifies dynamic archive persistence and paragraph text behavior. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenArchivePersistenceTest, "Limen.Interaction.Archives.DynamicPersistenceAndText",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises archive restoration, read-state persistence, and full-text generation. */
bool FLimenArchivePersistenceTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenArchiveTestEntry> Source(NewObject<ULimenArchiveTestEntry>());
	TestFalse(TEXT("New archive unread"), Source->HasBeenRead());
	TestTrue(TEXT("Empty archive has empty text"), Source->GetFullText().IsEmpty());
	TestNull(TEXT("Unset image is absent"), Source->GetImage());
	TestTrue(TEXT("Unset display widget is absent"), Source->GetDisplayWidgetClass() == nullptr);
	TStrongObjectPtr<ULimenArchiveTestEntry> TextEntry(NewObject<ULimenArchiveTestEntry>());
	TextEntry->SetTestParagraphs({FText::FromString(TEXT("First")), FText::FromString(TEXT("Second"))});
	TestEqual(TEXT("Paragraphs preserved"), TextEntry->GetParagraphs().Num(), 2);
	TestEqual(TEXT("Full text joins paragraph separators"), TextEntry->GetFullText().ToString(), FString(TEXT("First\n\nSecond\n\n")));
	TestEqual(TEXT("Cached full text remains stable"), TextEntry->GetFullText().ToString(), FString(TEXT("First\n\nSecond\n\n")));
	Source->SetHasBeenRead();
	FObjectSaveData SavedRecord(Source.Get());
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenArchiveTestSubsystem> Storage(NewObject<ULimenArchiveTestSubsystem>(GameInstance.Get()));
	Storage->GenerateNewSaveData()->AddObjectSaveData(SavedRecord);
	Storage->Load();
	TestEqual(TEXT("Dynamic restore registers one archive"), Storage->GetItemCount(), 1);
	ULimenArchive* Restored = Cast<ULimenArchive>(Storage->GetItem(ULimenArchiveTestEntry::StaticClass()));
	if (!TestNotNull(TEXT("Archive restored by saved class"), Restored)) { return false; }
	TestTrue(TEXT("Restore creates a distinct object"), Restored != Source.Get());
	TestTrue(TEXT("SaveGame read flag persists"), Restored->HasBeenRead());
	TestEqual(TEXT("Loading does not write another save"), Storage->SaveCalls, 0);
	Restored->SetHasBeenRead();
	TestEqual(TEXT("Restored archive receives one save subscription"), Storage->SaveCalls, 1);
	return true;
}

/** Verifies archive pickups handle missing world context and configuration safely. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenArchiveMissingContextTest, "Limen.Interaction.Archives.WorldMissingValues",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises pickup behavior when archive configuration or its subsystem is unavailable. */
bool FLimenArchiveMissingContextTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	ALimenArchiveTestActor* Item = World->SpawnActor<ALimenArchiveTestActor>();
	bool bSpawned = TestNotNull(TEXT("Archive item spawned"), Item);
	if (bSpawned)
	{
		TestFalse(TEXT("Unset archive class is not registered"), Item->HasAlreadyBeenArchived());
		Item->DispatchBeginPlay();
		TestTrue(TEXT("Archive item begins play without game instance"), Item->HasActorBegunPlay());
		Item->Interact(nullptr, nullptr);
		TestFalse(TEXT("Unbound item remains available"), Item->IsHidden());
		TestFalse(TEXT("Unbound item does not start continuous interaction"), Item->IsBeingContinuouslyInteracted());
		Item->SetTestArchiveClass(ULimenArchiveTestEntry::StaticClass());
		TestFalse(TEXT("Missing archive subsystem is not registered"), Item->HasAlreadyBeenArchived());
		Item->Interact(nullptr, nullptr);
		TestFalse(TEXT("Missing subsystem does not consume item"), Item->IsHidden());
		TestFalse(TEXT("Missing subsystem does not start continuous interaction"), Item->IsBeingContinuouslyInteracted());
		TestFalse(TEXT("Rejected archive interaction is not recorded as successful"), Item->HasBeenInteracted());
	}
	World->DestroyWorld(false);
	GEngine->DestroyWorldContext(World);
	return bSpawned;
}

#endif