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

	FSaveableEnhancedActionKeyMapping() = default;
	explicit FSaveableEnhancedActionKeyMapping(const FEnhancedActionKeyMapping& InKeyMapping);
    void Serialize(FArchive& Ar);
};

/**
 * 
 */
UCLASS(Blueprintable)
class LIMENKEYBINDSETTINGS_API ULimenKeyBind : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<FEnhancedActionKeyMapping>
{
	GENERATED_BODY()

public:		
	ULimenKeyBind();
	virtual void Serialize(FArchive& Ar) override;
	virtual void SetDefaults() override;
	virtual bool CanEdit() const override;
	virtual void PostDataLoaded() override;
	
	void InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem, FEnhancedActionKeyMapping* InActionKeyMapping);
	void SetInputActionHandlingType(const EInputActionHandlingType NewType);

#pragma region TLimenSettingInterface
	
	virtual bool SetNewValue(const FEnhancedActionKeyMapping& NewValue) override;
	virtual bool IsValueValid(const FEnhancedActionKeyMapping& Test) override;
	virtual const TArray<FEnhancedActionKeyMapping>& GetSettingValues() const & override final;
	virtual FEnhancedActionKeyMapping GetCurrentValue() const override final;
	virtual FEnhancedActionKeyMapping GetAppliedValue() const override final;
	
#pragma endregion

protected:
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	bool bCanEdit;
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	FModifyContextOptions RebuiltMappingContextOptions;
	UPROPERTY(EditAnywhere, Category="Keybind Setting")
	EInputMappingRebuildType RebuiltMappingContextType;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	virtual void StoreAppliedValueFromCurrentValue() override;
	virtual void SetDefaultValueImplementation() override;

private:
	UPROPERTY(SaveGame)
	FSaveableEnhancedActionKeyMapping AppliedKeyMappingCopy;
	FEnhancedActionKeyMapping CurrentKeyMappingCopy;
	
	UPROPERTY(SaveGame)
	EInputActionHandlingType SavedInputHandlingType;
	
	FEnhancedActionKeyMapping DefaultKeyMappingCopy;
	
	FEnhancedActionKeyMapping* ActiveKeyMappingPtr;
};