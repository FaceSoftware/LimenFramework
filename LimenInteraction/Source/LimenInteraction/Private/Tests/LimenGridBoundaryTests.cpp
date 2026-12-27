// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/GridBoundaryTestTypes.h"
#include "Tests/LimenInventoryNetworkTestTypes.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"

namespace
{

/** Owns the world, item database, and grid inventory used by boundary tests. */
struct FGridBoundaryFixture
{
	/** Game world in which the test inventory and items are spawned. */
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	/** Database containing the fixture's single item definition. */
	TStrongObjectPtr<ULimenGridBoundaryDatabase> Database{NewObject<ULimenGridBoundaryDatabase>()};
	/** Configured inventory under test. */
	TStrongObjectPtr<ULimenGridBoundaryInventory> Inventory;

	/** Creates and initializes a grid inventory with the requested test definition. */
	FGridBoundaryFixture(const FIntVector2& GridSize, const FIntVector2& ItemSize, bool bStack = false, bool bDatabase = true)
	{
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		AActor* Owner = World->SpawnActor<AActor>();
		check(Owner);
		Inventory.Reset(NewObject<ULimenGridBoundaryInventory>(Owner));
		Owner->AddInstanceComponent(Inventory.Get());
		FGridItemDefinition Definition;
		Definition.Class = ALimenNetworkTestItem::StaticClass();
		Definition.Size = ItemSize;
		Definition.bCanStack = bStack;
		Definition.StackLimit = 2;
		Database->AddDefinition(Definition);
		Inventory->Configure(GridSize, bDatabase ? Database.Get() : nullptr);
		Inventory->RegisterComponent();
		check(Inventory->IsRegistered());
		if (!Inventory->HasBeenInitialized()) { Inventory->InitializeComponent(); }
	}

	/** Destroys the inventory and releases the fixture world context. */
	~FGridBoundaryFixture()
	{
		Inventory->DestroyComponent();
		World->DestroyWorld(false);
		GEngine->DestroyWorldContext(World);
	}

