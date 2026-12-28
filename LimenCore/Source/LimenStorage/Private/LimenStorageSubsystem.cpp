// Copyright Face Software. All Rights Reserved.


#include "LimenStorageSubsystem.h"

#include "LimenStorageItem.h"
#include "LimenStorageSaveData.h"
#include "BlueprintLibraries/LimenString.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Kismet/GameplayStatics.h"
#include "Subsystems/LimenSaveSubsystem.h"
#include "UObject/Package.h"


DEFINE_LOG_CATEGORY_STATIC(LogLimenStorage, Log, All);


namespace
{
	/** @brief Builds the default save slot name from the context object's class path. */
	FString MakeDefaultStorageSlotName(const UObject* Context)
	{
		FString SlotName = TEXT("LimenStorage") + Context->GetClass()->GetPathName();
		SlotName.ReplaceInline(TEXT("/"), TEXT("_"));
		SlotName.ReplaceInline(TEXT("."), TEXT("_"));
		SlotName.ReplaceInline(TEXT(":"), TEXT("_"));
		return SlotName;
	}

	/** @brief Builds the default slot name of a local player. Only secondary players get a suffix. */
	FString MakeLocalPlayerStorageSlotName(const ULocalPlayer* LocalPlayer, const UObject* Context)
	{
		FString SlotName = MakeDefaultStorageSlotName(Context);
		const FPlatformUserId UserId = LocalPlayer->GetPlatformUserId();
		if (!UserId.IsValid())
		{
			// Without a platform user, the player index is the only way to tell players apart
			const int32 PlayerIndex = LocalPlayer->GetGameInstance()->GetLocalPlayers().IndexOfByKey(LocalPlayer);
			if (PlayerIndex > 0)
			{
				SlotName += FString::Printf(TEXT("_Player%d"), PlayerIndex);
			}
		}
		else if (UserId != IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser())
		{
			SlotName += FString::Printf(TEXT("_User%d"), UserId.GetInternalId());
		}
		return SlotName;
	}
}


FLimenStorageSubsystem::FLimenStorageSubsystem()
	: StorageType(EStorageType::Static), bHasSavedData(false)
{
	LoadFunctorMap.Add(EStorageType::Static, [&] (const UClass* Class, FObjectSaveData& Data)
		{
			TArray<ULimenStorageItem*> Candidates;
			for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
			{
				if (IsValid(Item.Get()) && Item->GetClass() == Class && Item->ShouldLoadData())
				{
					Candidates.Add(Item.Get());
				}
			}
			
			// A lone candidate takes the record; items sharing a class are matched by identifier
			ULimenStorageItem* const* ItemPtr = Candidates.Num() == 1
				? Candidates.GetData()
				: Candidates.FindByPredicate([&Data] (const ULimenStorageItem* Test)
				{
					return Test->GetUniqueDeterministicId() == Data.GetDeterministicId();
				});
			
			if (ItemPtr)
			{
				Data.LoadData(*ItemPtr);
			}
		});
	
	LoadFunctorMap.Add(EStorageType::Dynamic, [&] (const UClass* Class, FObjectSaveData& Data)
		{
			if (!Class || !Class->IsChildOf(ULimenStorageItem::StaticClass())
				|| Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists)) { return; }
			ULimenStorageItem* Item = NewObject<ULimenStorageItem>(
				ContextObject.IsValid() ? ContextObject.Get() : GetTransientPackage(), Class);
			if (Data.LoadData(Item))
			{
				AddItem(Item);
			}
		});
}

FLimenStorageSubsystem::~FLimenStorageSubsystem()
{
	StorageItems.Empty();
	CurrentSaveData.Reset();
	ContextObject.Reset();
}

