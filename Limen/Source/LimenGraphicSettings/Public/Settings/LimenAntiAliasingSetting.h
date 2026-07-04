// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenAntiAliasingSetting.generated.h"

class ULimenUpscalingSetting;


USTRUCT(BlueprintType)
struct FAntiAliasingSetting
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSelectionSettingEntry Entry;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, int32> CVars;
};


/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenAntiAliasingSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:	
	ULimenAntiAliasingSetting();
	virtual void SetDefaults() override;
	
protected:
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting NONE;
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting FXAA;
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting MSAA;
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting TAA;
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting TSR;
	
	virtual void ApplySettingImplementation(bool bUserRequest) override;
	virtual bool IsMSAASupported() const;
	
private:
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
	
};
