// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenUpgradeShopComponent.h"

#include "Components/LimenCreditsComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"
#include "Upgrades/LimenUpgrade.h"


ULimenUpgradeShopComponent::ULimenUpgradeShopComponent()
{
	bAutoActivate = true;
	SetIsReplicatedByDefault(true);
	SetIsReplicated(true);

	bOnlyAllowSpecificQuantity = true;
	QuantityAvailable = 4;
	RerollCost = 500;

	Rerolls = 0;
}

void ULimenUpgradeShopComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, ReplicatedLimitedAvailableUpgrades,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Rerolls,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RerollCost,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

const TArray<TSubclassOf<ULimenUpgrade>>& ULimenUpgradeShopComponent::GenerateAvailableUpgrades()
{
	check(GetOwner()->HasAuthority())

	UpdateShopInternal();
	ShopUpdated();
	return LimitedAvailableUpgrades;
}

const TArray<TSubclassOf<ULimenUpgrade>>& ULimenUpgradeShopComponent::GetAllUpgrades() const
{
	return AllUpgrades;
}

bool ULimenUpgradeShopComponent::CanRerollShop(const ULimenCreditsComponent* CreditsComponent) const
{
	return CreditsComponent != nullptr && CreditsComponent->GetCredits() >= RerollCost;
}

void ULimenUpgradeShopComponent::RerollShop(ULimenCreditsComponent* CreditsComponent)
{
	check(GetOwner()->HasAuthority())
	if (!CanRerollShop(CreditsComponent) || !CreditsComponent->WithdrawCredits(RerollCost))
	{
		return;
	}

	++Rerolls;
	MARK_PROPERTY_DIRTY_FROM_NAME(ThisClass, Rerolls, this)

	UpdateShopInternal();
	ShopUpdated();
}

int32 ULimenUpgradeShopComponent::GetRerollCost() const
{
	return RerollCost;
}

void ULimenUpgradeShopComponent::UpdateShop()
{
	check(GetOwner()->HasAuthority())
	UpdateShopInternal();
	ShopUpdated();
}

void ULimenUpgradeShopComponent::ShopUpdated()
{
	LimitedAvailableUpgrades.Empty(ReplicatedLimitedAvailableUpgrades.Items.Num());
	for (auto& Upgrade : ReplicatedLimitedAvailableUpgrades.Items)
	{
		LimitedAvailableUpgrades.Push(Upgrade.Upgrade);
	}
	
	OnShopUpdated.Broadcast(this, LimitedAvailableUpgrades);
}

void ULimenUpgradeShopComponent::UpdateShopInternal() const
{
	const int32 Count = bOnlyAllowSpecificQuantity
		? FMath::Clamp(QuantityAvailable, 0, AllUpgrades.Num())
		: AllUpgrades.Num();
	LimitedAvailableUpgrades.Empty(Count);
	ReplicatedLimitedAvailableUpgrades.Items.Empty(Count);
	ReplicatedLimitedAvailableUpgrades.MarkArrayDirty();

	if (Count == 0) return;

	TArray<int32> RandomIndexes;
	if (bOnlyAllowSpecificQuantity)
	{
		RandomIndexes = ULimenGlobalRandomStreamSubsystem::Get()->GenerateRandomUniqueNumbers(
			0, AllUpgrades.Num() - 1, Count);
	}
	else
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			RandomIndexes.Add(Index);
		}
	}

	for (const auto RandomIndex : RandomIndexes)
	{
		FLimenUpgradeArrayItem Item;
		Item.Upgrade = AllUpgrades[RandomIndex];
		const int32 Index = ReplicatedLimitedAvailableUpgrades.Items.Add(Item);
		ReplicatedLimitedAvailableUpgrades.MarkItemDirty(ReplicatedLimitedAvailableUpgrades.Items[Index]);

		LimitedAvailableUpgrades.Push(AllUpgrades[RandomIndex]);
	}
}

void ULimenUpgradeShopComponent::OnRep_LimitedAvailableUpgrades()
{
	ShopUpdated();
}
