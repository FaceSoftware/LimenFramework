// Copyright Face Software. All Rights Reserved.


#include "LimenStorageSubsystem.h"

#include "LimenStorageItem.h"
#include "LimenStorageSaveData.h"
#include "BlueprintLibraries/LimenString.h"
#include "Engine/GameInstance.h"
#include "Subsystems/LimenSaveSubsystem.h"


FLimenStorageSubsystem::FLimenStorageSubsystem()
	: StorageType(EStorageType::Static), bHasSavedData(false)
{
	LoadFunctorMap.Add(EStorageType::Static, [&] (const UClass* Class, FObjectSaveData& Data)
		{
			const TStrongObjectPtr<ULimenStorageItem>* ItemPtr = StorageItems.FindByPredicate(
				[this, &Class] (const TStrongObjectPtr<ULimenStorageItem>& Test)
				{
					return Test->GetClass() == Class && Test->ShouldLoadData();
				});
			
			if (!ItemPtr)
			{
				Data.LoadData(ItemPtr->Get());
			}
		});
	
	LoadFunctorMap.Add(EStorageType::Dynamic, [&] (const UClass* Class, FObjectSaveData& Data)
		{
			ULimenStorageItem* Item = NewObject<ULimenStorageItem>(ContextObject.Get(), Class);
			check(Item != nullptr)
			Data.LoadData(Item);
			AddItem(Item);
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
	SaveSubsystemWeakPtr = InSaveSubsystem;
	if (ensureAlways(SaveSubsystemWeakPtr.IsValid()))
	{
		auto* TempSaveData = Cast<ULimenStorageSaveData>(SaveSubsystemWeakPtr->LoadData(SaveDataName));
		CurrentSaveData = TStrongObjectPtr(TempSaveData);
		bHasSavedData = CurrentSaveData.IsValid();
		if (!bHasSavedData)
		{
			// No previous save, create an initial save
			Save_Internal();
		}
		else
		{
			Load_Internal();
		}
	}
}

void FLimenStorageSubsystem::DeinitializeStorage()
{
	Save_Internal();
	
	StorageItems.Empty();
	CurrentSaveData.Reset();
	ContextObject.Reset();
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
	for (ULimenStorageItem* Setting : GetItems<ULimenStorageItem>())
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
	for (ULimenStorageItem* Setting : GetItems<ULimenStorageItem>())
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
	Out.Reserve(StorageItems.Num());
	for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
	{
		if (Item->IsA(Class))
		{
			Out.Push(Item.Get());
		}
	}
	return Out;
}

ULimenStorageItem* FLimenStorageSubsystem::GetItem(const TSubclassOf<ULimenStorageItem>& Class) const
{
	check(Class.Get() != nullptr);
	for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
	{
		if (Item->IsA(Class))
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
	StorageItems.Push(TStrongObjectPtr(NewItem));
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
		if (Item->ShouldSaveData())
		{
			CurrentSaveData->AddObjectSaveData(Item.Get());
		}
	}

	if (SaveSubsystemWeakPtr.IsValid())
	{
		verify(SaveSubsystemWeakPtr->SaveData(CurrentSaveData.Get(), SaveDataName));
	}
}

void FLimenStorageSubsystem::Load_Internal()
{
	const FLoadFunctor& LoadFunctor = GetLoadFunctor();
	if (!LoadFunctor) { return; }
		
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
