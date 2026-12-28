// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Tickable.h"
#include "LimenResolutionSetting.generated.h"


namespace EWindowMode
{
	enum Type : int;
}

class ULimenGenericModalWidget;
struct FTimerHandle;
struct FScreenResolutionRHI;

/** Display-resolution setting that offers a timed confirmation and reverts if unconfirmed. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenResolutionSetting : public ULimenSelectionSetting, public FTickableGameObject
{
	GENERATED_BODY()

public:
	/** Initializes resolution-setting state. */
	ULimenResolutionSetting();
	/** Registers for related setting updates after subsystem initialization. */
	virtual void NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem) override;
	/** Returns whether resolution can be changed in the current window mode. */
	virtual bool CanEdit() const override;
	/** Rebuilds the available resolution choices and broadcasts their update. */
	virtual void SetDefaults() override;

#pragma region FTicakbleGameObject

	/** Updates the confirmation countdown and reverts an unconfirmed change. */
	virtual void Tick( float DeltaTime ) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	
#pragma endregion

protected:
	/** Maximum time allowed to confirm a newly applied resolution, in seconds. */
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	float ResolutionChangeTimeout;
	/** Title shown by the resolution confirmation modal. */
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	FText ConfirmationModalTitle;
	/** Body text shown by the resolution confirmation modal. */
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	FText ConfirmationModalText;
#if WITH_EDITORONLY_DATA
	/** Whether applying this setting is enabled in the editor. */
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	bool bApplySettingInEditor;
#endif
	
	/** Applies the selected resolution and starts its confirmation flow when appropriate. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	friend class FLimenResolutionConfirmationTest;
	friend class FLimenResolutionFormattingTest;

	/** Whether the user accepted the pending resolution change. */
	bool bIsResolutionChangeConfirmed;
	/** Whether the pending modal countdown should tick. */
	bool bShouldTick;
	/** Seconds remaining before the pending resolution is reverted. */
	float CurrentTime;
	
	/** Window mode observed when the resolution setting was last updated. */
	EWindowMode::Type CurrentWindowMode;
	/** Previous window mode, used to detect transitions affecting resolution editability. */
	EWindowMode::Type LastWindowMode;
	/** Identifier for the resolution cached before applying a potentially unsafe change. */
	FName CachedResolutionId;

	/** Confirmation modal shown while the user evaluates a new resolution. */
	TWeakObjectPtr<ULimenGenericModalWidget> ModalWidget;
	
	/** Formats an RHI resolution as the stored width-by-height identifier. */
	static FString FormatResolution(const FScreenResolutionRHI& InResolution);
	/** Formats width and height as the stored width-by-height identifier. */
	static FString FormatResolution(const uint32 Width, const uint32 Height);
	/** Parses a stored width-by-height identifier. */
	static FIntPoint DeFormatResolution(const FString& InResolutionString);

	/** Handles application of a window-mode setting. */
	void OnWindowModeApplied(const ULimenSetting* Setting);
	/** Handles application of a monitor-selection setting. */
	void OnMonitorDisplayApplied(const ULimenSetting* Setting);
	
	/** Processes acceptance or rejection of the resolution confirmation modal. */
	void ResolutionConfirmationReceived(ULimenGenericModalWidget* ULimenGenericModalWidget, const bool bConfirmed);
	/** Rebuilds the selectable resolution list for the current display. */
	void RepopulateResolutions();

	/** Builds the confirmation text using the supplied remaining time. */
	virtual FText FormatModalText(const float SecondsRemaining) const;
	
};
