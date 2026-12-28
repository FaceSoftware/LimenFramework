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
	/** @brief Callback used to load a serialized item into a storage instance. */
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
		 * Items sharing a class need unique, non-empty DevelopmentName values to restore their own data.
		 */
		Static,
		/**
		 * @brief Dynamic storage expects the storage to be empty at load time, and it will check the save data for
		 * which items were added and populate it accordingly.
		 * A good use case is collectibles that the player must discover in order to unlock them.
		 */
		Dynamic,
	};
	
	/** @brief Creates a storage subsystem with default state. */
	FLimenStorageSubsystem();
	/** @brief Releases storage data and subsystem references. */
	virtual ~FLimenStorageSubsystem();
	
	/** @brief Initializes storage using the save subsystem and owning context. */
	virtual void InitializeStorage(ULimenSaveSubsystem* InSaveSubsystem, UObject* InContextObject);
	/** @brief Tears down storage and releases its items. */
	virtual void DeinitializeStorage();
	
	/** @brief Returns the distinct categories represented by stored items. */
	virtual TArray<FText> GetCategories() const;
	/** @brief Returns stored categories in alphabetical order. */
	virtual TArray<FText> GetCategoriesInAlphabeticalOrder() const;
	/** @brief Returns the number of stored items. */
	virtual int32 GetItemCount() const;
	/** @brief Returns whether the storage contains no items. */
	virtual bool IsStorageEmpty() const;
	
	/** @brief Finds an item by class and display name. */
	virtual ULimenStorageItem* GetItemWithDisplayName(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InDisplayName) const;
	/** @brief Returns items of a class belonging to the specified category. */
	virtual TArray<ULimenStorageItem*> GetAllItemsOfCategory(TSubclassOf<ULimenStorageItem> ItemClass, const FText& InCategory) const;

	/** @brief Returns typed items whose category matches the supplied text. */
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

	/** @brief Persists the current storage contents. */
	virtual void Save();
	/**
	 * @brief Loads storage contents from persisted data.
	 *
	 * Dynamic storage reverts to the snapshot: saveable items added since it are dropped and the others are
	 * replaced by new instances, so previously returned raw pointers no longer refer to stored items.
	 */
	virtual void Load();
	/** @brief Returns whether persisted storage data exists. */
	virtual bool HasSavedData() const;
	
	/** @brief Returns items matching the requested class. */
	virtual TArray<ULimenStorageItem*> GetItems(TSubclassOf<ULimenStorageItem> Class) const;
	/** @brief Returns all items cast to the requested storage item type. */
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
	
	/** @brief Finds the item of the specified type. */
	template<typename ItemType>
	ItemType* GetItem() const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		return GetItem<ItemType>(ItemType::StaticClass());
	}

	/** @brief Finds an item of the requested type and class. */
	template<typename ItemType>
	ItemType* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const
	{
		static_assert(std::is_base_of_v<ULimenStorageItem, ItemType>);
		return Cast<ItemType>(GetItem(Class));
	}
	
	/** @brief Finds an item whose class matches the supplied class. */
	ULimenStorageItem* GetItem(const TSubclassOf<ULimenStorageItem>& Class) const;
	
	/** @brief Returns the configured static or dynamic storage policy. */
	virtual EStorageType GetStorageType() const;

protected:
	/** @brief Storage policy used to populate items during loading. */
	EStorageType StorageType;
	/** @brief Save slot name used for this storage instance. */
	FString SaveDataName;
	/** @brief Callbacks keyed by storage policy for restoring saved items. */
	TMap<EStorageType, FLoadFunctor> LoadFunctorMap;
	
	/** @brief Adds an item to the managed storage collection. */
	virtual void AddItem(ULimenStorageItem* NewItem);
	/** @brief Removes an item from the managed storage collection. */
	virtual void RemoveItem(ULimenStorageItem* NewItem);

	/** @brief Returns the save data currently associated with this storage. */
	ULimenStorageSaveData* GetCurrentSaveData() const;
	/** @brief Creates an empty save-data object for this storage. */
	ULimenStorageSaveData* GenerateNewSaveData();
	
	/** @brief Returns the owned storage items. */
	const TArray<TStrongObjectPtr<ULimenStorageItem>>& GetStorageItems() const;
	/** @brief Returns the loader callback for the current storage policy. */
	virtual const FLoadFunctor& GetLoadFunctor();
	
private:
	/** @brief Save subsystem used to persist this storage. */
	TWeakObjectPtr<ULimenSaveSubsystem> SaveSubsystemWeakPtr;
	/** @brief Strong references to the items managed by this storage. */
	TArray<TStrongObjectPtr<ULimenStorageItem>> StorageItems;
	/** @brief Strong reference to the current storage save data. */
	TStrongObjectPtr<ULimenStorageSaveData> CurrentSaveData;
	/** @brief Context object used when initializing this storage. */
	TStrongObjectPtr<UObject> ContextObject;

	/** @brief Whether saved data was found for this storage. */
	bool bHasSavedData;

	/** @brief Internal implementation of saving storage contents. */
	virtual void Save_Internal();
	/** @brief Internal implementation of loading storage contents. */
	virtual void Load_Internal();
};


/** @brief Game-instance-scoped implementation of the storage subsystem. */
UCLASS(Abstract)
class LIMENSTORAGE_API ULimenGameInstanceStorageSubsystem : public UGameInstanceSubsystem, public FLimenStorageSubsystem
{
	GENERATED_BODY()
	
public:
	/** @brief Initializes storage for the owning game instance. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Deinitializes storage for the owning game instance. */
	virtual void Deinitialize() override;
	
	/** @brief Returns whether this game-instance storage has saved data. */
	UFUNCTION(BlueprintCallable, Category="Storage Subsystem")
	virtual bool HasSavedData() const override;
};



/** @brief Local-player-scoped implementation of the storage subsystem. */
UCLASS(Abstract)
class LIMENSTORAGE_API ULimenLocalPlayerStorageSubsystem : public ULocalPlayerSubsystem, public FLimenStorageSubsystem
{
	GENERATED_BODY()
	
public:
	/** @brief Initializes storage for the owning local player. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** @brief Deinitializes storage for the owning local player. */
	virtual void Deinitialize() override;
	
	/** @brief Returns whether this local-player storage has saved data. */
	UFUNCTION(BlueprintCallable, Category="Storage Subsystem")
	virtual bool HasSavedData() const override;
};
