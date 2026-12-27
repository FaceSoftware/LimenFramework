// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Settings/LimenSetting.h"
#include "LimenModularSettingListener.generated.h"

class ULimenSetting;
class ULimenModularSettingsSubsystem;


/** A setting class paired with the subsystem class that manages it. */
USTRUCT()
struct LIMENMODULARSETTINGS_API FLimenListenedSetting
{
	GENERATED_BODY()

	/** Setting class whose update events are observed, including its child classes. */
	UPROPERTY(EditAnywhere, Category=Settings)
	TSoftClassPtr<ULimenSetting> SettingClass;

	/** Subsystem class in which the setting is looked up. */
	UPROPERTY(EditAnywhere, Category=Settings)
	TSubclassOf<ULimenModularSettingsSubsystem> SubsystemClass;
};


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
	/** Settings whose update events are observed while active. Every setting is forwarded when empty. */
	UPROPERTY(EditAnywhere, Category=Settings)
	TArray<FLimenListenedSetting> SettingsToListen;

	/** Handles a setting update and broadcasts it to listeners. */
	virtual void SettingUpdated(const ULimenSetting* Setting);

private:
	/** First subsystem providing the settings currently observed by this component. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
	TWeakObjectPtr<ULimenModularSettingsSubsystem> ModularSettingsSubsystem;

	/** Every subsystem this component is currently bound to. */
	TArray<TWeakObjectPtr<ULimenModularSettingsSubsystem>> BoundSubsystems;
};
