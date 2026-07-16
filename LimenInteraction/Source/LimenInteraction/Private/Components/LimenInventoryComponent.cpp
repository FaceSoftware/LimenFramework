// Copyright Face Software. All Rights Reserved.


#include "Components/LimenInventoryComponent.h"

#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"


ULimenInventoryComponent::ULimenInventoryComponent()
{
	SetIsReplicatedByDefault(true);
	SetIsReplicated(true);
	bWantsInitializeComponent = true;

	InventorySize = 0;
	CurrentInventorySize = 0;
	CurrentInventoryLoad = 0;
	bLimitedSize = false;
}

void ULimenInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedItemRegistries,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentInventorySize,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentInventoryLoad,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

void ULimenInventoryComponent::InitializeComponent()
{
	Super::InitializeComponent();
	
	ReplicatedItemRegistries.OwnerInventory = this;
	CurrentInventorySize = InventorySize;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentInventorySize, this)

	if (GetOwner() && GetOwner()->HasAuthority())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		for (auto& Item : StartingItems)
		{
			if (auto* ItemInst = GetWorld()->SpawnActor<AActor>(Item); ensureAlways(ItemInst))
			{
				AddItem(ItemInst);
			}
		}
	}
}

FInventoryUpdate& ULimenInventoryComponent::GetOnInventoryUpdated()
{
	return OnInventoryUpdated;
}

FInventoryUpdate& ULimenInventoryComponent::GetOnInventoryRefreshed()
{
	return OnInventoryRefreshed;
}

FInventoryItemUpdate& ULimenInventoryComponent::GetOnItemFailedToAdd()
{
	return OnItemFailedToAdd;
}

FInventoryItemUpdate& ULimenInventoryComponent::GetOnItemAdded()
{
	return OnItemAdded;
}

FInventoryItemUpdate& ULimenInventoryComponent::GetOnItemRemoved()
{
	return OnItemRemoved;
}

FInventoryItemUpdate& ULimenInventoryComponent::GetOnItemUpdated()
{
	return OnItemUpdated;
}

bool ULimenInventoryComponent::AddItem(const TScriptInterface<ILimenInventoryItem>& NewItem)
{
	if (!CanAddItem(NewItem))
	{
		return false;
	}
	
	TArray<FItemScriptInterface> Instances = SpawnItemInstances(NewItem);
	Instances.Push(NewItem);

	if (FItemRegistry* Registry = FindItemRegistry(NewItem.GetObject()->GetClass()))
	{
		Registry->ItemInstances.Append(Instances);
	}
	else
	{
		FItemRegistry NewRegistry;
		NewRegistry.ItemClass = NewItem.GetObject()->GetClass();
		NewRegistry.ItemInstances.Append(Instances);
		ItemRegistries.Push(MoveTemp(NewRegistry));
	}
	
	for (const auto& Item : Instances)
	{
		ItemAddedInternal(Item);
	}
	return true;
}

int32 ULimenInventoryComponent::AddItems(const TArray<FItemScriptInterface>& NewItems)
{
	int32 ItemsAdded = 0;
	for (const FItemScriptInterface& Item : NewItems)
	{
		// Todo: Seems unoptimized? Test AddItem() speed.
		ItemsAdded += static_cast<int32>(AddItem(Item));
	}
	return ItemsAdded;
}

ILimenInventory::FItemScriptInterface ULimenInventoryComponent::GetItem(const TSubclassOf<ABaseItemClass>& Class)
{
	FItemScriptInterface OutInterface;
	for (FItemRegistry* const& Registry : FindItemRegistries(Class))
	{
		if (!Registry->ItemInstances.IsEmpty())
		{
			OutInterface = Registry->ItemInstances.Pop();
			ItemRemovedInternal(OutInterface);
			break;
		}
	}
	
	return OutInterface;
}

