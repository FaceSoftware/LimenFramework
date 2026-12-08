// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenGameplayAssessmentTypes.h"
#include "Components/Interaction/LimenLineTraceInteractionComponent.h"
#include "Components/LimenInventoryComponent.h"
#include "Components/LimenSlotInventoryComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "SaveGames/LimenSaveData.h"
#include "UObject/StrongObjectPtr.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGameplayAssessmentTest, "Limen.Interaction.Gameplay.InteractInventoryEquipUseSaveRestore",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises interaction, pickup, equipment, save, and restoration as one gameplay flow. */
bool FLimenGameplayAssessmentTest::RunTest(const FString& Parameters)
{
	struct FWorldScope
	{
		/** Temporary gameplay world used by the assessment. */
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		/** Registers and initializes the temporary gameplay world. */
		FWorldScope()
		{
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
		}
		/** Destroys the world and releases its engine world context. */
		~FWorldScope() { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); }
	} Scope;
	auto* Controller = Scope.World->SpawnActor<APlayerController>();
	auto* Pawn = Scope.World->SpawnActor<APawn>();
	auto* Tool = Scope.World->SpawnActor<ALimenAssessmentTool>(FVector(100, 0, 0), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Player controller"), Controller) || !TestNotNull(TEXT("Player pawn"), Pawn) || !TestNotNull(TEXT("Tool"), Tool)) { return false; }
	Controller->SetAsLocalPlayerController();
	Controller->Possess(Pawn);
	Pawn->DispatchBeginPlay();
	Tool->DispatchBeginPlay();
	auto* Inventory = NewObject<ULimenInventoryComponent>(Pawn);
	Inventory->RegisterComponent();
	if (!Inventory->HasBeenInitialized()) { Inventory->InitializeComponent(); }
	auto* Slots = NewObject<ULimenSlotInventoryComponent>(Pawn);
	Slots->FindOrAddSlot(TEXT("Tool")).AllowedClasses.Add(ALimenAssessmentTool::StaticClass());
	Slots->RegisterComponent();
	if (!Slots->HasBeenInitialized()) { Slots->InitializeComponent(); }
	auto* Interaction = NewObject<ULimenLineTraceInteractionComponent>(Pawn);
	Interaction->RegisterComponent();
	Interaction->SetupInteractionParams(Controller, Pawn);
	int32 Interactions = 0;
	Interaction->OnInteract.AddLambda([&](AActor* Actor, ULimenInteractableComponent*)
	{
		++Interactions;
		TestTrue(TEXT("Player interaction identifies tool"), Actor == Tool);
		TestTrue(TEXT("Gameplay pickup adds tool"), Inventory->AddItem(Tool));
	});
	TestTrue(TEXT("Player explicitly targets tool through interaction component"), Interaction->Interact(static_cast<const AActor*>(Tool)));
	Interaction->StopInteraction();
	TestEqual(TEXT("Pickup callback exactly once"), Interactions, 1);
	TestTrue(TEXT("Real item interaction records use"), Tool->HasBeenInteracted());
	Interaction->OnInteract.Clear();
	TestTrue(TEXT("Inventory retains exact pickup identity"), Inventory->ContainsItem(Tool));
	TestTrue(TEXT("Inventory tool equips"), Slots->AddItem(TEXT("Tool"), Tool));
	TestFalse(TEXT("Duplicate equip rejected"), Slots->AddItem(TEXT("Tool"), Tool));
	TestTrue(TEXT("Equipped tool activates"), Tool->ActivateTool());
	Tool->SetUniqueName(TEXT("AssessmentTool"));
	const auto Snapshot = Inventory->SaveInventory();
	if (!TestEqual(TEXT("One saved inventory identity"), Snapshot.Num(), 1)) { return false; }
	TStrongObjectPtr<ULimenGameplayAssessmentSave> Save(NewObject<ULimenGameplayAssessmentSave>());
	for (const auto& Item : Snapshot) { Save->InventoryClasses.Add(Item.GetObject()->GetClass()); }
	Save->EquippedSlot = Tool->DefaultSlot();
	Save->AddActorSaveData(Tool);
	TArray<uint8> Bytes;
	if (!TestTrue(TEXT("Save system record serializes to memory without disk assets"), UGameplayStatics::SaveGameToMemory(Save.Get(), Bytes))) { return false; }
	TestTrue(TEXT("Unequip before session teardown"), Slots->GetItem(Tool));
	TestTrue(TEXT("Remove original inventory identity"), Inventory->GetItem(Tool));
	Tool->Destroy();
	Save.Reset();
	TStrongObjectPtr<ULimenGameplayAssessmentSave> Loaded(Cast<ULimenGameplayAssessmentSave>(UGameplayStatics::LoadGameFromMemory(Bytes)));
	if (!TestTrue(TEXT("Memory save reloads"), Loaded.IsValid())) { return false; }
	FActorSaveData Record;
	if (!TestTrue(TEXT("Reloaded save contains tool record"), Loaded->GetActorSaveData(0, Record))) { return false; }
	TestEqual(TEXT("Equipped slot survives memory save"), Loaded->EquippedSlot, FName(TEXT("Tool")));
	const auto Restored = Inventory->LoadInventory(Loaded->InventoryClasses);
	if (!TestEqual(TEXT("Class manifest reconstructs one inventory item"), Restored.Num(), 1)) { return false; }
	auto* RestoredTool = Cast<ALimenAssessmentTool>(Restored[0].GetObject());
	if (!TestNotNull(TEXT("Reconstructed tool class"), RestoredTool)) { return false; }
	TestTrue(TEXT("Reconstruction creates a new actor identity"), RestoredTool != Tool);
	RestoredTool->DispatchBeginPlay();
	Record.LoadData(RestoredTool);
	RestoredTool->SetUniqueName(Record.GetDeterministicId());
	TestTrue(TEXT("Tool active state survived real save serialization"), RestoredTool->IsActive());
	TestTrue(TEXT("Interaction history survived save"), RestoredTool->HasBeenInteracted());
	TestEqual(TEXT("Persistent identity survived new actor"), RestoredTool->GetUniqueDeterministicId(), FName(TEXT("AssessmentTool")));
	TestTrue(TEXT("Reconstructed identity equips in saved slot"), Slots->AddItem(Loaded->EquippedSlot, RestoredTool));
	RestoredTool->DeactivateTool();
	TestTrue(TEXT("Restored tool remains usable"), RestoredTool->ActivateTool());
	TestEqual(TEXT("Restore conserves inventory count"), Inventory->PeekItems().Num(), 1);
	TestTrue(TEXT("Equipment references reconstructed item"), Slots->PeekItemFromSlot(TEXT("Tool")).GetObject() == RestoredTool);
	return true;
}

#endif