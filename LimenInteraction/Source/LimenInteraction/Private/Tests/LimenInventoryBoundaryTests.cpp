// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenInventoryNetworkTestTypes.h"
#include "Async/TaskGraphInterfaces.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{

/** Owns the game world used to exercise inventory boundary conditions. */
struct FInventoryBoundaryWorld
{
	/** World used to spawn inventory actors and items. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** Registers the fixture world with the engine. */
	FInventoryBoundaryWorld() { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
	/** Destroys the world and releases its engine context. */
	~FInventoryBoundaryWorld()
	{
		if (World)
		{
			World->DestroyWorld(false);
			GEngine->DestroyWorldContext(World);
		}
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryInheritanceTest, "Limen.Interaction.Inventory.InheritanceIsolation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies typed inventory queries distinguish derived classes independent of insertion order. */
bool FLimenInventoryInheritanceTest::RunTest(const FString& Parameters)
{
	for (bool bDerivedFirst : {true, false})
	{
		FInventoryBoundaryWorld Fixture;
		TStrongObjectPtr<ULimenInventoryComponent> Inventory(NewObject<ULimenInventoryComponent>());
		ALimenNetworkTestItem* Base = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
		ALimenNetworkTestDerivedItem* Derived = Fixture.World->SpawnActor<ALimenNetworkTestDerivedItem>();
		TestTrue(TEXT("First class added"), Inventory->AddItem(bDerivedFirst ? Derived : Base));
		TestTrue(TEXT("Second class added"), Inventory->AddItem(bDerivedFirst ? Base : Derived));
		TestEqual(TEXT("Derived query excludes base instances regardless of insertion order"), Inventory->PeekItems(ALimenNetworkTestDerivedItem::StaticClass()).Num(), 1);
		TestEqual(TEXT("Base query includes subclasses"), Inventory->PeekItems(ALimenNetworkTestItem::StaticClass()).Num(), 2);
		TestTrue(TEXT("Derived query returns derived instance"), Inventory->PeekItem(ALimenNetworkTestDerivedItem::StaticClass()).GetObject() == Derived);
		TestEqual(TEXT("Derived removal removes only one derived instance"), Inventory->GetItems(ALimenNetworkTestDerivedItem::StaticClass()).Num(), 1);
		TestTrue(TEXT("Base instance remains after removing subclass"), Inventory->ContainsItem(Base));
		TestFalse(TEXT("Subclass is absent after removal"), Inventory->ContainsItem(Derived));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryRestoreIdentityTest, "Limen.Interaction.Inventory.RestoreDistinctIdentities",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies restoring inventory preserves distinct instances and replication membership. */
bool FLimenInventoryRestoreIdentityTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	if (!TestNotNull(TEXT("Inventory owner"), Owner)) { return false; }
	const TArray<TSubclassOf<AActor>> Classes = {ALimenNetworkTestItem::StaticClass(), ALimenNetworkTestItem::StaticClass(), ALimenNetworkTestDerivedItem::StaticClass()};
	const auto Restored = Owner->Source->LoadInventory(Classes);
	if (!TestEqual(TEXT("All requested entries restored"), Restored.Num(), 3)) { return false; }
	TestTrue(TEXT("Repeated class produces distinct item identities"), Restored[0] != Restored[1]);
	TestEqual(TEXT("Restored membership count"), Owner->Source->PeekItems().Num(), 3);
	const FStructProperty* Property = FindFProperty<FStructProperty>(ULimenInventoryComponent::StaticClass(), TEXT("ReplicatedItemRegistries"));
	if (!TestNotNull(TEXT("Replicated registry property"), Property)) { return false; }
	const auto* Registry = Property->ContainerPtrToValuePtr<FLimenReplicatedInventoryArray>(Owner->Source);
	TestEqual(TEXT("Restore updates authoritative replication state"), Registry->Items.Num(), 3);
	Owner->Source->LoadInventory({});
	TestTrue(TEXT("Empty restore clears inventory"), Owner->Source->IsEmpty());
	TestEqual(TEXT("Empty restore clears replication state"), Registry->Items.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryCapacityTest, "Limen.Interaction.Inventory.CapacityValidation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies inventory capacity and item quantity validation at boundary values. */
bool FLimenInventoryCapacityTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<ULimenInventoryComponent> Inventory(NewObject<ULimenInventoryComponent>());
	TestFalse(TEXT("Negative capacity request rejected even without size limit"), Inventory->HasCapacity(-1));
	TestFalse(TEXT("Unrepresentable inventory load rejected"), Inventory->HasCapacity(MAX_int32));
	TestTrue(TEXT("Zero extra capacity allowed"), Inventory->HasCapacity(0));
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	Item->SetItemQuantity(0);
	TestFalse(TEXT("Zero quantity cannot be added"), Inventory->CanAddItem(Item));
	Item->SetItemQuantity(-1);
	TestFalse(TEXT("Negative quantity cannot be added"), Inventory->CanAddItem(Item));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryStackTransferTest, "Limen.Interaction.Inventory.StackTransferConservation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies transferring expanded stacks conserves item count. */
bool FLimenInventoryStackTransferTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	ALimenNetworkTestItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	Item->SetItemQuantity(3);
	TestTrue(TEXT("Stack added"), Owner->Source->AddItem(Item));
	TestEqual(TEXT("Stack expands into three instances"), Owner->Source->PeekItems().Num(), 3);
	const auto Items = Owner->Source->GetItems();
	for (const auto& Entry : Items)
	{
		TestEqual(TEXT("Expanded instances represent one item each"), Entry->GetItemQuantity(), 1);
		TestTrue(TEXT("Transfer expanded instance"), Owner->Destination->AddItem(Entry));
	}
	TestTrue(TEXT("Source is empty after transfer"), Owner->Source->IsEmpty());
	TestEqual(TEXT("Transfer conserves the original three items"), Owner->Destination->PeekItems().Num(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryReplicationSnapshotTest, "Limen.Interaction.Inventory.ReplicationCallbackSnapshot",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies replication callbacks apply the captured item snapshot. */
bool FLimenInventoryReplicationSnapshotTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->SetRole(ROLE_SimulatedProxy);
	ALimenNetworkTestItem* First = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	ALimenNetworkTestItem* Second = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	FLimenReplicatedInventoryArray Array;
	Array.OwnerInventory = Owner->Source;
	Array.Items.Emplace(First);
	Array.Items[0].PostReplicatedAdd(Array);
	Array.Items[0].ItemInstance = Second;
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestTrue(TEXT("Receiving first item applies it before the backing entry changes"), Owner->Source->ContainsItem(First));
	TestFalse(TEXT("A callback does not observe a later item through a raw entry address"), Owner->Source->ContainsItem(Second));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryReplicationCapacityTest, "Limen.Interaction.Inventory.ReplicationBypassesPredictionCapacity",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies authoritative replication applies items regardless of predicted capacity. */
bool FLimenInventoryReplicationCapacityTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->SetRole(ROLE_SimulatedProxy);
	ALimenNetworkTestItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	FindFProperty<FBoolProperty>(ULimenInventoryComponent::StaticClass(), TEXT("bLimitedSize"))->SetPropertyValue_InContainer(Owner->Source, true);
	FindFProperty<FUInt16Property>(ULimenInventoryComponent::StaticClass(), TEXT("InventorySize"))->SetPropertyValue_InContainer(Owner->Source, 1);
	FindFProperty<FUInt16Property>(ULimenInventoryComponent::StaticClass(), TEXT("CurrentInventorySize"))->SetPropertyValue_InContainer(Owner->Source, 1);
	FindFProperty<FUInt16Property>(ULimenInventoryComponent::StaticClass(), TEXT("CurrentInventoryLoad"))->SetPropertyValue_InContainer(Owner->Source, 1);
	FLimenReplicatedInventoryArray Array;
	Array.OwnerInventory = Owner->Source;
	Array.Items.Emplace(Item);
	Array.Items[0].PostReplicatedAdd(Array);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestTrue(TEXT("Authoritative membership applies even if replicated load already reports full"), Owner->Source->ContainsItem(Item));
	TestEqual(TEXT("Authoritative item is inserted exactly once"), Owner->Source->PeekItems().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryUnresolvedReplicationTest, "Limen.Interaction.Inventory.UnresolvedReplicationLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies unresolved replicated items are safely applied, changed, and removed. */
bool FLimenInventoryUnresolvedReplicationTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->SetRole(ROLE_SimulatedProxy);
	ALimenNetworkTestItem* First = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	ALimenNetworkTestItem* Second = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	FLimenReplicatedInventoryArray Array;
	Array.OwnerInventory = Owner->Source;
	Array.Items.Emplace();
	int32 Added = 0;
	int32 Removed = 0;
	Owner->Source->OnItemAdded.AddLambda([&](const auto&) { ++Added; });
	Owner->Source->OnItemRemoved.AddLambda([&](const auto&) { ++Removed; });
	Array.Items[0].PostReplicatedAdd(Array);
	TestTrue(TEXT("Unresolved actor does not create phantom membership"), Owner->Source->IsEmpty());
	Array.Items[0].ItemInstance = First;
	Array.Items[0].PostReplicatedAdd(Array);
	Array.Items[0].PostReplicatedAdd(Array);
	TestTrue(TEXT("Actor is applied once it resolves"), Owner->Source->ContainsItem(First));
	TestEqual(TEXT("Repeated receive emits one addition"), Added, 1);
	Array.Items[0].ItemInstance = Second;
	Array.Items[0].PostReplicatedChange(Array);
	TestFalse(TEXT("Changed entry removes previous membership"), Owner->Source->ContainsItem(First));
	TestTrue(TEXT("Changed entry inserts replacement"), Owner->Source->ContainsItem(Second));
	Second->Destroy();
	Array.Items[0].PreReplicatedRemove(Array);
	Array.Items[0].PreReplicatedRemove(Array);
	TestTrue(TEXT("Removal still works after weak actor reference expires"), Owner->Source->PeekItems().IsEmpty());
	TestEqual(TEXT("Exactly two distinct additions"), Added, 2);
	TestEqual(TEXT("Exactly two distinct removals"), Removed, 2);
	Array.Items.Emplace();
	Array.Items[1].PreReplicatedRemove(Array);
	TestTrue(TEXT("Never-resolved removal is harmless"), Owner->Source->IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSlotInventoryLifecycleTest, "Limen.Interaction.Slots.LifecycleAndCompatibility",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies slot compatibility, equipment changes, extraction, and notifications. */
bool FLimenSlotInventoryLifecycleTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	Fixture.World->InitializeActorsForPlay(FURL());
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->DispatchBeginPlay();
	if (!TestTrue(TEXT("Slot inventory began play"), Owner->Slots->HasBegunPlay())) { return false; }
	TestTrue(TEXT("Slot component participates in replication"), Owner->Slots->GetIsReplicated());
	if (!TestTrue(TEXT("Configured slot exists on authority"), Owner->Slots->DoesSlotExist(TEXT("Left")))) { return false; }
	TestTrue(TEXT("Other configured slot exists"), Owner->Slots->DoesSlotExist(TEXT("Right")));
	ALimenNetworkTestSlotItem* Base = Fixture.World->SpawnActor<ALimenNetworkTestSlotItem>();
	ALimenNetworkTestDerivedSlotItem* Derived = Fixture.World->SpawnActor<ALimenNetworkTestDerivedSlotItem>();
	int32 Updates = 0;
	Owner->Slots->OnSlotItemUpdated.AddLambda([&](const FName&, const auto&) { ++Updates; });
	TestFalse(TEXT("Allowed-class filter rejects base item in derived-only slot"), Owner->Slots->AddItem(TEXT("Right"), Base));
	TestTrue(TEXT("Compatible item equips"), Owner->Slots->AddItem(TEXT("Left"), Base));
	TestTrue(TEXT("Equipped identity is readable"), Owner->Slots->PeekItemFromSlot(TEXT("Left")).GetObject() == Base);
	TestFalse(TEXT("Occupied slot rejects replacement"), Owner->Slots->AddItem(TEXT("Left"), Derived));
	TestTrue(TEXT("Derived item equips in restricted slot"), Owner->Slots->AddItem(TEXT("Right"), Derived));
	TestTrue(TEXT("Typed peek preserves derived identity"), Owner->Slots->PeekItemFromSlot<ALimenNetworkTestDerivedSlotItem>(TEXT("Right")) == Derived);
	TestTrue(TEXT("Interface peek preserves identity"), Owner->Slots->PeekItemInterfaceFromSlot<ILimenSlotInventoryItem>(TEXT("Right")).GetObject() == Derived);
	TestFalse(TEXT("The same actor cannot occupy two slots"), Owner->Slots->AddItem(TEXT("Left"), Derived));
	TestTrue(TEXT("Unequip exact item"), Owner->Slots->GetItem(Base));
	TestFalse(TEXT("Repeated unequip rejected"), Owner->Slots->GetItem(Base));
	TestFalse(TEXT("Item already in right slot cannot also equip in now-empty left slot"), Owner->Slots->AddItem(TEXT("Left"), Derived));
	TestTrue(TEXT("Slot extraction preserves identity"), Owner->Slots->GetItemFromSlot(TEXT("Right")).GetObject() == Derived);
	TestFalse(TEXT("Empty extraction returns no item"), bool(Owner->Slots->GetItemFromSlot(TEXT("Right"))));
	TestEqual(TEXT("Only successful equipment changes notify"), Updates, 4);
	TestTrue(TEXT("Re-equip for typed extraction"), Owner->Slots->AddItem(TEXT("Right"), Derived));
	TestTrue(TEXT("Typed extraction preserves identity"), Owner->Slots->GetItemFromSlot<ALimenNetworkTestDerivedSlotItem>(TEXT("Right")) == Derived);
	TestFalse(TEXT("Typed extraction clears slot"), bool(Owner->Slots->PeekItemFromSlot(TEXT("Right"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSlotInventoryDynamicTest, "Limen.Interaction.Slots.DynamicLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies dynamic slot lifecycle and authority restrictions. */
bool FLimenSlotInventoryDynamicTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	Fixture.World->InitializeActorsForPlay(FURL());
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->DispatchBeginPlay();
	int32 Created = 0;
	int32 Removed = 0;
	Owner->Slots->OnSlotCreated.AddLambda([&](const FName&, const auto&) { ++Created; });
	Owner->Slots->OnSlotRemoved.AddLambda([&](const FName&, const auto&) { ++Removed; });
	Owner->Slots->DynamicAddSlot(TEXT("Extra"));
	Owner->Slots->DynamicAddSlot(TEXT("Extra"));
	TestEqual(TEXT("Duplicate dynamic slot creates once"), Created, 1);
	TestTrue(TEXT("Dynamic slot is visible"), Owner->Slots->DoesSlotExist(TEXT("Extra")));
	Owner->Slots->DynamicRemoveSlot(TEXT("Extra"));
	TestFalse(TEXT("Dynamic slot is removed entirely"), Owner->Slots->DoesSlotExist(TEXT("Extra")));
	Owner->Slots->DynamicRemoveSlot(TEXT("Extra"));
	TestEqual(TEXT("Repeated removal is silent"), Removed, 1);
	if (Owner->Slots->DoesSlotExist(TEXT("Left")))
	{
		ALimenNetworkTestSlotItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestSlotItem>();
		TestTrue(TEXT("Equip before client-authority check"), Owner->Slots->AddItem(TEXT("Left"), Item));
		Owner->SetRole(ROLE_SimulatedProxy);
		TestFalse(TEXT("Client cannot extract authoritative slot state"), bool(Owner->Slots->GetItemFromSlot(TEXT("Left"))));
		TestTrue(TEXT("Rejected extraction preserves replicated membership"), Owner->Slots->PeekItemFromSlot(TEXT("Left")).GetObject() == Item);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSlotInventoryReplicationTest, "Limen.Interaction.Slots.ReplicationCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies replicated slot creation, updates, and removal callbacks. */
bool FLimenSlotInventoryReplicationTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	Fixture.World->InitializeActorsForPlay(FURL());
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->SetRole(ROLE_SimulatedProxy);
	ALimenNetworkTestSlotItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestSlotItem>();
	FLimenReplicatedInventorySlotsArray Array;
	Array.Owner = Owner->Slots;
	Array.Items.Emplace(TEXT("Replica"));
	Array.Items[0].Item = Item;
	int32 Created = 0;
	int32 Updated = 0;
	int32 Removed = 0;
	Owner->Slots->OnSlotCreated.AddLambda([&](const FName&, const auto&) { ++Created; });
	Owner->Slots->OnSlotItemUpdated.AddLambda([&](const FName&, const auto&) { ++Updated; });
	Owner->Slots->OnSlotRemoved.AddLambda([&](const FName&, const auto&) { ++Removed; });
	TArray<int32> Indices = {0};
	Array.PostReplicatedAdd(Indices, 1);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestTrue(TEXT("Initial occupied snapshot creates slot"), Owner->Slots->DoesSlotExist(TEXT("Replica")));
	TestTrue(TEXT("Initial occupied snapshot applies item without a subsequent change"), Owner->Slots->PeekItemFromSlot(TEXT("Replica")).GetObject() == Item);
	TestEqual(TEXT("Snapshot creates one slot"), Created, 1);
	TestEqual(TEXT("Snapshot emits one item update"), Updated, 1);
	Array.PostReplicatedChange(Indices, 1);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestEqual(TEXT("Unchanged item does not repeat notification"), Updated, 1);
	Array.Items[0].Item = nullptr;
	Array.PostReplicatedChange(Indices, 1);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestFalse(TEXT("Replicated unequip clears item"), bool(Owner->Slots->PeekItemFromSlot(TEXT("Replica"))));
	TestEqual(TEXT("Unequip emits one update"), Updated, 2);
	Array.PreReplicatedRemove(Indices, 0);
	FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	TestFalse(TEXT("Replicated removal clears slot"), Owner->Slots->DoesSlotExist(TEXT("Replica")));
	TestEqual(TEXT("Replicated removal emits one notification"), Removed, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryTypedRemovalTest, "Limen.Interaction.Inventory.TypedRemovalTemplates",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies the typed removal templates of the inventory interface. */
bool FLimenInventoryTypedRemovalTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	ALimenNetworkTestItem* Base = Fixture.World->SpawnActor<ALimenNetworkTestItem>();
	ALimenNetworkTestDerivedItem* Derived = Fixture.World->SpawnActor<ALimenNetworkTestDerivedItem>();
	// The component overrides hide the template names, so call them through the interface.
	ILimenInventory& Inventory = *Owner->Source;
	TestTrue(TEXT("Base item added"), Inventory.AddItem(Base));
	TestTrue(TEXT("Derived item added"), Inventory.AddItem(Derived));
	TestTrue(TEXT("Typed removal returns the matching instance"), Inventory.GetItem<ALimenNetworkTestDerivedItem>() == Derived);
	TestTrue(TEXT("Typed removal reports a missing item"), Inventory.GetItem<ALimenNetworkTestDerivedItem>() == nullptr);
	const TArray<ALimenNetworkTestItem*> Removed = Inventory.GetItems<ALimenNetworkTestItem>();
	TestTrue(TEXT("Typed bulk removal returns the remaining item"), Removed.Num() == 1 && Removed[0] == Base);
	TestTrue(TEXT("Typed removal empties the inventory"), Inventory.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSlotInventoryUnrelatedInterfaceTest, "Limen.Interaction.Slots.UnrelatedInterfaceExtraction",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies slot extraction through an interface unrelated to the slot item interface. */
bool FLimenSlotInventoryUnrelatedInterfaceTest::RunTest(const FString& Parameters)
{
	FInventoryBoundaryWorld Fixture;
	Fixture.World->InitializeActorsForPlay(FURL());
	ALimenNetworkTestInventory* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
	Owner->DispatchBeginPlay();
	ALimenNetworkTestSlotItem* Item = Fixture.World->SpawnActor<ALimenNetworkTestSlotItem>();
	if (!TestTrue(TEXT("Item equips"), Owner->Slots->AddItem(TEXT("Left"), Item))) { return false; }
	const TScriptInterface<ILimenInventoryItem> Extracted =
		Owner->Slots->GetItemInterfaceFromSlot<ILimenInventoryItem>(TEXT("Left"));
	TestTrue(TEXT("Extraction preserves identity"), Extracted.GetObject() == Item);
	TestFalse(TEXT("Extraction clears slot"), bool(Owner->Slots->PeekItemFromSlot(TEXT("Left"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryScalingTest, "LimenPerformance.Interaction.Inventory.OperationsByItemCount",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

/** Measures inventory insertion, membership queries, save, and drain operations. */
bool FLimenInventoryScalingTest::RunTest(const FString& Parameters)
{
	for (const int32 Count : {16, 128, 512})
	{
		FInventoryBoundaryWorld Fixture;
		auto* Owner = Fixture.World->SpawnActor<ALimenNetworkTestInventory>();
		if (!TestNotNull(TEXT("Inventory owner"), Owner)) { return false; }
		TArray<ILimenInventory::FItemScriptInterface> Items;
		for (int32 Index = 0; Index < Count; ++Index) { Items.Add(Fixture.World->SpawnActor<ALimenNetworkTestItem>()); }
		int32 Added = 0;
		int32 Removed = 0;
		Owner->Source->OnItemAdded.AddLambda([&](const auto&) { ++Added; });
		Owner->Source->OnItemRemoved.AddLambda([&](const auto&) { ++Removed; });
		const double Start = FPlatformTime::Seconds();
		const int32 Accepted = Owner->Source->AddItems(Items);
		const double Filled = FPlatformTime::Seconds();
		bool bFound = true;
		for (const auto& Item : Items) { bFound &= Owner->Source->ContainsItem(Item); }
		const double Queried = FPlatformTime::Seconds();
		const auto Snapshot = Owner->Source->SaveInventory();
		const double Saved = FPlatformTime::Seconds();
		const auto Drained = Owner->Source->GetItems();
		const double End = FPlatformTime::Seconds();
		TestEqual(TEXT("All items accepted"), Accepted, Count);
		TestTrue(TEXT("Membership queries preserve identities"), bFound);
		TestEqual(TEXT("Save enumerates every item"), Snapshot.Num(), Count);
		TestEqual(TEXT("Drain returns every item"), Drained.Num(), Count);
		TestEqual(TEXT("One addition callback per item"), Added, Count);
		TestEqual(TEXT("One removal callback per item"), Removed, Count);
		TestTrue(TEXT("Drain leaves no load"), Owner->Source->IsEmpty());
		AddInfo(FString::Printf(TEXT("Inventory items=%d add_ms=%.3f contains_ms=%.3f save_ms=%.3f drain_ms=%.3f"),
			Count, (Filled - Start) * 1000, (Queried - Filled) * 1000, (Saved - Queried) * 1000, (End - Saved) * 1000));
		Owner->Source->OnItemAdded.Clear();
		Owner->Source->OnItemRemoved.Clear();
	}
	return true;
}

#endif