// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "LimenGraphicalSettingsCameraModifier.generated.h"

class ULimenGraphicalSettingsSubsystem;


/** Applies graphical settings to the camera's post-process blend. */
UCLASS()
class ULimenGraphicalSettingsCameraModifier : public UCameraModifier
{
	GENERATED_BODY()

public:
	/** Associates the modifier with the subsystem that supplies setting updates. */
	void BindSubsystem(ULimenGraphicalSettingsSubsystem* GraphicalSettingsSubsystem);
	
protected:
	/** Base post-process values supplied before graphical-setting contributions. */
	UPROPERTY(EditAnywhere, Category = "Graphical Settings Camera Modifier")
	FPostProcessSettings BasePostProcessSettings;
	
	/** Merges subsystem contributions into the camera's post-process settings. */
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;
	
private:
	/** Subsystem providing the active graphical settings. */
	TWeakObjectPtr<ULimenGraphicalSettingsSubsystem> Subsystem;
};