	/** Spawns a test item in the fixture world. */
	ALimenNetworkTestItem* SpawnItem() { return World->SpawnActor<ALimenNetworkTestItem>(); }
};

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryOccupancyTest,
	"Limen.Interaction.GridInventory.Boundary.OccupancyEdgesRemovalAndFull",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies grid occupancy, boundaries, and cleanup when adding and removing items. */
bool FLimenGridBoundaryOccupancyTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(2, 2), FIntVector2(2, 2));
	auto* Item = Fixture.SpawnItem();
	auto* Other = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	TestTrue(TEXT("New grid is empty"), Inventory->IsEmpty());
	TestFalse(TEXT("New grid is not full"), Inventory->IsFull());
	TestFalse(TEXT("Negative origin rejected"), Inventory->CanAddItemAt(Item, FIntVector2(-1, 0), false));
	TestFalse(TEXT("Right edge overflow rejected"), Inventory->CanAddItemAt(Item, FIntVector2(1, 0), false));
	TestFalse(TEXT("Bottom edge overflow rejected"), Inventory->CanAddItemAt(Item, FIntVector2(0, 1), false));
	if (!TestTrue(TEXT("Exact edge fit added"), Inventory->AddItem(Item, FIntVector2(0, 0), false))) { return false; }
	TestTrue(TEXT("Grid is full"), Inventory->IsFull());
	TestFalse(TEXT("Occupied grid is not empty"), Inventory->IsEmpty());
	TestEqual(TEXT("Multi-cell item enumerated once"), Inventory->PeekItems().Num(), 1);
	for (int32 X = 0; X < 2; ++X)
		for (int32 Y = 0; Y < 2; ++Y)
		{
			const auto Items = Inventory->PeekItems(FIntVector2(X, Y));
			TestEqual(TEXT("Every covered cell exposes one item"), Items.Num(), 1);
			if (Items.Num() == 1) { TestTrue(TEXT("Covered cell exposes original identity"), Items[0].GetObject() == Item); }
		}
	TestFalse(TEXT("Overlap rejected"), Inventory->CanAddItemAt(Other, FIntVector2(0, 0), false));
	TestFalse(TEXT("Duplicate identity rejected"), Inventory->AddItem(Item, FIntVector2(0, 0), false));
	TestTrue(TEXT("Root removal returns original identity"), Inventory->GetItem(FIntVector2(0, 0)).GetObject() == Item);
	TestTrue(TEXT("Removal clears grid"), Inventory->IsEmpty());
	TestFalse(TEXT("Removal clears full state"), Inventory->IsFull());
	for (int32 X = 0; X < 2; ++X)
		for (int32 Y = 0; Y < 2; ++Y)
		{
			const auto* Cell = Inventory->GetCell(FIntVector2(X, Y));
			if (TestNotNull(TEXT("Cell remains accessible"), Cell))
			{
				TestTrue(TEXT("Removal resets child links"), Cell->IsParent());
				TestFalse(TEXT("Removal clears occupancy"), Cell->IsOccupied());
			}
		}
	TestTrue(TEXT("Freed region reusable"), Inventory->AddItem(Other, FIntVector2(0, 0), false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryRotationTest,
	"Limen.Interaction.GridInventory.Boundary.RotationSearch",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies rotated footprints are considered during placement queries and insertion. */
bool FLimenGridBoundaryRotationTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(2, 3), FIntVector2(3, 2));
	auto* Item = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	TestFalse(TEXT("Unrotated rectangle cannot fit"), Inventory->CanAddItemAt(Item, FIntVector2(0, 0), false));
	TestTrue(TEXT("Rotated rectangle fits exactly"), Inventory->CanAddItemAt(Item, FIntVector2(0, 0), true));
	FIntVector2 Coordinates(-1, -1);
	bool bRotate = false;
	if (TestTrue(TEXT("Search considers rotation independently of initial output"), Inventory->CanAddItem(Item, Coordinates, bRotate)))
	{
		TestTrue(TEXT("Search selects origin"), Coordinates == FIntVector2(0, 0));
		TestTrue(TEXT("Search returns required rotation"), bRotate);
		if (TestTrue(TEXT("Returned placement is usable"), Inventory->AddItem(Item, Coordinates, bRotate)))
		{
			TestTrue(TEXT("Rotated placement fills grid"), Inventory->IsFull());
			TestTrue(TEXT("Stored footprint is rotated"), Inventory->GetCell(Coordinates)->GetItemSize() == FIntVector2(2, 3));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryStackOriginTest,
	"Limen.Interaction.GridInventory.Boundary.StackRequiresRoot",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies stack operations are restricted to the footprint's root cell. */
bool FLimenGridBoundaryStackOriginTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(3, 1), FIntVector2(2, 1), true);
	auto* First = Fixture.SpawnItem();
	auto* Second = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	if (!TestTrue(TEXT("Initial stack root added"), Inventory->AddItem(First, FIntVector2(0, 0), false))) { return false; }
	TestTrue(TEXT("Stacking at root allowed"), Inventory->CanAddItemAt(Second, FIntVector2(0, 0), false));
	TestFalse(TEXT("Child cannot become a shifted stack root"), Inventory->CanAddItemAt(Second, FIntVector2(1, 0), false));
	TestFalse(TEXT("Adding at child rejects shifted stack"), Inventory->AddItem(Second, FIntVector2(1, 0), false));
	TestEqual(TEXT("Queries preserve original membership"), Inventory->PeekItems().Num(), 1);
	TestFalse(TEXT("Unused last cell remains free"), Inventory->GetCell(FIntVector2(2, 0))->IsOccupied());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryChildRemovalTest,
	"Limen.Interaction.GridInventory.Boundary.ChildCoordinateRemoval",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies removing an item through a child coordinate clears its full footprint. */
bool FLimenGridBoundaryChildRemovalTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(3, 3), FIntVector2(2, 2));
	auto* Item = Fixture.SpawnItem();
	auto* Other = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	if (!TestTrue(TEXT("Offset root added"), Inventory->AddItem(Item, FIntVector2(1, 1), false))) { return false; }
	TestTrue(TEXT("Child removal returns original identity"), Inventory->GetItem(FIntVector2(2, 2)).GetObject() == Item);
	TestFalse(TEXT("Removed identity no longer contained"), Inventory->ContainsItem(Item));
	TestEqual(TEXT("Child removal clears membership"), Inventory->PeekItems().Num(), 0);
	TestTrue(TEXT("Child removal empties grid"), Inventory->IsEmpty());
	for (int32 X = 0; X < 3; ++X)
		for (int32 Y = 0; Y < 3; ++Y)
		{
			const auto* Cell = Inventory->GetCell(FIntVector2(X, Y));
			TestTrue(TEXT("Child removal resets all links"), Cell->IsParent());
			TestFalse(TEXT("Child removal leaves no occupied cells"), Cell->IsOccupied());
		}
	TestFalse(TEXT("Repeated child removal returns no item"), !!Inventory->GetItem(FIntVector2(2, 2)));
	TestTrue(TEXT("Child-removed footprint reusable"), Inventory->AddItem(Other, FIntVector2(1, 1), false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryMissingDatabaseTest,
	"Limen.Interaction.GridInventory.Boundary.MissingDatabase",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies grid placement safely rejects operations without an item database. */
bool FLimenGridBoundaryMissingDatabaseTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(2, 2), FIntVector2(1, 1), false, false);
	auto* Item = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	TestFalse(TEXT("No database rejects explicit query"), Inventory->CanAddItemAt(Item, FIntVector2(0, 0), false));
	TestFalse(TEXT("No database rejects explicit add"), Inventory->AddItem(Item, FIntVector2(0, 0), false));
	FIntVector2 Coordinates(0, 0);
	bool bRotate = false;
	TestFalse(TEXT("No database rejects placement search"), Inventory->CanAddItem(Item, Coordinates, bRotate));
	TestTrue(TEXT("Rejected operations preserve empty state"), Inventory->IsEmpty());
	TestEqual(TEXT("Rejected operations create no membership"), Inventory->PeekItems().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridBoundaryStackRotationTest,
	"Limen.Interaction.GridInventory.Boundary.StackRequiresRotation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies a non-square stack rejects a rotated item that would cover an occupied neighbor. */
bool FLimenGridBoundaryStackRotationTest::RunTest(const FString& Parameters)
{
	FGridBoundaryFixture Fixture(FIntVector2(2, 2), FIntVector2(2, 1), true);
	auto* First = Fixture.SpawnItem();
	auto* Blocker = Fixture.SpawnItem();
	auto* Second = Fixture.SpawnItem();
	auto* Inventory = Fixture.Inventory.Get();
	if (!TestTrue(TEXT("Stack root added"), Inventory->AddItem(First, FIntVector2(0, 0), false))) { return false; }
	if (!TestTrue(TEXT("Neighbor added"), Inventory->AddItem(Blocker, FIntVector2(0, 1), false))) { return false; }
	TestFalse(TEXT("Rotated stacking query rejected"), Inventory->CanAddItemAt(Second, FIntVector2(0, 0), true));
	TestFalse(TEXT("Rotated stacking add rejected"), Inventory->AddItem(Second, FIntVector2(0, 0), true));
	TestFalse(TEXT("Rotated stacking move rejected"), Inventory->CanMoveItemTo(Blocker, FIntVector2(0, 0), true));
	TestTrue(TEXT("Matching rotation stacks"), Inventory->AddItem(Second, FIntVector2(0, 0), false));
	TestEqual(TEXT("Stack holds both items"), Inventory->PeekItems(FIntVector2(1, 0)).Num(), 2);
	TestEqual(TEXT("Stacking does not duplicate child cells"), Inventory->GetCell(FIntVector2(0, 0))->GetChildren().Num(), 1);
	const auto Neighbor = Inventory->PeekItems(FIntVector2(1, 1));
	TestTrue(TEXT("Neighbor footprint preserved"), Neighbor.Num() == 1 && Neighbor[0].GetObject() == Blocker);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridScalingTest, "LimenPerformance.Interaction.Grid.OperationsByItemCount",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

/** Measures grid placement and removal across increasing inventory sizes. */
bool FLimenGridScalingTest::RunTest(const FString& Parameters)
{
	for (const int32 Side : {4, 8, 16})
	{
		FGridBoundaryFixture Fixture(FIntVector2(Side, Side), FIntVector2(1, 1));
		auto* Inventory = Fixture.Inventory.Get();
		TArray<ALimenNetworkTestItem*> Items;
		for (int32 Index = 0; Index < Side * Side; ++Index) { Items.Add(Fixture.SpawnItem()); }
		const double Start = FPlatformTime::Seconds();
		bool bAdded = true;
		for (auto* Item : Items)
		{
			FIntVector2 Coordinates(-1, -1);
			bool bRotate = false;
			bAdded &= Inventory->CanAddItem(Item, Coordinates, bRotate) && Inventory->AddItem(Item, Coordinates, bRotate);
		}
		const double Filled = FPlatformTime::Seconds();
		TestTrue(TEXT("Placement search fills grid"), bAdded && Inventory->IsFull());
		TestEqual(TEXT("Grid conserves item count"), Inventory->PeekItems().Num(), Items.Num());
		const double RemoveStart = FPlatformTime::Seconds();
		bool bIdentity = true;
		TSet<UObject*> Removed;
		for (int32 X = 0; X < Side; ++X)
			for (int32 Y = 0; Y < Side; ++Y)
			{
				const auto Item = Inventory->GetItem(FIntVector2(X, Y));
				bIdentity &= Item && Items.Contains(Cast<ALimenNetworkTestItem>(Item.GetObject())) && !Removed.Contains(Item.GetObject());
				Removed.Add(Item.GetObject());
			}
		const double End = FPlatformTime::Seconds();
		TestTrue(TEXT("Every grid identity removed once"), bIdentity && Inventory->IsEmpty());
		AddInfo(FString::Printf(TEXT("Grid items=%d search_add_ms=%.3f remove_ms=%.3f"), Items.Num(),
			(Filled - Start) * 1000, (End - RemoveStart) * 1000));
	}
	return true;
}

#endif