void FLimenStorageSubsystem::InitializeStorage(ULimenSaveSubsystem* InSaveSubsystem, UObject* InContextObject)
{
	ContextObject = TStrongObjectPtr(InContextObject);
	SaveSubsystemWeakPtr.Reset();
	CurrentSaveData.Reset();
	bHasSavedData = false;
	if (SaveDataName.IsEmpty() && IsValid(InContextObject))
	{
		SaveDataName = MakeDefaultStorageSlotName(InContextObject);
	}
	if (SaveDataName.IsEmpty())
	{
		UE_LOG(LogLimenStorage, Warning, TEXT("Storage initialization requires a save slot or context."));
		return;
	}
	if (!IsValid(InSaveSubsystem))
	{
		UE_LOG(LogLimenStorage, Warning, TEXT("Storage initialization requires a save subsystem (slot '%s')."), *SaveDataName);
		return;
	}
	SaveSubsystemWeakPtr = InSaveSubsystem;
	auto* TempSaveData = Cast<ULimenStorageSaveData>(SaveSubsystemWeakPtr->LoadData(SaveDataName));
	CurrentSaveData = TStrongObjectPtr(TempSaveData);
	bHasSavedData = CurrentSaveData.IsValid();
	if (!bHasSavedData)
	{
		// ULimenSaveSubsystem stores slots under user index 0
		if (UGameplayStatics::DoesSaveGameExist(SaveDataName, 0))
		{
			UE_LOG(LogLimenStorage, Error, TEXT("Slot '%s' exists but cannot be loaded as storage data; persistence is disabled."), *SaveDataName);
			// Without a save subsystem, neither Save() nor teardown can overwrite the slot
			SaveSubsystemWeakPtr.Reset();
			return;
		}
		// No previous save, create an initial save
		Save_Internal();
	}
	else
	{
		Load_Internal();
	}
}

void FLimenStorageSubsystem::DeinitializeStorage()
{
	Save_Internal();
	
	StorageItems.Empty();
	CurrentSaveData.Reset();
	ContextObject.Reset();
	SaveSubsystemWeakPtr.Reset();
	bHasSavedData = false;
}

TArray<FText> FLimenStorageSubsystem::GetCategories() const
{
	TArray<FText> Categories;
	for (const ULimenStorageItem* Setting : GetItems<ULimenStorageItem>())
	{
		bool bAlreadyAdded = false;
		for (const FText& Category : Categories)
		{
			if (Setting->GetCategory().CompareTo(Category) == 0)
			{
				bAlreadyAdded = true;
				break;
			}
		}

		if (!bAlreadyAdded)
		{
			Categories.Push(Setting->GetCategory());
		}
	}
	
	return Categories;
}

TArray<FText> FLimenStorageSubsystem::GetCategoriesInAlphabeticalOrder() const
{
	TArray<FText> Categories = GetCategories();
	Categories.Sort(&ULimenString::CompareText);
	return Categories;
}

int32 FLimenStorageSubsystem::GetItemCount() const
{
	return StorageItems.Num();
}

bool FLimenStorageSubsystem::IsStorageEmpty() const
{
	return StorageItems.IsEmpty();
}

ULimenStorageItem* FLimenStorageSubsystem::GetItemWithDisplayName(TSubclassOf<ULimenStorageItem> ItemClass,
																  const FText& InDisplayName) const
{
	for (ULimenStorageItem* Setting : GetItems(ItemClass))
	{
		if (Setting->GetDisplayName().CompareTo(InDisplayName) == 0)
		{
			return Setting;
		}
	}
	return nullptr;
}

TArray<ULimenStorageItem*> FLimenStorageSubsystem::GetAllItemsOfCategory(TSubclassOf<ULimenStorageItem> ItemClass,
																		 const FText& InCategory) const
{
	TArray<ULimenStorageItem*> CategorySettings;
	for (ULimenStorageItem* Setting : GetItems(ItemClass))
	{
		if (Setting->GetCategory().CompareTo(InCategory) == 0)
		{
			CategorySettings.Push(Setting);
		}
	}
	return CategorySettings;
}

void FLimenStorageSubsystem::Save()
{
	Save_Internal();
}

void FLimenStorageSubsystem::Load()
{
	Load_Internal();
}

bool FLimenStorageSubsystem::HasSavedData() const
{
	return bHasSavedData;
}

TArray<ULimenStorageItem*> FLimenStorageSubsystem::GetItems(const TSubclassOf<ULimenStorageItem> Class) const
{
	TArray<ULimenStorageItem*> Out;
	if (!Class) { return Out; }
	Out.Reserve(StorageItems.Num());
	for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
	{
		if (IsValid(Item.Get()) && Item->IsA(Class))
		{
			Out.Push(Item.Get());
		}
	}
	return Out;
}

ULimenStorageItem* FLimenStorageSubsystem::GetItem(const TSubclassOf<ULimenStorageItem>& Class) const
{
	if (!Class) { return nullptr; }
	for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
	{
		if (IsValid(Item.Get()) && Item->IsA(Class))
		{
			return Item.Get();
		}
	}

	return nullptr;
}

FLimenStorageSubsystem::EStorageType FLimenStorageSubsystem::GetStorageType() const
{
	return StorageType;
}

void FLimenStorageSubsystem::AddItem(ULimenStorageItem* NewItem)
{
	if (!IsValid(NewItem)) { return; }
	StorageItems.AddUnique(TStrongObjectPtr(NewItem));
}

