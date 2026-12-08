// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Components/LimenModularSettingListener.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"


/** @brief Creates a listener component with ticking disabled. */
ULimenModularSettingListener::ULimenModularSettingListener()
{
	PrimaryComponentTick.bCanEverTick = false;
}

/** @brief Subscribes to setting updates when the owning player controller is active. */
void ULimenModularSettingListener::Activate(const bool bReset)
{
	Super::Activate(bReset);
	
	if (auto* PC = GetOwner<APlayerController>(); PC && (bReset || ShouldActivate()==true))
	{
		if (const auto* LocalPlayer = PC->GetLocalPlayer(); LocalPlayer && !ModularSettingsSubsystem.IsValid())
		{
			ModularSettingsSubsystem = LocalPlayer->GetSubsystem<ULimenModularSettingsSubsystem>();
			ModularSettingsSubsystem->OnSettingUpdated.AddUObject(this, &ThisClass::SettingUpdated);
		}
	}
}

/** @brief Handles component deactivation and its setting-update subscription. */
void ULimenModularSettingListener::Deactivate()
{
	if (ShouldActivate()==false)
	{
		check(ModularSettingsSubsystem.IsValid())
		ModularSettingsSubsystem->OnSettingUpdated.AddUObject(this, &ThisClass::SettingUpdated);
	}
	
	Super::Deactivate();
}

/** @brief Forwards a subsystem setting update through this component's delegate. */
void ULimenModularSettingListener::SettingUpdated(const ULimenSetting* Setting)
{
	OnSettingUpdated.Broadcast(Setting);
}
