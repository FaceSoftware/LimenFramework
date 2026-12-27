// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/LimenAbilityBase.h"
#include "Attributes/LimenAttributeBase.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Pawn.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Network/LimenNetworkUtils.h"
#include "LimenAbilityComponent.generated.h"


struct FAbilityArray;
/** Fast-array entry that holds one replicated ability object. */
USTRUCT()
struct FAbilityArrayItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Creates an empty array entry. */
	FAbilityArrayItem() = default;
	/** Creates an entry referencing the supplied ability. */
	explicit FAbilityArrayItem(ULimenAbilityBase* Ability)
	{
		Item = Ability;
	}

	UPROPERTY()
	TObjectPtr<ULimenAbilityBase> Item;
	
	/** Clears the referenced ability. */
	void Reset()
	{
		Item = nullptr;
	}
	/** Assigns an ability to this entry. */
	FAbilityArrayItem& operator=(ULimenAbilityBase* Ability)
	{
		Item = Ability;
		return *this;
	}
	/** Accesses the referenced ability's members. */
	ULimenAbilityBase* operator->()
	{
		return Item.Get();
	}
	/** Accesses the referenced ability's members through a const entry. */
	ULimenAbilityBase* operator->() const
	{
		return Item.Get();
	}
	/** Dereferences this entry to its ability. */
	ULimenAbilityBase* operator*()
	{
		return Item.Get();
	}
	/** Dereferences this const entry to its ability. */
	ULimenAbilityBase* operator*() const
	{
		return Item.Get();
	}

	void PreReplicatedRemove(const FAbilityArray& InArraySerializer) {}
	void PostReplicatedAdd(const FAbilityArray& InArraySerializer) {}
	void PostReplicatedChange(const FAbilityArray& InArraySerializer) {}
	FString GetDebugString() { return TEXT(""); }
};
/** Replicated fast array containing ability entries managed by the component. */
USTRUCT()
struct FAbilityArray : public FFastArraySerializer
{
	GENERATED_BODY()

	/** Ability entries replicated with Fast Array delta serialization. */
	UPROPERTY(Transient)
	TArray<FAbilityArrayItem> Items;

	TArray<FAbilityArrayItem>* operator->()
	{
		return &Items;
	}
	const TArray<FAbilityArrayItem>* operator->() const
	{
		return &Items;
	}
	TArray<FAbilityArrayItem>* operator*()
	{
		return &Items;
	}
	const TArray<FAbilityArrayItem>* operator*() const
	{
		return &Items;
	}
	FAbilityArrayItem& operator[](const int32 Index)
	{
		check(Items.IsValidIndex(Index));
		return Items[Index];
	}
	const FAbilityArrayItem& operator[](const int32 Index) const
	{
		check(Items.IsValidIndex(Index));
		return Items[Index];
	}

	operator TArray<FAbilityArrayItem>&()
	{
		return Items;
	}
	operator const TArray<FAbilityArrayItem>&()
	{
		return Items;
	}

	/** Serializes only changed ability entries for network replication. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FAbilityArrayItem, FAbilityArray>( Items, DeltaParms, *this );
	}
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FAbilityArray)

struct FAttributeArray;
/** Fast-array entry that holds one replicated attribute object. */
USTRUCT()
struct FAttributeArrayItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	/** Creates an empty array entry. */
	FAttributeArrayItem() = default;
	/** Creates an entry referencing the supplied attribute. */
	explicit FAttributeArrayItem(ULimenAttributeBase* Attribute)
	{
		Item = Attribute;
	}

	UPROPERTY()
	TObjectPtr<ULimenAttributeBase> Item;
	
	/** Clears the referenced attribute. */
	void Reset()
	{
		Item = nullptr;
	}
	/** Assigns an attribute to this entry. */
	FAttributeArrayItem& operator=(ULimenAttributeBase* Attribute)
	{
		Item = Attribute;
		return *this;
	}
	/** Compares entries by their referenced attribute objects. */
	bool operator==(const FAttributeArrayItem& Other) const
	{
		return Item.Get() == Other.Item.Get();
	}
	/** Accesses the referenced attribute's members. */
	ULimenAttributeBase* operator->() const
	{
		return Item.Get();
	}
	/** Accesses the referenced attribute's members. */
	ULimenAttributeBase* operator->()
	{
		return Item.Get();
	}
	/** Dereferences this entry to its attribute. */
	ULimenAttributeBase* operator*()
	{
		return Item.Get();
	}
	/** Dereferences this const entry to its attribute. */
	ULimenAttributeBase* operator*() const
	{
		return Item.Get();
	}