bool ULimenInventoryComponent::GetItem(const FItemScriptInterface& Item)
{
	if (!Item.GetObject()) { return false; }

	TSubclassOf<ABaseItemClass> Class = Item.GetObject()->GetClass();
	return GetItem(MoveTemp(Class)).GetObject() != nullptr;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::GetItems(
	const TSubclassOf<ABaseItemClass>& Class)
{
	TArray<FItemScriptInterface> Out;
	for (FItemRegistry* const& Registry : FindItemRegistries(Class))
	{
		Out.Append(MoveTemp(Registry->ItemInstances));
	}
	for (FItemScriptInterface& ItemInterface : Out)
	{
		ItemRemovedInternal(ItemInterface);
	}
	
	return Out;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::GetItems(
	const TSubclassOf<ABaseItemClass>& ItemsClass, const int32 Count)
{
	TArray<FItemScriptInterface> Out;
	
	for (FItemRegistry* const& Registry : FindItemRegistries(ItemsClass))
	{
		const int32 CurrentCount = Out.Num();
		const int32 ItemsAvailable = Registry->ItemInstances.Num();
		
		if (CurrentCount + ItemsAvailable < Count)
		{
			Out.Append(MoveTemp(Registry->ItemInstances));
		}
		else if (CurrentCount + ItemsAvailable > Count)
		{
			const int32 NeededCount = Count - CurrentCount;
			for (int i = 0; i < NeededCount; ++i)
			{
				Out.Push(Registry->ItemInstances.Pop());
			}
		}
		else
		{
			Out.Append(MoveTemp(Registry->ItemInstances));
			break;
		}
	}
	
	return Out;
}

int32 ULimenInventoryComponent::GetItems(const TArray<FItemScriptInterface>& Items)
{
	int32 ItemCount = 0;
	for (const FItemScriptInterface& Item : Items)
	{
		ItemCount += static_cast<int32>(GetItem(Item));
	}
	return ItemCount;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::GetItems()
{
	TArray<FItemScriptInterface> Out;
	// Todo: Not sure if going 1 by 1 is faster or MoveTemp saves more time...
	for (FItemRegistry& Registry : ItemRegistries)
	{
		Out.Append(MoveTemp(Registry.ItemInstances));
	}
	for (auto& Item : Out)
	{
		ItemRemovedInternal(Item);
	}
	return Out;
}

ILimenInventory::FItemScriptInterface ULimenInventoryComponent::PeekItem(
	const TSubclassOf<ABaseItemClass>& ItemClass) const
{
	for (const FItemRegistry* Registry : FindItemRegistries(ItemClass))
	{
		for (const FItemScriptInterface& Item : Registry->ItemInstances)
		{
			return Item;
		}
	}
	return FItemScriptInterface();
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::PeekItems(const TSubclassOf<AActor>& ItemClass) const
{
	TArray<FItemScriptInterface> Out;
	for (const FItemRegistry* Registry : FindItemRegistries(ItemClass))
	{
		Out.Append(Registry->ItemInstances);
	}
	return Out;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::PeekItems(
	const TSubclassOf<ABaseItemClass>& ItemsClass, const int32 Count) const
{
	TArray<FItemScriptInterface> Out;
	
	for (const FItemRegistry* const& Registry : FindItemRegistries(ItemsClass))
	{
		const int32 CurrentCount = Out.Num();
		const int32 ItemsAvailable = Registry->ItemInstances.Num();
		
		if (CurrentCount + ItemsAvailable < Count)
		{
			Out.Append(Registry->ItemInstances);
		}
		else if (CurrentCount + ItemsAvailable > Count)
		{
			const int32 NeededCount = Count - CurrentCount;
			for (int i = 0; i < NeededCount; ++i)
			{
				Out.Push(Registry->ItemInstances[i]);
			}
		}
		else
		{
			Out.Append(Registry->ItemInstances);
			break;
		}
	}
	
	return Out;
}

TArray<ILimenInventory::FItemScriptInterface> ULimenInventoryComponent::PeekItems() const
{
	TArray<FItemScriptInterface> Out;
	for (const FItemRegistry& Registry : ItemRegistries)
	{
		TArray ArrayCopy = Registry.ItemInstances;
		Out.Append(ArrayCopy);
	}
	return Out;
}

bool ULimenInventoryComponent::ContainsItem(const FItemScriptInterface& Item) const
{
	if (!Item.GetObject()) { return false; }
	const FItemRegistry* Registry = FindItemRegistry(Item.GetObject()->GetClass());
	return Registry->ItemInstances.Find(Item) != INDEX_NONE;
}

bool ULimenInventoryComponent::CanAddItem(const TScriptInterface<ILimenInventoryItem>& Item) const
{
	if (!Item) return false;
	
	const FItemRegistry* Registry = FindItemRegistry(Item.GetObject()->GetClass());
	if (Registry && Registry->ItemInstances.Find(Item) != INDEX_NONE) { return false; }
	if (const int32 ItemQuantity = Item->GetItemQuantity(); !HasCapacity(ItemQuantity)) { return false; }

	return true;
}

int32 ULimenInventoryComponent::CanAddItems(const TArray<FItemScriptInterface>& Items) const
{
	int32 ItemsThatCanBeAdded = 0;
	for (const FItemScriptInterface& Item : Items)
	{
		ItemsThatCanBeAdded += static_cast<int32>(CanAddItem(Item));
	}
	return ItemsThatCanBeAdded;
}

bool ULimenInventoryComponent::IsEmpty() const
{
	return CurrentInventoryLoad <= 0;
}

bool ULimenInventoryComponent::IsFull() const
{
	return bLimitedSize ? CurrentInventoryLoad >= InventorySize : false;
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenInventoryComponent::LoadInventory(
	const TArray<TSubclassOf<AActor>>& NewInventoryToLoad)
{
	ItemRegistries.Empty(NewInventoryToLoad.Num());

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	TArray<TScriptInterface<ILimenInventoryItem>> OutLoadedItems;
	for (const TSubclassOf<AActor>& ItemClass : NewInventoryToLoad)
	{
		check(ItemClass->ImplementsInterface(ULimenInventoryItem::StaticClass()));
		
		bool bWasLoaded = false;
		AActor* ItemPtr = nullptr;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (It->GetClass() == ItemClass)
			{
				AddItemToRegistry(*It);
				bWasLoaded = true;
				ItemPtr = *It;
				break;
			}
		}

		if (!bWasLoaded)
		{
			AActor* TempItem = GetWorld()->SpawnActor<AActor>(ItemClass, Params);
			AddItemToRegistry(TempItem);
			ItemPtr = TempItem;
		}

		check(ItemPtr != nullptr);
		OutLoadedItems.Push(ItemPtr);
	}
	
	UpdateInventoryLoad();
	OnInventoryRefreshed.Broadcast(this);
	return OutLoadedItems;
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenInventoryComponent::SaveInventory() const
{
	TArray<TScriptInterface<ILimenInventoryItem>> Out;

	for (const FItemRegistry& Registry : ItemRegistries)
	for (const TScriptInterface<ILimenInventoryItem>& Item : Registry.ItemInstances)
	{
		Out.Push(Item);
	}

	return Out;
}

bool ULimenInventoryComponent::HasCapacity(const int32 ExtraDesiredSpace) const
{
	return !bLimitedSize ||
		  ((CurrentInventoryLoad + ExtraDesiredSpace) <= CurrentInventorySize);
}

void ULimenInventoryComponent::ItemAdded(const TScriptInterface<ILimenInventoryItem>& NewItem)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateAddItem(NewItem);
	}
}

void ULimenInventoryComponent::ItemRemoved(const TScriptInterface<ILimenInventoryItem>& Item)
{

}

void ULimenInventoryComponent::ReplicateAddItem(const TScriptInterface<ILimenInventoryItem>& NewItem)
{
	check(NewItem)
	check(GetOwner() && GetOwner()->HasAuthority())

	const int32 Index = ReplicatedItemRegistries.Items.Add(FLimenReplicatedInventoryItem(NewItem->GetActor()));
	ReplicatedItemRegistries.MarkItemDirty(ReplicatedItemRegistries.Items[Index]);
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItemRegistries, this)
}

void ULimenInventoryComponent::ReplicateRemoveItem(const TScriptInterface<ILimenInventoryItem>& Item)
{
	check(Item)
	check(GetOwner() && GetOwner()->HasAuthority())

	const int32 Index = ReplicatedItemRegistries.Items.IndexOfByPredicate(
		[Item] (const FLimenReplicatedInventoryItem& Test)
		{
			return Test.ItemInstance == Item->GetActor();
		});

	ReplicatedItemRegistries.Items.RemoveAt(Index);
	ReplicatedItemRegistries.MarkArrayDirty();
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, ReplicatedItemRegistries, this)
}

void ULimenInventoryComponent::ItemAddedInternal(const TScriptInterface<ILimenInventoryItem>& NewItem)
{
	if (!NewItem) { return; }
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateAddItem(NewItem);
	}
	UpdateInventoryLoad();
	ItemAdded(NewItem);
	OnItemAdded.Broadcast(NewItem);
	OnInventoryUpdated.Broadcast(this);
}

void ULimenInventoryComponent::ItemRemovedInternal(const TScriptInterface<ILimenInventoryItem>& Item)
{
	if (!Item) { return; }
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		ReplicateRemoveItem(Item);
	}
	
	UpdateInventoryLoad();
	ItemRemoved(Item);
	OnItemRemoved.Broadcast(Item);
	OnInventoryUpdated.Broadcast(this);
}

