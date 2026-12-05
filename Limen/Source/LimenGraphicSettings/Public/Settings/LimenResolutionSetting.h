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

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenResolutionSetting : public ULimenSelectionSetting, public FTickableGameObject
{
	GENERATED_BODY()

public:
	ULimenResolutionSetting();
	virtual void NotifySubsystemInitialized(ULimenModularSettingsSubsystem* ModularSettingsSubsystem) override;
	virtual bool CanEdit() const override;
	virtual void SetDefaults() override;

#pragma region FTicakbleGameObject

	virtual void Tick( float DeltaTime ) override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual bool IsTickableInEditor() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	
#pragma endregion

protected:
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	float ResolutionChangeTimeout;
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	FText ConfirmationModalTitle;
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	FText ConfirmationModalText;
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="Screen Resolution Setting")
	bool bApplySettingInEditor;
#endif
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;

private:
	friend class FLimenResolutionConfirmationTest;
	friend class FLimenResolutionFormattingTest;

	bool bIsResolutionChangeConfirmed;
	bool bShouldTick;
	float CurrentTime;
	
	EWindowMode::Type CurrentWindowMode;
	EWindowMode::Type LastWindowMode;
	FName CachedResolutionId;

	TWeakObjectPtr<ULimenGenericModalWidget> ModalWidget;
	
	static FString FormatResolution(const FScreenResolutionRHI& InResolution);
	static FString FormatResolution(const uint32 Width, const uint32 Height);
	static FIntPoint DeFormatResolution(const FString& InResolutionString);
	
	void OnWindowModeApplied(const ULimenSetting* Setting);
	void OnMonitorDisplayApplied(const ULimenSetting* Setting);
	
	void ResolutionConfirmationReceived(ULimenGenericModalWidget* ULimenGenericModalWidget, const bool bConfirmed);
	void RepopulateResolutions();

	virtual FText FormatModalText(const float SecondsRemaining) const;
	
};