	void PreReplicatedRemove(const FAttributeArray& InArraySerializer) {}
	void PostReplicatedAdd(const FAttributeArray& InArraySerializer) {}
	void PostReplicatedChange(const FAttributeArray& InArraySerializer) {}
	FString GetDebugString() { return TEXT(""); }
};
/** Replicated fast array containing attribute entries managed by the component. */
USTRUCT()
struct FAttributeArray : public FFastArraySerializer
{
	GENERATED_BODY()

	/** Attribute entries replicated with Fast Array delta serialization. */
	UPROPERTY(Transient)
	TArray<FAttributeArrayItem> Items;

	TArray<FAttributeArrayItem>* operator->()
	{
		return &Items;
	}
	const TArray<FAttributeArrayItem>* operator->() const
	{
		return &Items;
	}
	TArray<FAttributeArrayItem>* operator*()
	{
		return &Items;
	}
	const TArray<FAttributeArrayItem>* operator*() const
	{
		return &Items;
	}
	FAttributeArrayItem& operator[](const int32 Index)
	{
		check(Items.IsValidIndex(Index));
		return Items[Index];
	}
	const FAttributeArrayItem& operator[](const int32 Index) const
	{
		check(Items.IsValidIndex(Index));
		return Items[Index];
	}

	operator TArray<FAttributeArrayItem>&()
	{
		return Items;
	}
	operator const TArray<FAttributeArrayItem>&()
	{
		return Items;
	}

	/** Serializes only changed attribute entries for network replication. */
	bool NetDeltaSerialize(FNetDeltaSerializeInfo & DeltaParms)
	{
		return FastArrayDeltaSerialize<FAttributeArrayItem, FAttributeArray>( Items, DeltaParms, *this );
	}
};
DECLARE_STRUCT_OPS_TYPE_TRAITS(FAttributeArray)


