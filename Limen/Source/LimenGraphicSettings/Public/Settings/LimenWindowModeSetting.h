// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenWindowModeSetting.generated.h"

namespace EWindowMode
{
	enum Type : int;
}

/** Selects and applies the active display window mode. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenWindowModeSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()
	
public:
	/** Creates the window-mode setting and its available options. */
	ULimenWindowModeSetting();
	/** Populates the available window-mode options from configured choices. */
	virtual void SetDefaults() override;
	
	/** Returns the window mode that was most recently applied. */
	EWindowMode::Type GetAppliedWindowMode() const;

protected:
	/** Whether to include fullscreen as a selectable mode. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseFullscreen;
	/** Display identifier used for the fullscreen option. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseFullscreen"))
	FName FullscreenOptionDisplayId;
	
	/** Whether to include windowed fullscreen as a selectable mode. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseWindowedFullscreen;
	/** Display identifier used for the windowed-fullscreen option. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowedFullscreen"))
	FName WindowedFullscreenOptionDisplayId;
	
	/** Whether to include windowed mode as a selectable mode. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bUseWindowed;
	/** Display identifier used for the windowed option. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting", meta=(EditCondition="bUseWindowed"))
	FName WindowedOptionDisplayId;
	
#if WITH_EDITORONLY_DATA
	/** Whether applying this setting is enabled in the editor. */
	UPROPERTY(EditAnywhere, Category="Window Mode Setting")
	bool bApplySettingInEditor;
#endif
	
	/** Applies the selected window mode. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
	/** Converts an engine window mode to its configured selection identifier. */
	FName FormatWindowMode(EWindowMode::Type InType) const;
	/** Converts a selection identifier to its engine window mode. */
	EWindowMode::Type UnFormatWindowMode(const FName& InId) const;
};
