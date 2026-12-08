// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenDisplayMonitorSetting.generated.h"

class ULimenWindowModeSetting;
struct FDisplayMetrics;
struct FMonitorInfo;
/** Selects the display monitor used by the game window. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenDisplayMonitorSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** Creates the display-monitor setting. */
	ULimenDisplayMonitorSetting();
	/** Returns whether the monitor selection is currently editable. */
	virtual bool CanEdit() const override;
	/** Populates monitor choices from the available display metrics. */
	virtual void SetDefaults() override;
	/** Refreshes monitor state after saved data has been loaded. */
	virtual void PostDataLoaded() override;

protected:
	/** Format string for descriptions of non-primary monitors. */
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText MonitorDescriptionTextFormat;
	/** Format string for the primary monitor description. */
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	FText PrimaryMonitorDescriptionTextFormat;
	/** Allows changing monitors while the game is windowed. */
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	bool bAllowEditIfWindowed;
#if WITH_EDITORONLY_DATA
	/** Whether applying monitor changes is enabled in the editor. */
	UPROPERTY(EditAnywhere, Category="Display Monitor Setting")
	bool bApplySettingInEditor;
#endif
	
	/** Moves the game window to the selected monitor when applicable. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
private:
	friend struct FLimenDisplayMonitorTestAccess;
	/** Finds the monitor record corresponding to the selected monitor identifier. */
	static const FMonitorInfo* ResolveMonitor(const FDisplayMetrics& DisplayMetrics, FName MonitorId);
	/** Returns whether the current game window can be moved between monitors. */
	static bool CanMoveGameWindow();

	/** Window-mode setting observed for editability decisions. */
	TWeakObjectPtr<ULimenWindowModeSetting> WindowModeSetting;
	/** Cached result used to override normal editability rules. */
	bool bCanEditOverride;
	
	/** Updates monitor editability after the window-mode setting is applied. */
	void WindowModeSettingApplied(const ULimenSetting* Setting);
};