/**
 * @brief The ULimenAbilityComponent class is a component designed to manage, load,
 * and interact with abilities and attributes within the Limen ability system framework.
 * This component provides functionality to handle gameplay-related capabilities,
 * including ability initialization, attribute management, and dependency resolution.
 *
 * @deprecated ULimenAbilityComponent is deprecated. Use Unreal's Gameplay Ability System framework instead.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent,
	DeprecationMessage="ULimenAbilityComponent is deprecated. Use Unreal's Gameplay Ability System framework instead."))
class LIMENABILITYSYSTEM_API ULimenAbilityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	DECLARE_DELEGATE_OneParam(FAbilityComponentReady, ULimenAbilityComponent* /* AbilityComponent */);
	/**
	 * @brief Signals that all abilities and attributes are instantiated.
	 * Useful for clients since the objects are spawned over the network and will have a delay.
	 * On authority, this is executed after Activate().
	 */
	FAbilityComponentReady OnAbilityComponentReady;

	explicit ULimenAbilityComponent(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Registers replicated ability and attribute state. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** Releases ability and attribute state when the component ends play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Loads or initializes the component's configured ability and attribute classes. */
	virtual void Activate(bool bReset = false) override;
	/** Stops component activity. */
	virtual void Deactivate() override;
	
	/**
	 * Adds a new ability to the abilities list. Does not initialize it. Used for component default values.
	 *
	 * @param AbilityClass The class type of the ability being added. This defines the behavior and properties of the new ability.
	 */
	void AddAbilityClass(const TSubclassOf<ULimenAbilityBase>& AbilityClass);
	template<typename T>
	FORCEINLINE void AddAbilityClass()
	{
		static_assert(TIsDerivedFrom<T, ULimenAbilityBase>::Value);
		AddAbilityClass(T::StaticClass());
	}
	
	
	/**
	 * Adds a new attribute to the attributes list. Does not initialize it. Used for component default values.
	 *
	 * @param AttributeClass The class type of the ability being added. This defines the behavior and properties of the new ability.
	 */
	void AddAttributeClass(const TSubclassOf<ULimenAttributeBase>& AttributeClass);
	template<typename T>
	FORCEINLINE void AddAttributeClass()
	{
		static_assert(TIsDerivedFrom<T, ULimenAttributeBase>::Value);
		AddAttributeClass(T::StaticClass());
	}
	
	/**
	 * Adds a new ability to the component and initializes it.
	 *
	 * @param AbilityClass The class type of the ability being added. This defines the behavior and properties of the new ability.
	 * @return The new ability, or nullptr if the owner does not have authority.
	 */
	ULimenAbilityBase* AddAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClass);
	template<typename T>
	FORCEINLINE T* AddAbility()
	{
		static_assert(TIsDerivedFrom<T, ULimenAbilityBase>::Value);
		return Cast<T>(AddAbility(T::StaticClass()));
	}
	/**
	 * Adds a new attribute to the component and initializes it.
	 *
	 * @param AttributeClass The class type of the attribute being added. This defines the properties and behavior of the new attribute.
	 * @return The new attribute, or nullptr if the owner does not have authority.
	 */
	ULimenAttributeBase* AddAttribute(const TSubclassOf<ULimenAttributeBase>& AttributeClass);
	template<typename T>
	FORCEINLINE T* AddAttribute()
	{
		static_assert(TIsDerivedFrom<T, ULimenAttributeBase>::Value);
		return Cast<T>(AddAttribute(T::StaticClass()));
	}
	/**
	 * @brief Determines whether the ability component is ready for gameplay.
	 * @return True if abilities and attributes have been successfully loaded and initialized; false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Ability Component")
	bool IsReadyForGameplay() const;
	/**
	 * @brief Deactivates all abilities associated with the component.
	 * Iterates through the list of abilities and forces their deactivation. This ensures
	 * that no active abilities persist, which can be useful in scenarios like player death
	 * or transitioning out of gameplay.
	 */
	void DeactivateAllAbilities();
	/**
	 * @brief Destroys and deinitializes all abilities associated with this component.
	 *
	 * This method ensures that all abilities managed by the component are forcefully deactivated,
	 * removed from replication, deinitialized, and appropriately cleaned up. After invoking this method,
	 * the abilities' array is cleared, and the instantiated state is reset. This operation should only
	 * be executed on the authority side (server).
	 *
	 * @warning Ensure that the owner of this component has proper authority before calling this method.
	 */
	void DestroyAllAbilities();
	/**
	 * Deactivates all abilities associated with the component.
	 *
	 * Iterates through the list of abilities and forces their deactivation. This ensures
	 * that no active abilities persist, which can be useful in scenarios like player death
	 * or transitioning out of gameplay.
	 */
	void DeactivateAllAttributes();
	/**
	 * @brief Destroys and deinitializes all attributes managed by this component.
	 *
	 * This method ensures all attributes within the component are safely frozen, deinitialized,
	 * and destroyed. It explicitly checks for owner authority before performing the destruction
	 * process to ensure consistency in authoritative gameplay instances. During the process, each
	 * attribute's associated resources are released, replication references are removed, and the
	 * attribute entries are cleared from the internal list.
	 *
	 * After execution, the attribute system is reset to an uninstantiated state, making the component
	 * ready for re-initialization if needed.
	 */
	void DestroyAllAttributes();
	/**
	 * Retrieves an ability of the specified class type from the component's managed abilities.
	 * This method searches for an ability that matches the provided class or any subclass of the specified class within the component's ability collection.
	 *
	 * @param AbilityClass The class type of the ability to search for.
	 * @return A pointer to the matching ability if found; otherwise, returns nullptr.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities", meta=(DeterminesOutputType="AbilityClass"))
	ULimenAbilityBase* GetAbility(const TSubclassOf<ULimenAbilityBase> AbilityClass, const FName& DevelopmentName = NAME_None) const;
	/**
	 * Retrieves an ability of the specified type managed by the component.
	 *
	 * This method iterates through the collection of abilities stored in the component
	 * and searches for one that matches the specified type or a subclass of that type.
	 * If a matching ability is found, it is returned; otherwise, the method will return nullptr.
	 *
	 * @tparam AbilityClass The type of the ability being searched for. Must inherit from ULimenAbilityBase.
	 * @return A pointer to the matching ability if found; otherwise, nullptr.
	 */
	template<typename AbilityClass = ULimenAbilityBase>
	AbilityClass* GetAbility(const FName& DevelopmentName = NAME_None);
	/**
	 * Retrieves an instance of a specific ability class associated with this component.
	 * This method ensures that the requested ability class is derived from ULimenAbilityBase.
	 *
	 * @tparam AbilityClass The type of the ability expected, which must derive from ULimenAbilityBase.
	 * @param AbilityClassPtr A reference to the subclass of ULimenAbilityBase to locate the ability.
	 * @param DevelopmentName A unique identifier used to reference the ability for retrieval.
	 * @return A pointer to the derived ability class instance, or nullptr if the ability is not found.
	 */
	template<typename AbilityClass>
	AbilityClass* GetAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClassPtr, const FName& DevelopmentName = NAME_None);
	/**
	 * Retrieves an attribute of the specified class type from the managed attributes.
	 * This method searches for an attribute that matches the provided class or any
	 * subclass of the specified class within the component's attribute collection.
	 *
	 * @param AttributeClass The class type of the attribute to search for.
	 * @param DevelopmentName
	 * @return A pointer to the matching attribute if found, otherwise nullptr.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Abilities", meta=(DeterminesOutputType="AttributeClass"))
	ULimenAttributeBase* GetAttribute(const TSubclassOf<ULimenAttributeBase> AttributeClass, const FName& DevelopmentName = NAME_None) const;
	/**
	 * Retrieves an attribute of the specified type managed by the component.
	 *
	 * This method iterates through the collection of attributes stored in the component
	 * and searches for one that matches the specified type or a subclass of that type.
	 * If a matching attribute is found, it is returned; otherwise, the method will return nullptr.
	 *
	 * @tparam AttributeClass The type of the attribute being searched for. Must inherit from ULimenAttributeBase.
	 * @return A pointer to the matching attribute if found; otherwise, nullptr.
	 */
	template<typename AttributeClass = ULimenAttributeBase>
	AttributeClass* GetAttribute(const FName& DevelopmentName = NAME_None) const;
	/**
	 * Retrieves an attribute of the specified type by initializing it with the provided subclass and development name.
	 * This method ensures that the requested attribute is derived from the ULimenAttributeBase class.
	 *
	 * @tparam AttributeClass The specific type of the attribute to retrieve. Must derive from ULimenAttributeBase.
	 * @param AttributeClassPtr A subclass pointer specifying the type of attribute to fetch.
	 * @param DevelopmentName A unique name used to locate or initialize the desired attribute.
	 * @return A pointer to the attribute of the specified type, or nullptr if the attribute cannot be found or cast.
	 */
	template<typename AttributeClass>
	AttributeClass* GetAttribute(const TSubclassOf<ULimenAttributeBase> AttributeClassPtr, const FName& DevelopmentName = NAME_None) const;
	/**S 
	 * Retrieves a list of abilities currently associated with the component.
	 *
	 * @return A TArray containing pointers to ULimenAbilityBase objects
	 * representing the abilities managed by this component.
	 */
	TArray<ULimenAbilityBase*> GetAbilities() const;
	/**
	 * Retrieves all attributes currently associated with this ability component.
	 *
	 * @return An array of pointers to ULimenAttributeBase representing the attributes of this component.
	 */
	TArray<ULimenAttributeBase*> GetAttributes() const;
	/**
	 * Ensures that the specified ability dependency is initialized. This method checks if
	 * the ability associated with the given ability class is present and uninitialized,
	 * and if so, initializes it using the owner of the component.
	 */
	template<typename AbilityClass = ULimenAbilityBase>
	void InitializeAbilityDependency();
	/**
	 * Ensures that an attribute dependency within the ability system is properly initialized.
	 * If the specified attribute is not already initialized, this method will invoke its initialization
	 * process using the owning pawn, ensuring the attribute is ready for use.
	 */
	template<typename AttributeClass = ULimenAttributeBase>
	void InitializeAttributeDependency();
	
