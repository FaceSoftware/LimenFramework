// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "../../../../../../FMOD/FMODStudio/Source/FMODStudioEditor/Private/AssetTypeActions_FMODEvent.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenWindowModeSetting.generated.h"

namespace EWindowMode
{
	enum Type : int;
}

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenWindowModeSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	ULimenWindowModeSetting();
	virtual void SetDefaults() override;
	
	EWindowMode::Type GetAppliedWindowMode() const;

protected:
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseFullscreen;
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseFullscreen"))
	FName FullscreenOptionDisplayId;
	
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseWindowedFullscreen;
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowedFullscreen"))
	FName WindowedFullscreenOptionDisplayId;
	
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseWindowed;
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowed"))
	FName WindowedOptionDisplayId;
	
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bApplySettingInEditor;
#endif
	
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	FName FormatWindowMode(EWindowMode::Type InType) const;
	EWindowMode::Type UnFormatWindowMode(const FName& InId) const;
};
