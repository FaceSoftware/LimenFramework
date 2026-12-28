// Copyright Face Software. All Rights Reserved.


#include "Components/LimenAbilityComponent.h"

#include "Abilities/LimenAbilityBase.h"
#include "Attributes/LimenAttributeBase.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"


ULimenAbilityComponent::ULimenAbilityComponent(const FObjectInitializer& InObjectInitializer) : Super(InObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	bAutoActivate = true;
	bReplicateUsingRegisteredSubObjectList = true;

	bAbilitiesLoaded = false;
	bAttributesLoaded = false;

	AuthAbilityCount = -1;
	AuthAttributeCount = -1;
}

void ULimenAbilityComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Abilities,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, false))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, Attributes,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, false))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AuthAbilityCount,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, AuthAttributeCount,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

void ULimenAbilityComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (GetOwner()->HasAuthority())
	{
		DeactivateAllAbilities();
		DeactivateAllAttributes();

		DestroyAllAbilities();
		DestroyAllAttributes();
	}
}

void ULimenAbilityComponent::Activate(bool bReset)
{
	Super::Activate(bReset);

	if (!GetOwner()->HasAuthority()) { return; }
	if (!GetWorld()->IsGameWorld()) { return; }

	if (bReset)
	{
		DestroyAllAbilities();
		DestroyAllAttributes();
	}

	if (!bAbilitiesInstantiated) { InstantiateAbilities(); }
	if (!bAttributesInstantiated) { InstantiateAttributes(); }

	InitializeAbilities();
	InitializeAttributes();

	OnAbilityComponentReady.ExecuteIfBound(this);
}

void ULimenAbilityComponent::Deactivate()
{
	check(GetOwner()->HasAuthority())

	DeactivateAllAbilities();
	DeactivateAllAttributes();

	Super::Deactivate();
}

void ULimenAbilityComponent::AddAbilityClass(const TSubclassOf<ULimenAbilityBase>& AbilityClass)
{
	check(AbilityClass)
	AbilityClasses.Push(TSoftClassPtr<ULimenAbilityBase>(AbilityClass));
}

void ULimenAbilityComponent::AddAttributeClass(const TSubclassOf<ULimenAttributeBase>& AttributeClass)
{
	check(AttributeClass)
	AttributeClasses.Push(TSoftClassPtr<ULimenAttributeBase>(AttributeClass));
}

ULimenAbilityBase* ULimenAbilityComponent::AddAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClass)
{
	check(AbilityClass != nullptr);
	if (!GetOwner()->HasAuthority()) { return nullptr; }
	
	AbilityClasses.Push(TSoftClassPtr<ULimenAbilityBase>(AbilityClass));

	ULimenAbilityBase* Ability = NewObject<ULimenAbilityBase>(this, AbilityClass);
	Ability->Initialize(GetOwner());
	AddReplicatedSubObject(Ability);

	const int32 Index = Abilities->Add(FAbilityArrayItem(Ability));
	Abilities.MarkItemDirty(Abilities[Index]);

	// A negative count means abilities were never instantiated, so there is nothing to keep in sync yet.
	if (AuthAbilityCount >= 0)
	{
		AuthAbilityCount = Abilities->Num();
		MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAbilityCount, this);
	}

	return Ability;
}

ULimenAttributeBase* ULimenAbilityComponent::AddAttribute(const TSubclassOf<ULimenAttributeBase>& AttributeClass)
{
	check(AttributeClass != nullptr);
	if (!GetOwner()->HasAuthority()) { return nullptr; }
	
	AttributeClasses.Push(TSoftClassPtr<ULimenAttributeBase>(AttributeClass));

	ULimenAttributeBase* Attribute = NewObject<ULimenAttributeBase>(this, AttributeClass);
	Attribute->Initialize(GetOwner());
	AddReplicatedSubObject(Attribute);

	const int32 Index = Attributes->Add(FAttributeArrayItem(Attribute));
	Attributes.MarkItemDirty(Attributes[Index]);

	// A negative count means attributes were never instantiated, so there is nothing to keep in sync yet.
	if (AuthAttributeCount >= 0)
	{
		AuthAttributeCount = Attributes->Num();
		MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAttributeCount, this);
	}

	return Attribute;
}

bool ULimenAbilityComponent::IsReadyForGameplay() const
{
	return bAbilitiesLoaded && bAttributesLoaded;
}

void ULimenAbilityComponent::DeactivateAllAbilities()
{
	check(GetOwner()->HasAuthority())
	for (const FAbilityArrayItem& Ability : Abilities.Items)
	{
		if (!Ability.Item) { continue; }
		Ability->ForceDeactivateAbility();
		Ability->Deinitialize(GetOwner());
	}
}

void ULimenAbilityComponent::DestroyAllAbilities()
{
	check(GetOwner()->HasAuthority())
	for (FAbilityArrayItem& Ability : Abilities.Items)
	{
		if (!Ability.Item) { continue; }
		Ability->ForceDeactivateAbility();
		Ability->Deinitialize(GetOwner());

		RemoveReplicatedSubObject(*Ability);
		// Let's leave the garbage collection up to the engine
		// Ability->RemoveFromRoot();
		// Ability->MarkAsGarbage();
		Ability.Reset();
	}
	Abilities.Items.Empty();
	Abilities.MarkArrayDirty();
	bAbilitiesInstantiated = false;
	if (AuthAbilityCount >= 0)
	{
		AuthAbilityCount = Abilities->Num();
		MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAbilityCount, this);
	}
}

