// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedActionKeyMapping.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "LimenKeyBindSubsystem.generated.h"


class UInputMappingContext;
class ULimenKeyBindDeveloperSettings;

DECLARE_MULTICAST_DELEGATE_OneParam(FKeyBindUpdate, const FEnhancedActionKeyMapping& /* ActionKeyMapping */)

/** Manages input mapping contexts and exposes player-mappable key bindings. */
UCLASS()
class LIMENKEYBINDSETTINGS_API ULimenKeyBindSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()
	
	using FMappingContextSoftPtr = TSoftObjectPtr<UInputMappingContext>;
	using FPawnClassSoftPtr = TSoftClassPtr<APawn>;
	using FPlayerControllerClassSoftPtr = TSoftClassPtr<APlayerController>;

public:
	/** Broadcasts after an action-key mapping is updated. */
	FKeyBindUpdate OnKeyBindUpdate;
	
	/** Creates the key-binding subsystem. */
	ULimenKeyBindSubsystem();
	/** Determines whether this subsystem should be created for the supplied outer. */
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	/** Initializes mapping contexts and setting callbacks. */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	/** Releases subsystem resources and mapping contexts. */
	virtual void Deinitialize() override;
#if WITH_EDITOR
	/** Returns whether settings are persisted while running in the editor. */
	virtual bool UseStorageInEditor() const override;
#endif

	/** Returns the player mapping context associated with controller type `T`. */
	template<typename T>
	UInputMappingContext* GetPlayerInputMappingContext() const;
	/** Returns the pawn mapping context associated with pawn type `T`. */
	template<typename T>
	UInputMappingContext* GetPawnInputMappingContext() const;
	/** Returns the mapping context associated with a player controller. */
	UInputMappingContext* GetPlayerInputMappingContext(const APlayerController* PlayerController) const;
	/** Returns the mapping context associated with a pawn. */
	UInputMappingContext* GetPawnInputMappingContext(const APawn* Pawn) const;
	/** Returns the mapping context registered for a player-controller class. */
	UInputMappingContext* GetPlayerInputMappingContext(const TSubclassOf<APlayerController>& PlayerControllerClass) const;
	/** Returns the mapping context registered for a pawn class. */
	UInputMappingContext* GetPawnInputMappingContext(const TSubclassOf<APawn>& Pawn) const;

	/** Finds the mapping context containing the specified input action. */
	UInputMappingContext* GetInputMappingByAction(const UInputAction* Action) const;
	/** Returns the mutable mapping for an input action, or nullptr if the action is null or unmapped. */
	FEnhancedActionKeyMapping* FindActionKeyMappingByAction(const UInputAction* Action);
	/** Returns the mutable mapping for an input action; a miss raises an ensure and returns an empty mapping. */
	FEnhancedActionKeyMapping& GetActionKeyMappingByAction(const UInputAction* Action);
	/** Replaces the mapping for an input action and reports whether it succeeded. */
	bool SetActionKeyMappingByAction(const UInputAction* Action, const FEnhancedActionKeyMapping& InActionKeyMapping);
	
protected:
	/** Loads the default key-binding setting objects. */
	virtual void LoadDefaultSettingsList() override;

private:
	friend struct FLimenKeyBindTestAccess;

	/** Developer configuration used to construct runtime mappings and settings. */
	TWeakObjectPtr<const ULimenKeyBindDeveloperSettings> SubsystemSettings;
	
	/** Runtime mapping contexts keyed by their configured controller classes. */
	TMap<TSoftClassPtr<APlayerController>, TWeakObjectPtr<UInputMappingContext>> PlayerMappingContexts;
	/** Runtime mapping contexts keyed by their configured pawn classes. */
	TMap<TSoftClassPtr<APawn>, TWeakObjectPtr<UInputMappingContext>> PawnMappingContexts;
	
	/** Strong references retaining duplicated runtime mapping contexts. */
	TArray<TStrongObjectPtr<UInputMappingContext>> MappingContexts;

	/** Broadcasts the applied mapping after a setting has been applied. */
	void SettingApplied(const ULimenSetting* Setting);
};

template <typename T>
UInputMappingContext* ULimenKeyBindSubsystem::GetPlayerInputMappingContext() const
{
	static_assert(TIsDerivedFrom<T, APlayerController>::Value);

	return GetPlayerInputMappingContext(T::StaticClass());
}

template <typename T>
UInputMappingContext* ULimenKeyBindSubsystem::GetPawnInputMappingContext() const
{
	static_assert(TIsDerivedFrom<T, APawn>::Value);

	return GetPawnInputMappingContext(T::StaticClass());
}
