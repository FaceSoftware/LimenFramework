// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Settings/LimenSetting.h"
#include "LimenModularSettingListener.generated.h"

class ULimenSetting;
class ULimenModularSettingsSubsystem;


/** Component that relays update notifications from a configured set of settings. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENMODULARSETTINGS_API ULimenModularSettingListener : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Broadcast when a setting observed by this component changes. */
	Limen::ModularSettings::FLimenSettingInterface::FSettingUpdated OnSettingUpdated;
	
	/** Creates an inactive setting listener. */
	ULimenModularSettingListener();
	/** Binds to the configured settings and begins forwarding updates. */
	virtual void Activate(bool bReset = false) override;
	/** Removes setting update bindings. */
	virtual void Deactivate() override;

protected:
	/** Setting classes whose update events are observed while active. */
	TArray<TSoftClassPtr<ULimenSetting>> SettingsToListen;

	/** Handles a setting update and broadcasts it to listeners. */
	virtual void SettingUpdated(const ULimenSetting* Setting);

private:
	/** Subsystem providing the settings currently observed by this component. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
	TWeakObjectPtr<ULimenModularSettingsSubsystem> ModularSettingsSubsystem;
};