void ULimenAbilityComponent::DeactivateAllAttributes()
{
	check(GetOwner()->HasAuthority())
	for (const FAttributeArrayItem& Attribute : Attributes.Items)
	{
		if (!Attribute.Item) { continue; }
		Attribute->Deinitialize(GetOwner());
	}
}

void ULimenAbilityComponent::DestroyAllAttributes()
{
	check(GetOwner()->HasAuthority())
	for (FAttributeArrayItem& Attribute : Attributes.Items)
	{
		if (!Attribute.Item) { continue; }
		Attribute->Deinitialize(GetOwner());

		RemoveReplicatedSubObject(*Attribute);
		// Let's leave the garbage collection up to the engine
		// Attribute->RemoveFromRoot();
		// Attribute->MarkAsGarbage();
		Attribute.Reset();
	}
	Attributes.Items.Empty();
	Attributes.MarkArrayDirty();
	bAttributesInstantiated = false;
	if (AuthAttributeCount >= 0)
	{
		AuthAttributeCount = Attributes->Num();
		MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAttributeCount, this);
	}
}

ULimenAbilityBase* ULimenAbilityComponent::GetAbility(const TSubclassOf<ULimenAbilityBase> AbilityClass, const FName& DevelopmentName) const
{
	if (AbilityClass)
	{
		for (const FAbilityArrayItem& Ability : Abilities.Items)
		{
			if (*Ability == nullptr) { continue; }
			if (Ability->IsA(AbilityClass) && 
			   (DevelopmentName.IsNone() || Ability->GetDevelopmentName() == DevelopmentName))
			{
				return *Ability;
			}
		}
	}

	return nullptr;
}

ULimenAttributeBase* ULimenAbilityComponent::GetAttribute(const TSubclassOf<ULimenAttributeBase> AttributeClass, const FName& DevelopmentName) const
{
	if (AttributeClass)
	{
		for (const FAttributeArrayItem& Attribute : Attributes.Items)
		{
			if (*Attribute == nullptr) continue;
			if (Attribute->IsA(AttributeClass) &&
			   (DevelopmentName.IsNone() || Attribute->GetDevelopmentName() == DevelopmentName))
			{
				return *Attribute;
			}
		}
	}

	return nullptr;
}

TArray<ULimenAbilityBase*> ULimenAbilityComponent::GetAbilities() const
{
	TArray<ULimenAbilityBase*> Out;
	Out.Reserve(Abilities->Num());
	for (const FAbilityArrayItem& Ability : Abilities.Items) Out.Push(*Ability);
	return Out;
}

TArray<ULimenAttributeBase*> ULimenAbilityComponent::GetAttributes() const
{
	TArray<ULimenAttributeBase*> Out;
	Out.Reserve(Attributes->Num());
	for (const FAttributeArrayItem& Attribute : Attributes.Items) Out.Push(*Attribute);
	return Out;
}

void ULimenAbilityComponent::OnRep_ServerAbilityCount()
{
	UpdateNoAuthReadiness();
}

void ULimenAbilityComponent::OnRep_ServerAttributeCount()
{
	UpdateNoAuthReadiness();
}

void ULimenAbilityComponent::UpdateNoAuthReadiness()
{
	check(!GetOwner()->HasAuthority())
	const bool bWasReady = IsReadyForGameplay();
	bAbilitiesLoaded = Abilities->Num() == AuthAbilityCount;
	bAttributesLoaded = Attributes->Num() == AuthAttributeCount;
	if (!bWasReady && IsReadyForGameplay()) { OnAbilityComponentReady.ExecuteIfBound(this); }
}

void ULimenAbilityComponent::InitializeAbilities()
{
	for (auto& Ability : Abilities.Items)
	{
		if (Ability.Item) { Ability->Initialize(GetOwner()); }
	}
	bAbilitiesLoaded = true;
}

void ULimenAbilityComponent::InitializeAttributes()
{
	for (auto& Attribute : Attributes.Items)
	{
		if (Attribute.Item) { Attribute->Initialize(GetOwner()); }
	}
	bAttributesLoaded = true;
}

void ULimenAbilityComponent::InstantiateAbilities()
{
	check(GetOwner()->HasAuthority())
	check(Abilities->IsEmpty())

	Abilities->Reserve(AbilityClasses.Num());
	for (auto& AbilityClass : AbilityClasses)
	{
		if (ensure(!AbilityClass.IsNull()))
		{
			ULimenAbilityBase* Ability = NewObject<ULimenAbilityBase>(this, AbilityClass.LoadSynchronous());
			AddReplicatedSubObject(Ability);

			const int32 Index = Abilities->Add(FAbilityArrayItem(Ability));
			Abilities.MarkItemDirty(Abilities[Index]);
		}
	}
	bAbilitiesInstantiated = true;
	AuthAbilityCount = Abilities->Num();
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAbilityCount, this);
}

void ULimenAbilityComponent::InstantiateAttributes()
{
	check(GetOwner()->HasAuthority())
	check(Attributes->IsEmpty())

	Attributes->Reserve(AttributeClasses.Num());
	for (auto& AttributeClass : AttributeClasses)
	{
		if (ensure(!AttributeClass.IsNull()))
		{
			ULimenAttributeBase* Attribute = NewObject<ULimenAttributeBase>(this,
				AttributeClass.LoadSynchronous());
			AddReplicatedSubObject(Attribute);

			const int32 Index = Attributes->Add(FAttributeArrayItem(Attribute));
			Attributes.MarkItemDirty(Attributes[Index]);
		}
	}
	bAttributesInstantiated = true;
	AuthAttributeCount = Attributes->Num();
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAbilityComponent, AuthAttributeCount, this);
}
