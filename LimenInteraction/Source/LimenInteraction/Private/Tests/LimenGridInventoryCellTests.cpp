// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/LimenGridInventoryComponent.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenGridInventoryChildDefinitionTest,
	"Limen.Interaction.GridInventory.ChildDefinition",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies grid child cells expose their parent's definition and placement state. */
bool FLimenGridInventoryChildDefinitionTest::RunTest(const FString& Parameters)
{
	FGridItemDefinition Definition;
	Definition.Class = AActor::StaticClass();
	Definition.Size = FIntVector2(2, 3);
	Definition.bCanStack = true;
	Definition.StackLimit = 7;
	const TArray<TScriptInterface<ILimenInventoryItem>> Items;
	auto Parent = FGridInventoryCell::MakeParent(Definition, Items, true);
	auto Child = FGridInventoryCell::MakeChild(&Parent);
	Parent.AddChild(&Child);

	TestTrue(TEXT("Root is a parent"), Parent.IsParent());
	TestFalse(TEXT("Child is not a parent"), Child.IsParent());
	TestTrue(TEXT("Child references root"), Child.GetParent() == &Parent);
	TestTrue(TEXT("Child exposes the parent's definition, not an empty definition"),
		Child.GetDefinition() == Parent.GetDefinition());
	TestTrue(TEXT("Child exposes stack policy"), Child.GetDefinition()->bCanStack);
	TestEqual(TEXT("Child exposes stack limit"), Child.GetDefinition()->StackLimit, 7);
	TestTrue(TEXT("Child exposes rotated dimensions"), Child.GetItemSize() == FIntVector2(3, 2));
	TestTrue(TEXT("Child exposes class"), Child.GetItemClass() == Definition.Class);
	TestTrue(TEXT("Child exposes rotation"), Child.IsItemRotated());
	TestEqual(TEXT("Child exposes siblings"), Child.GetChildren().Num(), 1);
	TestFalse(TEXT("Empty parent is unoccupied"), Parent.IsOccupied());
	TestFalse(TEXT("Empty child is unoccupied"), Child.IsOccupied());
	return true;
}

#endif