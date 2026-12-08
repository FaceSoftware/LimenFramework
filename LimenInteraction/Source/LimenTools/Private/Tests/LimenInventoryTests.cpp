// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Actors/LimenBattery.h"
#include "Actors/LimenTool.h"
#include "Components/LimenInventoryComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace
{

struct FInventoryTestContext
{
	/** World used to spawn inventory item actors. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** Inventory instance exercised by a test. */
	TStrongObjectPtr<ULimenInventoryComponent> Inventory{NewObject<ULimenInventoryComponent>()};

	/** Destroys the test world after its actors are no longer needed. */
	~FInventoryTestContext()
	{
		if (World)
		{
			World->DestroyWorld(false);
		}
	}

	/** Spawns an item actor in the fixture world. */
	template <typename T>
	T* SpawnItem()
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World ? World->SpawnActor<T>(Params) : nullptr;
	}
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventorySpecificItemTest,
	"Limen.Interaction.Inventory.SpecificItemRemoval",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies removal targets an exact item instance and emits events only on success. */
bool FLimenInventorySpecificItemTest::RunTest(const FString& Parameters)
{
	FInventoryTestContext Context;
	const TScriptInterface<ILimenInventoryItem> First = Context.SpawnItem<ALimenTool>();
	const TScriptInterface<ILimenInventoryItem> Second = Context.SpawnItem<ALimenTool>();
	const TScriptInterface<ILimenInventoryItem> Missing = Context.SpawnItem<ALimenTool>();
	if (!TestNotNull(TEXT("First item"), First.GetObject()) ||
		!TestNotNull(TEXT("Second item"), Second.GetObject()) ||
		!TestNotNull(TEXT("Missing item"), Missing.GetObject())) { return false; }

	auto& Inventory = *Context.Inventory;
	TestTrue(TEXT("Add first instance"), Inventory.AddItem(First));
	TestTrue(TEXT("Add second instance"), Inventory.AddItem(Second));
	TestFalse(TEXT("Duplicate instance rejected"), Inventory.AddItem(First));
	TArray<TScriptInterface<ILimenInventoryItem>> RemovedEvents;
	int32 UpdateCount = 0;
	Inventory.OnItemRemoved.AddLambda([&](const TScriptInterface<ILimenInventoryItem>& Item)
	{
		RemovedEvents.Add(Item);
	});
	Inventory.OnInventoryUpdated.AddLambda([&](const TScriptInterface<ILimenInventory>&)
	{
		++UpdateCount;
	});
	TestFalse(TEXT("Null instance cannot remove an item"), Inventory.GetItem(TScriptInterface<ILimenInventoryItem>()));
	TestFalse(TEXT("Absent instance cannot remove another item of its class"), Inventory.GetItem(Missing));
	TestEqual(TEXT("Failed removal leaves both items"), Inventory.PeekItems().Num(), 2);
	TestEqual(TEXT("Failed removals do not broadcast item events"), RemovedEvents.Num(), 0);
	TestEqual(TEXT("Failed removals do not update inventory"), UpdateCount, 0);
	TestTrue(TEXT("Remove the requested first instance"), Inventory.GetItem(First));
	TestFalse(TEXT("Requested instance is gone"), Inventory.ContainsItem(First));
	TestTrue(TEXT("Other instance is retained"), Inventory.ContainsItem(Second));
	TestEqual(TEXT("Successful removal broadcasts once"), RemovedEvents.Num(), 1);
	if (RemovedEvents.Num() == 1)
	{
		TestTrue(TEXT("Removal event identifies the requested instance"), RemovedEvents[0] == First);
	}
	TestFalse(TEXT("Repeated removal is rejected"), Inventory.GetItem(First));
	TestTrue(TEXT("Remove remaining instance"), Inventory.GetItem(Second));
	TestTrue(TEXT("Inventory load is empty"), Inventory.IsEmpty());
	TestEqual(TEXT("Only successful removals broadcast item events"), RemovedEvents.Num(), 2);
	TestEqual(TEXT("Only successful removals update inventory"), UpdateCount, 2);
	Inventory.OnItemRemoved.Clear();
	Inventory.OnInventoryUpdated.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryMembershipTest,
	"Limen.Interaction.Inventory.MembershipWithoutRegistry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies inventory membership depends on its registry rather than global lookup. */
bool FLimenInventoryMembershipTest::RunTest(const FString& Parameters)
{
	FInventoryTestContext Context;
	const TScriptInterface<ILimenInventoryItem> Item = Context.SpawnItem<ALimenTool>();
	if (!TestNotNull(TEXT("Item"), Item.GetObject())) { return false; }

	auto& Inventory = *Context.Inventory;
	TestFalse(TEXT("Null item is absent"), Inventory.ContainsItem(TScriptInterface<ILimenInventoryItem>()));
	TestFalse(TEXT("An item with no registry is absent"), Inventory.ContainsItem(Item));
	TestFalse(TEXT("Removing an item with no registry fails"), Inventory.GetItem(Item));
	TestTrue(TEXT("Adding creates a registry"), Inventory.AddItem(Item));
	TestTrue(TEXT("Added item is present"), Inventory.ContainsItem(Item));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryCountedRemovalTest,
	"Limen.Interaction.Inventory.CountedRemovalBookkeeping",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies counted removal updates registries, events, and empty state consistently. */
bool FLimenInventoryCountedRemovalTest::RunTest(const FString& Parameters)
{
	FInventoryTestContext Context;
	const TScriptInterface<ILimenInventoryItem> First = Context.SpawnItem<ALimenTool>();
	const TScriptInterface<ILimenInventoryItem> Second = Context.SpawnItem<ALimenTool>();
	const TScriptInterface<ILimenInventoryItem> Battery = Context.SpawnItem<ALimenBattery>();
	if (!TestNotNull(TEXT("First item"), First.GetObject()) ||
		!TestNotNull(TEXT("Second item"), Second.GetObject()) ||
		!TestNotNull(TEXT("Battery"), Battery.GetObject())) { return false; }

	auto& Inventory = *Context.Inventory;
	TestTrue(TEXT("Add first item"), Inventory.AddItem(First));
	TestTrue(TEXT("Add second item"), Inventory.AddItem(Second));
	TestTrue(TEXT("Add a different item class"), Inventory.AddItem(Battery));
	TArray<TScriptInterface<ILimenInventoryItem>> RemovedEvents;
	int32 UpdateCount = 0;
	Inventory.OnItemRemoved.AddLambda([&](const TScriptInterface<ILimenInventoryItem>& Item)
	{
		RemovedEvents.Add(Item);
	});
	Inventory.OnInventoryUpdated.AddLambda([&](const TScriptInterface<ILimenInventory>&)
	{
		++UpdateCount;
	});

	TestEqual(TEXT("Zero count removes nothing"), Inventory.GetItems(ALimenItemBase::StaticClass(), 0).Num(), 0);
	TestEqual(TEXT("Negative count removes nothing"), Inventory.GetItems(ALimenItemBase::StaticClass(), -1).Num(), 0);
	TestEqual(TEXT("No updates for no-op requests"), UpdateCount, 0);
	const auto Partial = Inventory.GetItems(ALimenTool::StaticClass(), 1);
	TestEqual(TEXT("Partial removal returns one item"), Partial.Num(), 1);
	TestEqual(TEXT("Partial removal broadcasts item event"), RemovedEvents.Num(), 1);
	TestEqual(TEXT("Partial removal broadcasts inventory update"), UpdateCount, 1);
	if (Partial.Num() == 1 && RemovedEvents.Num() == 1)
	{
		TestTrue(TEXT("Event identifies the returned item"), RemovedEvents[0] == Partial[0]);
	}
	TestEqual(TEXT("Other items remain"), Inventory.PeekItems().Num(), 2);
	const auto Remaining = Inventory.GetItems(ALimenItemBase::StaticClass(), 10);
	TestEqual(TEXT("Oversized request drains multiple class registries"), Remaining.Num(), 2);
	TestEqual(TEXT("Every removal broadcasts once"), RemovedEvents.Num(), 3);
	TestEqual(TEXT("Every removal updates the inventory"), UpdateCount, 3);
	TestTrue(TEXT("Counted removal updates the empty/load state"), Inventory.IsEmpty());
	const int32 UpdatesBeforeReadd = UpdateCount;
	TestTrue(TEXT("Can re-add after draining"), Inventory.AddItem(First));
	const int32 ReaddUpdates = UpdateCount - UpdatesBeforeReadd;
	TestEqual(TEXT("Re-add updates the inventory once"), ReaddUpdates, 1);
	TestEqual(TEXT("Exact count drains remaining item"), Inventory.GetItems(ALimenTool::StaticClass(), 1).Num(), 1);
	TestTrue(TEXT("Exact count updates the empty/load state"), Inventory.IsEmpty());
	TestEqual(TEXT("No items available after draining"), Inventory.GetItems(ALimenTool::StaticClass(), 1).Num(), 0);
	TestEqual(TEXT("Exact removal broadcasts once; empty request does not"), RemovedEvents.Num(), 4);
	TestEqual(TEXT("Exact removal updates once; empty request does not"), UpdateCount - ReaddUpdates, 4);
	TestEqual(TEXT("All additions and removals update once"), UpdateCount, 5);
	Inventory.OnItemRemoved.Clear();
	Inventory.OnInventoryUpdated.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryCountBoundariesTest,
	"Limen.Interaction.Inventory.CountedRemovalBoundaries",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Covers extreme and ordinary request counts for counted inventory removal. */
bool FLimenInventoryCountBoundariesTest::RunTest(const FString& Parameters)
{
	const int32 Counts[] = {MIN_int32, -1, 0, 1, 2, 3, MAX_int32};
	for (const int32 Count : Counts)
	{
		FInventoryTestContext Context;
		const TScriptInterface<ILimenInventoryItem> First = Context.SpawnItem<ALimenTool>();
		const TScriptInterface<ILimenInventoryItem> Second = Context.SpawnItem<ALimenTool>();
		const TScriptInterface<ILimenInventoryItem> Battery = Context.SpawnItem<ALimenBattery>();
		if (!TestNotNull(TEXT("First item"), First.GetObject()) ||
			!TestNotNull(TEXT("Second item"), Second.GetObject()) ||
			!TestNotNull(TEXT("Battery"), Battery.GetObject())) { return false; }

		auto& Inventory = *Context.Inventory;
		TestEqual(TEXT("Missing registry returns no items"), Inventory.GetItems(ALimenItemBase::StaticClass(), Count).Num(), 0);
		TestTrue(TEXT("Add first item"), Inventory.AddItem(First));
		TestTrue(TEXT("Add second item"), Inventory.AddItem(Second));
		TestTrue(TEXT("Add another class"), Inventory.AddItem(Battery));
		TArray<TScriptInterface<ILimenInventoryItem>> RemovedEvents;
		int32 UpdateCount = 0;
		Inventory.OnItemRemoved.AddLambda([&](const TScriptInterface<ILimenInventoryItem>& Item)
		{
			RemovedEvents.Add(Item);
		});
		Inventory.OnInventoryUpdated.AddLambda([&](const TScriptInterface<ILimenInventory>&)
		{
			++UpdateCount;
		});

		const auto Removed = Inventory.GetItems(ALimenItemBase::StaticClass(), Count);
		const int32 ExpectedCount = FMath::Clamp(Count, 0, 3);
		TestEqual(FString::Printf(TEXT("Count %d returns available requested items"), Count), Removed.Num(), ExpectedCount);
		TestEqual(TEXT("One event per removed item"), RemovedEvents.Num(), ExpectedCount);
		TestEqual(TEXT("One update per removed item"), UpdateCount, ExpectedCount);
		TestEqual(TEXT("Only requested items leave the registries"), Inventory.PeekItems().Num(), 3 - ExpectedCount);
		TestEqual(TEXT("Load matches remaining items"), Inventory.IsEmpty(), ExpectedCount == 3);
		for (const auto& Item : Removed)
		{
			TestFalse(TEXT("Returned item is absent"), Inventory.ContainsItem(Item));
			TestEqual(TEXT("Returned item has exactly one event"), RemovedEvents.FilterByPredicate(
				[&](const TScriptInterface<ILimenInventoryItem>& Event) { return Event == Item; }).Num(), 1);
		}
		TestEqual(TEXT("Drain the rest across registries"), Inventory.GetItems(ALimenItemBase::StaticClass(), MAX_int32).Num(), 3 - ExpectedCount);
		TestTrue(TEXT("Draining clears inventory load"), Inventory.IsEmpty());
		TestEqual(TEXT("Empty registries return no items"), Inventory.GetItems(ALimenItemBase::StaticClass(), Count).Num(), 0);
		TestEqual(TEXT("Empty requests emit no item events"), RemovedEvents.Num(), 3);
		TestEqual(TEXT("Empty requests emit no inventory updates"), UpdateCount, 3);
		Inventory.OnItemRemoved.Clear();
		Inventory.OnInventoryUpdated.Clear();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInventoryAuthorityReplicationTest,
	"Limen.Interaction.Inventory.AuthorityReplicationLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies authority-side inventory changes keep replicated entries synchronized. */
bool FLimenInventoryAuthorityReplicationTest::RunTest(const FString& Parameters)
{
	FInventoryTestContext Context;
	AActor* Owner = Context.SpawnItem<AActor>();
	if (!TestNotNull(TEXT("Inventory owner"), Owner)) { return false; }
	TestTrue(TEXT("Owner has authority"), Owner->HasAuthority());
	ULimenInventoryComponent* Inventory = NewObject<ULimenInventoryComponent>(Owner);
	Owner->AddInstanceComponent(Inventory);
	const FStructProperty* RegistryProperty = FindFProperty<FStructProperty>(
		ULimenInventoryComponent::StaticClass(), TEXT("ReplicatedItemRegistries"));
	const FArrayProperty* StartingItemsProperty = FindFProperty<FArrayProperty>(
		ULimenInventoryComponent::StaticClass(), TEXT("StartingItems"));
	if (!TestNotNull(TEXT("Replicated registry property"), RegistryProperty) ||
		!TestNotNull(TEXT("Starting items property"), StartingItemsProperty)) { return false; }
	StartingItemsProperty->ContainerPtrToValuePtr<TArray<TSubclassOf<AActor>>>(Inventory)->Add(ALimenTool::StaticClass());
	Inventory->RegisterComponentWithWorld(Context.World);
	if (!Inventory->HasBeenInitialized())
	{
		Inventory->InitializeComponent();
	}
	TestTrue(TEXT("Component is registered"), Inventory->IsRegistered());
	TestTrue(TEXT("Component is initialized"), Inventory->HasBeenInitialized());
	const auto* Registry = RegistryProperty->ContainerPtrToValuePtr<FLimenReplicatedInventoryArray>(Inventory);
	TestTrue(TEXT("Registry owner is set during initialization"), Registry->OwnerInventory.Get() == Inventory);
	const auto StartingItem = Inventory->PeekItem(ALimenTool::StaticClass());
	if (!TestNotNull(TEXT("Starting item spawned during initialization"), StartingItem.GetObject())) { return false; }
	TestEqual(TEXT("Starting item has exactly one replication entry"), Registry->Items.Num(), 1);
	if (Registry->Items.Num() == 1)
	{
		TestTrue(TEXT("Starting entry identifies the spawned item"), Registry->Items[0].ItemInstance.Get() == StartingItem->GetActor());
	}

	const TScriptInterface<ILimenInventoryItem> Second = Context.SpawnItem<ALimenTool>();
	if (!TestNotNull(TEXT("Second item"), Second.GetObject())) { return false; }
	TestTrue(TEXT("Authority adds another same-class instance"), Inventory->AddItem(Second));
	TestEqual(TEXT("Each instance has one replication entry"), Registry->Items.Num(), 2);
	TestFalse(TEXT("Authority rejects duplicate instance"), Inventory->AddItem(Second));
	TestEqual(TEXT("Rejected addition leaves replication unchanged"), Registry->Items.Num(), 2);
	TestTrue(TEXT("Authority removes the requested starting item"), Inventory->GetItem(StartingItem));
	TestEqual(TEXT("Removal leaves one replication entry"), Registry->Items.Num(), 1);
	if (Registry->Items.Num() == 1)
	{
		TestTrue(TEXT("Remaining entry identifies the retained instance"), Registry->Items[0].ItemInstance.Get() == Second->GetActor());
	}
	TestFalse(TEXT("Repeated removal is rejected"), Inventory->GetItem(StartingItem));
	TestEqual(TEXT("Rejected removal leaves replication unchanged"), Registry->Items.Num(), 1);
	TestEqual(TEXT("Counted removal drains authority inventory"), Inventory->GetItems(ALimenItemBase::StaticClass(), MAX_int32).Num(), 1);
	TestEqual(TEXT("Counted removal clears replication entries"), Registry->Items.Num(), 0);
	TestTrue(TEXT("Authority load is empty"), Inventory->IsEmpty());
	TestTrue(TEXT("Removed instance can be re-added"), Inventory->AddItem(Second));
	TestEqual(TEXT("Re-add creates only one replication entry"), Registry->Items.Num(), 1);
	TestTrue(TEXT("Class-based removal returns re-added item"), Inventory->GetItem(TSubclassOf<AActor>(ALimenTool::StaticClass())) == Second);
	TestEqual(TEXT("Class-based removal clears replication entries"), Registry->Items.Num(), 0);
	Inventory->DestroyComponent();
	return true;
}

#endif