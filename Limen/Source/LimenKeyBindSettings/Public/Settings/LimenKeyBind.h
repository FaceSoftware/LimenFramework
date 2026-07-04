// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedActionKeyMapping.h"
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
    bool Serialize(FArchive& Ar);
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
	
	void InitializeSetting(ULimenModularSettingsSubsystem* InOwnerSubsystem, FEnhancedActionKeyMapping* InActionKeyMapping);

#pragma region TLimenSettingInterface
	
	virtual bool SetNewValue(const FEnhancedActionKeyMapping& NewValue) override;
	virtual bool IsValueValid(const FEnhancedActionKeyMapping& Test) override;
	virtual const TArray<FEnhancedActionKeyMapping>& GetSettingValues() const override final;
	virtual FEnhancedActionKeyMapping GetCurrentValue() const override final;
	virtual FEnhancedActionKeyMapping GetAppliedValue() const override final;
	
#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
	virtual void PostDataLoaded() override;
	
#pragma endregion
	
	void SetInputActionHandlingType(const EInputActionHandlingType NewType);

protected:
	UPROPERTY(EditAnywhere)
	bool bCanEdit;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	virtual void SetDefaultValueImplementation() override;

private:
	UPROPERTY(SaveGame)
	FSaveableEnhancedActionKeyMapping AppliedKeyMapping;
	FEnhancedActionKeyMapping CurrentKeyMapping;
	UPROPERTY(SaveGame)
	EInputActionHandlingType SavedInputHandlingType;
	
	FEnhancedActionKeyMapping DefaultSelection;
	FEnhancedActionKeyMapping* ActionKeyMappingPtr;
};