protected:
	/**
	 * Array of soft class pointers referencing ability classes in the Limen system.
	 * These classes define the abilities that can be associated with the actor and
	 * are loaded and used dynamically during gameplay.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TArray<TSoftClassPtr<ULimenAbilityBase>> AbilityClasses;
	/**
	 * Array of attribute class references used to define and manage specific
	 * attributes within the Limen ability system. These classes serve as templates
	 * for attributes associated with gameplay elements.
	 */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TArray<TSoftClassPtr<ULimenAttributeBase>> AttributeClasses;

private:
	/** Replicated instances of abilities managed by this component. */
	UPROPERTY(Replicated, Transient)
	FAbilityArray Abilities;
	/** Replicated instances of attributes managed by this component. */
	UPROPERTY(Replicated, Transient)
	FAttributeArray Attributes;
	/** Authority-side number of abilities, used to detect client readiness. */
	UPROPERTY(ReplicatedUsing=OnRep_ServerAbilityCount, Transient)
	int32 AuthAbilityCount;
	/** Authority-side number of attributes, used to detect client readiness. */
	UPROPERTY(ReplicatedUsing=OnRep_ServerAttributeCount, Transient)
	int32 AuthAttributeCount;

	/** Whether the configured ability classes have finished loading. */
	bool bAbilitiesLoaded;
	/** Whether the configured attribute classes have finished loading. */
	bool bAttributesLoaded;
	/** Whether ability objects have been instantiated. */
	bool bAbilitiesInstantiated;
	/** Whether attribute objects have been instantiated. */
	bool bAttributesInstantiated;

	UFUNCTION()
	/** Checks client ability readiness after the replicated count changes. */
	void OnRep_ServerAbilityCount();
	UFUNCTION()
	/** Checks client attribute readiness after the replicated count changes. */
	void OnRep_ServerAttributeCount();

	/** Updates readiness on a non-authority instance and signals when it first becomes ready. */
	void UpdateNoAuthReadiness();

	/** Loads configured ability classes and begins ability setup. */
	void InitializeAbilities();
	/** Loads configured attribute classes and begins attribute setup. */
	void InitializeAttributes();
	/** Creates configured ability objects on the component owner. */
	void InstantiateAbilities();
	/** Creates configured attribute objects on the component owner. */
	void InstantiateAttributes();
};


