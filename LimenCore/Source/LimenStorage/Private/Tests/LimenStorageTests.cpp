// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenStorageTestTypes.h"
#include "LimenStorageSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "Subsystems/SubsystemCollection.h"
#include "UObject/UnrealType.h"

#if UE_VERSION_OLDER_THAN(5, 5, 0)
#define LIMEN_STORAGE_TEST_CONTEXT_MASK EAutomationTestFlags::ApplicationContextMask
#else
#define LIMEN_STORAGE_TEST_CONTEXT_MASK EAutomationTestFlags_ApplicationContextMask
#endif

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageSameClassTest, "Limen.Storage.Load.SameClassItems",
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

/** @brief Verifies items sharing a class restore their own data regardless of registration order. */
bool FLimenStorageSameClassTest::RunTest(const FString& Parameters)
{
	FTestStorage Storage;
	ULimenTestStorageItem* First = NewObject<ULimenTestStorageItem>();
	ULimenTestStorageItem* Second = NewObject<ULimenTestStorageItem>();
	First->DevelopmentName = TEXT("First");
	Second->DevelopmentName = TEXT("Second");
	First->Value = 11;
	Second->Value = 22;
	Storage.AddItem(First);
	Storage.AddItem(Second);
	Storage.Save();
	Storage.RemoveItem(First);
	Storage.RemoveItem(Second);
	Storage.AddItem(Second);
	Storage.AddItem(First);
	First->Value = Second->Value = -1;
	Storage.Load();
	TestEqual(TEXT("First item receives its own value"), First->Value, 11);
	TestEqual(TEXT("Second item receives its own value"), Second->Value, 22);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageDynamicReloadTest, "Limen.Storage.Load.DynamicRepeatedReload",
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

/** @brief Verifies repeated loads and initializations do not duplicate dynamic items. */
bool FLimenStorageDynamicReloadTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> SaveSubsystem(NewObject<ULimenSaveSubsystem>(GameInstance.Get()));
	TStrongObjectPtr<ULimenTestStorageItem> Context(NewObject<ULimenTestStorageItem>());
	const FString Slot = TEXT("LimenStorageReload_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	FTestStorage Storage(FLimenStorageSubsystem::EStorageType::Dynamic);
	Storage.SetSaveName(Slot);
	ULimenTestStorageItem* Item = NewObject<ULimenTestStorageItem>();
	Item->Value = 42;
	ULimenTestTransientStorageItem* TransientItem = NewObject<ULimenTestTransientStorageItem>();
	Storage.AddItem(Item);
	Storage.AddItem(TransientItem);
	Storage.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	Storage.Load();
	Storage.Load();
	TestEqual(TEXT("Repeated loads keep the item count"), Storage.GetItemCount(), 2);
	Storage.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	Storage.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	TestEqual(TEXT("Repeated initialization keeps the item count"), Storage.GetItemCount(), 2);
	TestTrue(TEXT("Transient item is kept"),
		Storage.GetItem(ULimenTestTransientStorageItem::StaticClass()) == TransientItem);
	const ULimenTestStorageItem* Loaded = Cast<ULimenTestStorageItem>(Storage.GetItem(ULimenTestStorageItem::StaticClass()));
	if (TestNotNull(TEXT("Saved item restored"), Loaded))
	{
		TestEqual(TEXT("Restored item keeps its value"), Loaded->Value, 42);
	}
	Storage.DeinitializeStorage();
	TestTrue(TEXT("Test slot removed"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageForeignSlotTest, "Limen.Storage.Lifecycle.ForeignSlotPreserved",
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

/** @brief Verifies an existing slot holding another save class is never overwritten. */
bool FLimenStorageForeignSlotTest::RunTest(const FString& Parameters)
{
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>());
	TStrongObjectPtr<ULimenSaveSubsystem> SaveSubsystem(NewObject<ULimenSaveSubsystem>(GameInstance.Get()));
	TStrongObjectPtr<ULimenTestStorageItem> Context(NewObject<ULimenTestStorageItem>());
	const FString Slot = TEXT("LimenStorageForeign_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	ULimenSaveData* Original = NewObject<ULimenSaveData>();
	Original->AddObjectSaveData(Context.Get());
	if (!TestTrue(TEXT("Foreign save written"), SaveSubsystem->SaveData(Original, Slot))) { return false; }

	AddExpectedError(TEXT("cannot be loaded as storage data"), EAutomationExpectedErrorFlags::Contains, 1);
	FTestStorage Storage;
	Storage.SetSaveName(Slot);
	Storage.AddItem(Context.Get());
	Storage.InitializeStorage(SaveSubsystem.Get(), Context.Get());
	TestFalse(TEXT("Foreign data is not claimed as saved data"), Storage.HasSavedData());
	Storage.Save();
	Storage.DeinitializeStorage();

	const ULimenSaveData* Remaining = SaveSubsystem->LoadData(Slot);
	if (TestNotNull(TEXT("Foreign save still exists"), Remaining))
	{
		TestTrue(TEXT("Foreign save class is unchanged"), Remaining->GetClass() == ULimenSaveData::StaticClass());
		TestEqual(TEXT("Foreign save records are unchanged"), static_cast<int32>(Remaining->GetObjectSaveDataCount()), 1);
	}
	TestTrue(TEXT("Test slot removed"), UGameplayStatics::DeleteGameInSlot(Slot, 0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenStorageLocalPlayerSlotTest, "Limen.Storage.Lifecycle.LocalPlayerSlots",
	LIMEN_STORAGE_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

/** @brief Verifies local players get separate default slots and explicit names are preserved. */
bool FLimenStorageLocalPlayerSlotTest::RunTest(const FString& Parameters)
{
	if (!TestNotNull(TEXT("Engine available"), GEngine)) { return false; }
	TStrongObjectPtr<UGameInstance> GameInstance(NewObject<UGameInstance>(GEngine));
	GameInstance->InitializeStandalone();
	UWorld* World = GameInstance->GetWorld();
	TStrongObjectPtr<UGameViewportClient> Viewport(NewObject<UGameViewportClient>(GEngine));
	Viewport->Init(*GameInstance->GetWorldContext(), GameInstance.Get(), false);

	auto CreateStorage = [&Viewport](const FPlatformUserId UserId, const FString& SaveName)
	{
		ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
		Player->ViewportClient = Viewport.Get();
		Player->SetPlatformUserId(UserId);
		TStrongObjectPtr<ULimenTestLocalPlayerStorage> Storage(NewObject<ULimenTestLocalPlayerStorage>(Player));
		Storage->SetSaveName(SaveName);
		FSubsystemCollection<ULocalPlayerSubsystem> Collection;
		Storage->Initialize(Collection);
		return Storage;
	};
	const FPlatformUserId PrimaryUser = IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser();
	const FPlatformUserId SecondaryUser = FPlatformUserId::CreateFromInternalId(PrimaryUser.GetInternalId() + 1);
	const auto Primary = CreateStorage(PrimaryUser, FString());
	const auto Secondary = CreateStorage(SecondaryUser, FString());
	const auto Explicit = CreateStorage(SecondaryUser, TEXT("ExplicitSlot"));

	AddExpectedError(TEXT("Storage initialization requires a save subsystem"), EAutomationExpectedErrorFlags::Contains, 1);
	FTestStorage Unsuffixed;
	Unsuffixed.InitializeStorage(nullptr, Primary.Get());
	TestEqual(TEXT("Primary player keeps the class-path slot"), Primary->GetSaveName(), Unsuffixed.GetSaveName());
	TestNotEqual(TEXT("Local players get different default slots"), Secondary->GetSaveName(), Primary->GetSaveName());
	TestEqual(TEXT("Explicit slot name is preserved"), Explicit->GetSaveName(), FString(TEXT("ExplicitSlot")));

	GameInstance->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif