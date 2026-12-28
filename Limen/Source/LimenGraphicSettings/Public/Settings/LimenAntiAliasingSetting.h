// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenAntiAliasingSetting.generated.h"

class ULimenUpscalingSetting;


/** Anti-aliasing option and the console variables applied for that option. */
USTRUCT(BlueprintType)
struct FAntiAliasingSetting
{
	GENERATED_BODY()
	
	/** Displayable selection entry for this anti-aliasing mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSelectionSettingEntry Entry;
	/** Console-variable values applied when this mode is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TMap<FString, int32> CVars;
};


/** Provides anti-aliasing choices and applies their console-variable configuration. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenAntiAliasingSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** Creates the anti-aliasing setting. */
	ULimenAntiAliasingSetting();
	/** Populates the supported anti-aliasing choices. */
	virtual void SetDefaults() override;
	
protected:
	/** Configuration for disabling anti-aliasing. */
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting NONE;
	/** Configuration for FXAA. */
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting FXAA;
	/** Configuration for MSAA. */
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting MSAA;
	/** Configuration for TAA. */
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting TAA;
	/** Configuration for TSR. */
	UPROPERTY(EditAnywhere, Category="Anti Aliasing Setting")
	FAntiAliasingSetting TSR;
	
	/** Applies the selected mode's console-variable values. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;
	/** Returns whether multisample anti-aliasing is supported by the current platform. */
	virtual bool IsMSAASupported() const;

private:
	/** Console-variable handles for the active anti-aliasing configuration. */
	TArray<Limen::ModularSettings::FConsoleSettingPtr> SettingsCVars;
	
};
