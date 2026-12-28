// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedActionKeyMapping.h"
#include "EnhancedInputSubsystemInterface.h"
#include "Settings/LimenSetting.h"
#include "LimenKeyBind.generated.h"


enum class EInputActionHandlingType : uint8;
class ULimenPlayerMappableKeySettings;
class UInputAction;

USTRUCT()
struct FSaveableEnhancedActionKeyMapping : public FEnhancedActionKeyMapping
{
	GENERATED_BODY()

	/** Creates an empty saveable mapping. */
	FSaveableEnhancedActionKeyMapping() = default;
	/** Copies an Enhanced Input mapping into the saveable representation. */
	explicit FSaveableEnhancedActionKeyMapping(const FEnhancedActionKeyMapping& InKeyMapping);
	/** Serializes the mapping's key name. */
	void Serialize(FArchive& Ar);
};

/** A modular setting that edits and persists one player-mappable action-key mapping. */
UCLASS(Blueprintable)
class LIMENKEYBINDSETTINGS_API ULimenKeyBind : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<FEnhancedActionKeyMapping>
{
	GENERATED_BODY()

public:		
	/** Creates a key-binding setting with its default metadata and edit state. */
	ULimenKeyBind();
	/** Serializes the setting and its saved mapping. */
	virtual void Serialize(FArchive& Ar) override;
	/** Logs an error if no default mapping with an input action has been assigned. */
	virtual void SetDefaults() override;
	/** Returns whether this binding can currently be edited. */
	virtual bool CanEdit() const override;
	/** Refreshes setting metadata and initializes it from the supplied mapping. */
	virtual void PostDataLoaded() override;
	
	/** Associates this setting with its owner subsystem and live action mapping. */
	void InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem, FEnhancedActionKeyMapping* InActionKeyMapping);
	/** Sets the handling type to be persisted for this binding. */
	void SetInputActionHandlingType(const EInputActionHandlingType NewType);

#pragma region TLimenSettingInterface
	
	/** Sets the current mapping value. */
	virtual bool SetNewValue(const FEnhancedActionKeyMapping& NewValue) override;
	/** Checks whether the proposed mapping is valid for this setting. */
	virtual bool IsValueValid(const FEnhancedActionKeyMapping& Test) override;
	/** Returns all available mapping values for this setting. */
	virtual const TArray<FEnhancedActionKeyMapping>& GetSettingValues() const & override final;
	/** Returns the current, potentially unapplied mapping. */
	virtual FEnhancedActionKeyMapping GetCurrentValue() const override final;
	/** Returns the mapping last applied to the input context. */
	virtual FEnhancedActionKeyMapping GetAppliedValue() const override final;
	
#pragma endregion

protected:
	/** Whether the mapping accepts edits through this setting. */
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	bool bCanEdit;
	/** Options used when rebuilding the enhanced-input mapping context. */
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	FModifyContextOptions RebuiltMappingContextOptions;
	/** Rebuild policy used after applying a mapping change. */
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	EInputMappingRebuildType RebuiltMappingContextType;
	
	/** Applies the current mapping to the live input mapping. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	/** Stores the current mapping as the applied value. */
	virtual void StoreAppliedValueFromCurrentValue() override;
	/** Replaces the current mapping with its configured default. */
	virtual void SetDefaultValueImplementation() override;

private:
	/** Persisted snapshot of the last applied mapping. */
	UPROPERTY(SaveGame)
	FSaveableEnhancedActionKeyMapping AppliedKeyMappingCopy;
	/** Current mapping value, including unapplied edits. */
	FEnhancedActionKeyMapping CurrentKeyMappingCopy;
	
	/** Persisted input handling type when the mapping permits overrides. */
	UPROPERTY(SaveGame)
	EInputActionHandlingType SavedInputHandlingType;
	
	/** Configured default mapping restored by the reset operation. */
	FEnhancedActionKeyMapping DefaultKeyMappingCopy;

	/** Pointer to the live mapping represented by this setting. */
	FEnhancedActionKeyMapping* ActiveKeyMappingPtr;
};