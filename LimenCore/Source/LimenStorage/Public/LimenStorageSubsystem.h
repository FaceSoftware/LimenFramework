// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenStorageItem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "LimenStorageSaveData.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "LimenStorageSubsystem.generated.h"


class ULimenSaveSubsystem;
class ULimenStorageSaveData;
class ULimenSettingsSaveData;


/**
 * @brief Manages storage operations and data persistence within the system.
 *
 * This class serves as the core component for handling file I/O, serialization,
 * and retrieval of persistent data. It abstracts the underlying storage mechanism,
 * providing a consistent interface for managing data life cycles and ensuring
 * that information is correctly saved to and loaded from non-volatile memory.
 */
class LIMENSTORAGE_API FLimenStorageSubsystem
{
public:
	using FLoadFunctor = TFunction<void(const UClass*, FObjectSaveData&)>;

	/**
	 * @brief Defines the mechanism used by the storage system to handle object instantiation and data mapping.
	 */
	enum class EStorageType : uint8
	{
		/**
		 * @brief Static storage expects all items belonging to the storage to be present at load time
		 * A good example are settings: Video, audio & other settings should be present at load time
		 * and are NOT dynamically added to the storage.
		 */
		Static,
		/**
		 * @brief Dynamic storage expects the storage to be empty at load time, and it will check the save data for
		 * which items were added and populate it accordingly.
		 * A good use case is collectibles that the player must discover in order to unlock them.
		 */
		Dynamic,
	};
	
	FLimenStorageSubsystem();
	virtual ~FLimenStorageSubsystem();
	
	virtual void InitializeStorage(ULimenSaveSubsystem* InSaveSubsystem, UObject* InContextObject);
	virtual void DeinitializeStorage();
	
	virtual TArray<FText> GetCategories() const;
	virtual TArray<FText> GetCategoriesInAlphabeticalOrder() const;
	virtual int32 GetItemCount() const;
	virtual bool IsStorageEmpty() const;
	
	virtual ULimenStorageItem* GetItemWithDisplayName(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InDisplayName) const;
	virtual TArray<ULimenStorageItem*> GetAllItemsOfCategory(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InCategory) const;

	template<typename ItemType = ULimenStorageItem>
	TArray<ItemType*> GetAllItemsOfCategory(const FText& InCategory) const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		
		TArray<ItemType*> CategorySettings;
		for (ItemType* Setting : GetItems<ItemType>())
		{
			if (Setting->GetCategory().CompareTo(InCategory) == 0)
			{
				CategorySettings.Push(Cast<ItemType>(Setting));
			}
		}
		return CategorySettings;
	}

	virtual void Save();
	virtual void Load();
	virtual bool HasSavedData() const;
	
	virtual TArray<ULimenStorageItem*> GetItems(TSubclassOf<ULimenStorageItem> Class) const;
	template<typename ItemType = ULimenStorageItem>
	TArray<ItemType*> GetItems() const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		
		TArray<ItemType*> Out;
		Out.Reserve(StorageItems.Num());
		for (const TStrongObjectPtr<ULimenStorageItem>& Item : StorageItems)
		{
			if (IsValid(Item.Get()) && Item->IsA<ItemType>())
			{
				Out.Push(CastChecked<ItemType>(Item.Get()));
			}
		}
		return Out;
	}
	
	template<typename ItemType>
	ItemType* GetItem() const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		return GetItem<ItemType>(ItemType::StaticClass());
	}

	template<typename ItemType>
	ItemType* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		return Cast<ItemType>(GetItem(Class));
	}
	
	ULimenStorageItem* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const;
	
	virtual EStorageType GetStorageType() const;

protected:
	EStorageType StorageType;
	FString SaveDataName;
	TMap<EStorageType, FLoadFunctor> LoadFunctorMap;
	
	virtual void AddItem(ULimenStorageItem* NewItem);
	virtual void RemoveItem(ULimenStorageItem* NewItem);

	ULimenStorageSaveData* GetCurrentSaveData() const;
	ULimenStorageSaveData* GenerateNewSaveData();
	
	const TArray<TStrongObjectPtr<ULimenStorageItem>>& GetStorageItems() const;
	virtual const FLoadFunctor& GetLoadFunctor();
	
private:
	TWeakObjectPtr<ULimenSaveSubsystem> SaveSubsystemWeakPtr;
	TArray<TStrongObjectPtr<ULimenStorageItem>> StorageItems;
	TStrongObjectPtr<ULimenStorageSaveData> CurrentSaveData;
	TStrongObjectPtr<UObject> ContextObject;

	bool bHasSavedData;

	virtual void Save_Internal();
	virtual void Load_Internal();
};


/**
 *
 */
UCLASS(Abstract)
class LIMENSTORAGE_API ULimenGameInstanceStorageSubsystem : public UGameInstanceSubsystem, public FLimenStorageSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, Category="Storage Subsystem")
	virtual bool HasSavedData() const override;
};



/**
 * 
 */
UCLASS(Abstract)
class LIMENSTORAGE_API ULimenLocalPlayerStorageSubsystem : public ULocalPlayerSubsystem, public FLimenStorageSubsystem
{
	GENERATED_BODY()
	
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	
	UFUNCTION(BlueprintCallable, Category="Storage Subsystem")
	virtual bool HasSavedData() const override;
};
