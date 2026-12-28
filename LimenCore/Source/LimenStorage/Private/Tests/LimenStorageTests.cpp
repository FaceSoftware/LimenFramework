// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenStorageTestTypes.h"
#include "LimenStorageSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "UObject/UnrealType.h"

namespace
{
	class FTestStorage : public FLimenStorageSubsystem
	{
	public:
		/** @brief Selects the storage mode used by this test adapter. */
		explicit FTestStorage(EStorageType Type = EStorageType::Static) { StorageType = Type; }
		using FLimenStorageSubsystem::AddItem;
		using FLimenStorageSubsystem::RemoveItem;
		using FLimenStorageSubsystem::GenerateNewSaveData;
		using FLimenStorageSubsystem::GetCurrentSaveData;
		/** @brief Returns the configured save slot name. */
		const FString& GetSaveName() const { return SaveDataName; }
		/** @brief Overrides the save slot name for an isolated test. */
		void SetSaveName(const FString& Name) { SaveDataName = Name; }
		/** @brief Runs the selected load operation against a serialized record. */
		void LoadRecord(const UClass* Class, FObjectSaveData& Record) { GetLoadFunctor()(Class, Record); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageRegistryTest, "Limen.Storage.Registry.DuplicateAndMissing",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies storage registration, duplicate handling, and missing-item behavior. */
bool FLimenStorageRegistryTest::RunTest(const FString& Parameters)
{
	FTestStorage Storage;
	ULimenTestStorageItem* Item = NewObject<ULimenTestStorageItem>();
	TestTrue(TEXT("New storage empty"), Storage.IsStorageEmpty());
	TestNull(TEXT("Missing class returns null"), Storage.GetItem(ULimenTestStorageItem::StaticClass()));
	Storage.AddItem(nullptr);
	TestTrue(TEXT("Null registration leaves storage empty"), Storage.IsStorageEmpty());
	TestNull(TEXT("Null class lookup returns null"), Storage.GetItem(nullptr));
	TestTrue(TEXT("Null class list is empty"), Storage.GetItems(nullptr).IsEmpty());
	Storage.AddItem(Item);
	Storage.AddItem(Item);
	TestEqual(TEXT("Registering same object twice is idempotent"), Storage.GetItemCount(), 1);
	Storage.RemoveItem(NewObject<ULimenTestStorageItem>());
	TestTrue(TEXT("Removing absent object preserves existing item"), Storage.GetItem(ULimenTestStorageItem::StaticClass()) == Item);
	Storage.RemoveItem(Item);
	TestTrue(TEXT("Removal clears item"), Storage.IsStorageEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageFilterTest, "Limen.Storage.Lookup.ClassFilters",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies class-filtered storage lookups and category enumeration. */
bool FLimenStorageFilterTest::RunTest(const FString& Parameters)
{
	FTestStorage Storage;
	ULimenTestStorageItem* First = NewObject<ULimenTestStorageItem>();
	ULimenTestOtherStorageItem* Second = NewObject<ULimenTestOtherStorageItem>();
	First->DisplayName = Second->DisplayName = FText::FromString(TEXT("Shared name"));
	First->Category = Second->Category = FText::FromString(TEXT("Shared category"));
	Storage.AddItem(First);
	Storage.AddItem(Second);
	TestTrue(TEXT("Display lookup respects requested class"),
		Storage.GetItemWithDisplayName(ULimenTestOtherStorageItem::StaticClass(), Second->DisplayName) == Second);
	TestEqual(TEXT("Category lookup respects requested class"),
		Storage.GetAllItemsOfCategory(ULimenTestOtherStorageItem::StaticClass(), Second->Category).Num(), 1);
	TestEqual(TEXT("Categories deduplicated across classes"), Storage.GetCategories().Num(), 1);
	TestNull(TEXT("Missing display name returns null"),
		Storage.GetItemWithDisplayName(ULimenTestStorageItem::StaticClass(), FText::FromString(TEXT("Absent"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageInvalidRecordTest, "Limen.Storage.Load.EmptyRecord",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies empty serialized records preserve existing storage state. */
bool FLimenStorageInvalidRecordTest::RunTest(const FString& Parameters)
{
	FTestStorage Storage;
	ULimenTestStorageItem* Item = NewObject<ULimenTestStorageItem>();
	Storage.AddItem(Item);
	Storage.Load();
	TestFalse(TEXT("Loading before save does not claim saved data"), Storage.HasSavedData());
	TestEqual(TEXT("Loading before save preserves registry"), Storage.GetItemCount(), 1);
	FObjectSaveData EmptyRecord;
	Storage.LoadRecord(ULimenTestStorageItem::StaticClass(), EmptyRecord);
	TestEqual(TEXT("Invalid record preserves existing value"), Item->Value, 7);
	TestEqual(TEXT("Invalid record does not change registry"), Storage.GetItemCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageDynamicLoadTest, "Limen.Storage.Load.DynamicAndCorruptRecords",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies dynamic storage loading skips corrupt records and invalid classes. */
bool FLimenStorageDynamicLoadTest::RunTest(const FString& Parameters)
{
	FTestStorage Storage(FLimenStorageSubsystem::EStorageType::Dynamic);
	ULimenTestStorageItem* Source = NewObject<ULimenTestStorageItem>();
	Source->Value = 42;
	FObjectSaveData ValidRecord(Source);
	FObjectSaveData CorruptRecord = ValidRecord;
	FArrayProperty* BytesProperty = FindFProperty<FArrayProperty>(FObjectSaveData::StaticStruct(), TEXT("ByteData"));
	if (!TestNotNull(TEXT("Save record byte payload accessible for corruption test"), BytesProperty)) { return false; }
	FScriptArrayHelper Bytes(BytesProperty, BytesProperty->ContainerPtrToValuePtr<void>(&CorruptRecord));
	Bytes.EmptyValues();
	ULimenStorageSaveData* Save = Storage.GenerateNewSaveData();
	Save->AddObjectSaveData(CorruptRecord);
	Save->AddObjectSaveData(ValidRecord);
	Storage.Load();
	TestEqual(TEXT("Only successfully loaded dynamic record is registered"), Storage.GetItemCount(), 1);
	ULimenTestStorageItem* Loaded = Cast<ULimenTestStorageItem>(Storage.GetItem(ULimenTestStorageItem::StaticClass()));
	if (TestNotNull(TEXT("Valid dynamic item created"), Loaded))
	{
		TestEqual(TEXT("Dynamic item receives saved value"), Loaded->Value, 42);
		TestTrue(TEXT("Dynamic item is a new instance"), Loaded != Source);
	}
	FObjectSaveData EmptyRecord;
	Storage.LoadRecord(nullptr, EmptyRecord);
	Storage.LoadRecord(ULimenStorageItem::StaticClass(), EmptyRecord);
	TestEqual(TEXT("Invalid or abstract dynamic classes do not add items"), Storage.GetItemCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageInitializationTest, "Limen.Storage.Lifecycle.InitialSaveAndReload",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies initialization, persistence, reload, and teardown behavior. */
bool FLimenStorageInitializationTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> SaveSubsystem(NewObject<ULimenSaveSubsystem>(GameInstance.Get()));
	TStrongObjectPtr<ULimenTestStorageItem> Context(NewObject<ULimenTestStorageItem>());
	const FString Slot = TEXT("LimenStorageLifecycle_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FTestStorage Storage;
	Storage.SetSaveName(Slot);
	Storage.AddItem(Context.Get());
	Context->Value = 91;
	Storage.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	TestTrue(TEXT("Initialization writes a real initial save"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
	TestEqual(TEXT("Explicit slot name is preserved"), Storage.GetSaveName(), Slot);
	Storage.DeinitializeStorage();
	FTestStorage Reloaded;
	Reloaded.SetSaveName(Slot);
	Context->Value = -1;
	Reloaded.AddItem(Context.Get());
	Reloaded.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	TestTrue(TEXT("Reinitialization detects existing disk data"), Reloaded.HasSavedData());
	TestEqual(TEXT("Initialization restores persisted item data"), Context->Value, 91);
	Context->Value = 123;
	Reloaded.SetSaveName(TEXT(""));
	AddExpectedError(TEXT("Failed to persist storage to slot"), EAutomationExpectedErrorFlags::Contains, 1);
	Reloaded.Save();
	TestNotNull(TEXT("Failed persistence retains the in-memory snapshot"), Reloaded.GetCurrentSaveData());
	Context->Value = -1;
	Reloaded.Load();
	TestEqual(TEXT("Failed persistence leaves snapshot reloadable"), Context->Value, 123);
	Reloaded.SetSaveName(Slot);
	Reloaded.DeinitializeStorage();
	TestTrue(TEXT("Test slot removed"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
	Reloaded.Save();
	TestFalse(TEXT("Save after teardown cannot recreate the disk slot"), UGameplayStatics::DoesSaveGameExist(Slot, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageDefaultSlotTest, "Limen.Storage.Lifecycle.DefaultSlotAndMissingDependency",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

/** @brief Verifies default slot naming and handling of missing initialization dependencies. */
bool FLimenStorageDefaultSlotTest::RunTest(const FString& Parameters)
{
	AddExpectedError(TEXT("Storage initialization requires a save subsystem"), EAutomationExpectedErrorFlags::Contains, 3);
	FTestStorage First;
	FTestStorage SameClass;
	FTestStorage OtherClass;
	First.InitializeStorage(nullptr, NewObject<ULimenTestStorageItem>());
	SameClass.InitializeStorage(nullptr, NewObject<ULimenTestStorageItem>());
	OtherClass.InitializeStorage(nullptr, NewObject<ULimenTestOtherStorageItem>());
	TestFalse(TEXT("Default storage slot is nonempty"), First.GetSaveName().IsEmpty());
	TestFalse(TEXT("Default slot has no directory separators"), First.GetSaveName().Contains(TEXT("/")));
	TestEqual(TEXT("Default slot is stable across instances"), SameClass.GetSaveName(), First.GetSaveName());
	TestNotEqual(TEXT("Different storage classes have separate default slots"), OtherClass.GetSaveName(), First.GetSaveName());
	TestFalse(TEXT("Missing dependency does not claim saved data"), First.HasSavedData());
	First.DeinitializeStorage();

	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> SaveSubsystem(NewObject<ULimenSaveSubsystem>(GameInstance.Get()));
	FTestStorage NoContext;
	AddExpectedError(TEXT("Storage initialization requires a save slot or context"), EAutomationExpectedErrorFlags::Contains, 1);
	NoContext.InitializeStorage(SaveSubsystem.Get(), nullptr);
	TestFalse(TEXT("Invalid initialization does not claim saved data"), NoContext.HasSavedData());
	NoContext.DeinitializeStorage();
	return true;
}

#endif