void ULimenInventoryComponent::AddItemToRegistry(const TScriptInterface<ILimenInventoryItem>& NewItem)
{
	check(NewItem != nullptr);
	
	if (IsFirstOfType(NewItem.GetObject()->GetClass()))
	{
		FItemRegistry Registry;
		Registry.ItemClass = NewItem.GetObject()->GetClass();
		Registry.ItemInstances.Push(NewItem);
		
		ItemRegistries.Push(Registry);
	}
	else
	{
		FItemRegistry* Registry = FindItemRegistry(NewItem.GetObject()->GetClass());
		Registry->ItemInstances.Push(NewItem);
	}
}

void ULimenInventoryComponent::RemoveItemsFromRegistry(const TSubclassOf<AActor>& ItemToRemove, const int32 Count)
{
	check(ItemToRemove)
	for (FItemRegistry& Registry : ItemRegistries)
	{
		if (Registry.ItemClass.LoadSynchronous() == ItemToRemove)
		{
			for (int i = 0; i < Count; ++i)
			{
				if (!Registry.ItemInstances.IsValidIndex(i))
				{
					return;
				}
				
				Registry.ItemInstances.RemoveAt(i, EAllowShrinking::Yes);
			}
		}
	}
}

void ULimenInventoryComponent::UpdateInventoryLoad()
{
	uint32 Count = 0;
	for (const auto& Entry : ItemRegistries)
	{
		Count += Entry.ItemInstances.Num();
	}
	CurrentInventoryLoad = Count;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, CurrentInventoryLoad, this)
}