template <typename AbilityClass>
AbilityClass* ULimenAbilityComponent::GetAbility(const FName& DevelopmentName)
{
	static_assert(TIsDerivedFrom<AbilityClass, ULimenAbilityBase>::IsDerived);
	return Cast<AbilityClass>(GetAbility(AbilityClass::StaticClass(), DevelopmentName));
}

template <typename AbilityClass>
AbilityClass* ULimenAbilityComponent::GetAbility(const TSubclassOf<ULimenAbilityBase>& AbilityClassPtr,
	const FName& DevelopmentName)
{
	static_assert(TIsDerivedFrom<AbilityClass, ULimenAbilityBase>::IsDerived);
	return Cast<AbilityClass>(GetAbility(AbilityClassPtr, DevelopmentName));
}

template <typename AttributeClass>
AttributeClass* ULimenAbilityComponent::GetAttribute(const FName& DevelopmentName) const
{
	static_assert(TIsDerivedFrom<AttributeClass, ULimenAttributeBase>::IsDerived);
	return Cast<AttributeClass>(GetAttribute(AttributeClass::StaticClass(), DevelopmentName));
}

template <typename AttributeClass>
AttributeClass* ULimenAbilityComponent::GetAttribute(const TSubclassOf<ULimenAttributeBase> AttributeClassPtr,
	const FName& DevelopmentName) const
{
	static_assert(TIsDerivedFrom<AttributeClass, ULimenAttributeBase>::IsDerived);
	return Cast<AttributeClass>(GetAttribute(AttributeClassPtr, DevelopmentName));
}

template <typename AbilityClass>
void ULimenAbilityComponent::InitializeAbilityDependency()
{
	static_assert(TIsDerivedFrom<AbilityClass, ULimenAbilityBase>::IsDerived);
	if (ULimenAbilityBase* Ability = GetAbility<AbilityClass>(); Ability != nullptr)
	{
		if (!Ability->IsInitialized())
		{
			Ability->Initialize(Cast<APawn>(GetOwner()));
		}
	}
}

template <typename AttributeClass>
void ULimenAbilityComponent::InitializeAttributeDependency()
{
	static_assert(TIsDerivedFrom<AttributeClass, ULimenAttributeBase>::IsDerived);
	if (ULimenAttributeBase* Attribute = GetAttribute<AttributeClass>(); Attribute != nullptr)
	{
		if (!Attribute->IsInitialized())
		{
			Attribute->Initialize(Cast<APawn>(GetOwner()));
		}
	}
}