void FLimenStorageSubsystem::RemoveItem(ULimenStorageItem* NewItem)
{
	StorageItems.Remove(TStrongObjectPtr(NewItem));
}

ULimenStorageSaveData* FLimenStorageSubsystem::GetCurrentSaveData() const
{
	return CurrentSaveData.Get();
}

ULimenStorageSaveData* FLimenStorageSubsystem::GenerateNewSaveData()
{
	if (CurrentSaveData.IsValid())
	{
		CurrentSaveData.Reset();
	}

	auto* TempSaveData = NewObject<ULimenStorageSaveData>();
	CurrentSaveData = TStrongObjectPtr(TempSaveData);
	return CurrentSaveData.Get();
}

const TArray<TStrongObjectPtr<ULimenStorageItem>>& FLimenStorageSubsystem::GetStorageItems() const
{
	return StorageItems;
}

const FLimenStorageSubsystem::FLoadFunctor& FLimenStorageSubsystem::GetLoadFunctor()
{
	const EStorageType Type = GetStorageType();
	checkf(LoadFunctorMap.Contains(Type), TEXT("Unhandled storage type!"))
	return LoadFunctorMap[Type];
}

void FLimenStorageSubsystem::Save_Internal()
{
	GenerateNewSaveData();
	for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
	{
		if (IsValid(Item.Get()) && Item->ShouldSaveData())
		{
			CurrentSaveData->AddObjectSaveData(Item.Get());
		}
	}

	if (SaveSubsystemWeakPtr.IsValid())
	{
		if (SaveDataName.IsEmpty() || !SaveSubsystemWeakPtr->SaveData(CurrentSaveData.Get(), SaveDataName))
		{
			UE_LOG(LogLimenStorage, Warning, TEXT("Failed to persist storage to slot '%s'; in-memory data is retained."), *SaveDataName);
		}
	}
}

void FLimenStorageSubsystem::Load_Internal()
{
	if (!CurrentSaveData.IsValid()) { return; }
	const FLoadFunctor& LoadFunctor = GetLoadFunctor();
	if (!LoadFunctor) { return; }
	
	if (GetStorageType() == EStorageType::Dynamic)
	{
		// The snapshot replaces all saveable items; iterate a copy because RemoveItem mutates the registry
		const TArray<TStrongObjectPtr<ULimenStorageItem>> PreviousItems = StorageItems;
		for (const TStrongObjectPtr<ULimenStorageItem>& Item : PreviousItems)
		{
			if (IsValid(Item.Get()) && Item->ShouldSaveData())
			{
				RemoveItem(Item.Get());
			}
		}
	}
		
	const uint32 NumberOfItems = CurrentSaveData->GetObjectSaveDataCount();
	for (uint32 i = 0; i < NumberOfItems; ++i)
	{
		FObjectSaveData SaveData;
		if (!CurrentSaveData->GetObjectSaveData(i, SaveData)) { continue; }

		// Search the items for the class
		const FSoftClassPath& ArchiveClassPath = SaveData.GetObjectClass();
		const UClass* ItemClass = ArchiveClassPath.TryLoadClass<ULimenStorageItem>();
		if (!ItemClass) { continue; }

		LoadFunctor(ItemClass, SaveData);
	}
}


///
///
///


void ULimenGameInstanceStorageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	InitializeStorage(Collection.InitializeDependency<ULimenSaveSubsystem>(), this);
}

void ULimenGameInstanceStorageSubsystem::Deinitialize()
{
	Super::Deinitialize();
	DeinitializeStorage();
}

bool ULimenGameInstanceStorageSubsystem::HasSavedData() const
{
	return FLimenStorageSubsystem::HasSavedData();
}


///
///
///


void ULimenLocalPlayerStorageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	const ULocalPlayer* LocalPlayer = GetLocalPlayerChecked();
	const UGameInstance* GameInst = LocalPlayer->GetGameInstance();
	check(GameInst)
	ULimenSaveSubsystem* SaveSubsystem = GameInst->GetSubsystem<ULimenSaveSubsystem>();
	check(SaveSubsystem)
	
	if (SaveDataName.IsEmpty())
	{
		SaveDataName = MakeLocalPlayerStorageSlotName(LocalPlayer, this);
	}
	
	InitializeStorage(SaveSubsystem, this);
}

void ULimenLocalPlayerStorageSubsystem::Deinitialize()
{
	Super::Deinitialize();
	DeinitializeStorage();
}

bool ULimenLocalPlayerStorageSubsystem::HasSavedData() const
{
	return FLimenStorageSubsystem::HasSavedData();
}