TArray<FItemRegistry*> ULimenInventoryComponent::FindItemRegistries(const TSubclassOf<AActor>& ItemClass)
{
	TArray<FItemRegistry*> Out;
	if (ItemClass)
	{
		for (FItemRegistry& Entry : ItemRegistries)
		{
			const UClass* ClassPtr = Entry.ItemClass.LoadSynchronous();
			if (ClassPtr == ItemClass || ClassPtr->IsChildOf(ItemClass))
			{
				Out.Push(&Entry);
			}
		}
	}
	return Out;
}

FItemRegistry* ULimenInventoryComponent::FindItemRegistry(const TSubclassOf<AActor>& ItemClass)
{
	if (ItemClass)
	{
		for (FItemRegistry& Entry : ItemRegistries)
		{
			const UClass* ClassPtr = Entry.ItemClass.LoadSynchronous();
			if (ClassPtr == ItemClass || ClassPtr->IsChildOf(ItemClass))
			{
				return &Entry;
			}
		}
	}
	return nullptr;
}

TArray<const FItemRegistry*> ULimenInventoryComponent::FindItemRegistries(const TSubclassOf<AActor>& ItemClass) const
{
	TArray<const FItemRegistry*> Out;
	if (ItemClass)
	{
		for (const FItemRegistry& Entry : ItemRegistries)
		{
			const UClass* ClassPtr = Entry.ItemClass.LoadSynchronous();
			if (ClassPtr == ItemClass || ClassPtr->IsChildOf(ItemClass))
			{
				Out.Push(&Entry);
			}
		}
	}
	return Out;
}

const FItemRegistry* ULimenInventoryComponent::FindItemRegistry(const TSubclassOf<AActor>& ItemClass) const
{
	if (ItemClass)
	{
		for (const FItemRegistry& Entry : ItemRegistries)
		{
			const UClass* ClassPtr = Entry.ItemClass.LoadSynchronous();
			if (ClassPtr == ItemClass || ClassPtr->IsChildOf(ItemClass))
			{
				return &Entry;
			}
		}
	}
	return nullptr;
}

bool ULimenInventoryComponent::IsFirstOfType(const TSubclassOf<AActor>& ItemClass)
{
	for (const FItemRegistry* const& Registry : FindItemRegistries(ItemClass))
	{
		return !Registry->ItemInstances.IsEmpty();
	}
	return true;
}

TArray<TScriptInterface<ILimenInventoryItem>> ULimenInventoryComponent::SpawnItemInstances(const TScriptInterface<ILimenInventoryItem>& InItem) const
{
	TArray<TScriptInterface<ILimenInventoryItem>> Result;
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Template = InItem->GetActor();
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.Owner = InItem->GetActor()->GetOwner();
	for (int i = 1; i < InItem->GetItemQuantity(); ++i)
	{
		AActor* Item = GetWorld()->SpawnActor<AActor>(InItem.GetObject()->GetClass(), SpawnParameters);
		Result.Push(Item);
	}

	return Result;
}
