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
	
	if (auto* PC = GetOwner<APlayerController>(); PC && IsActive())
	{
		if (const auto* LocalPlayer = PC->GetLocalPlayer(); LocalPlayer && !ModularSettingsSubsystem.IsValid())
		{
			const auto Bind = [this](ULimenModularSettingsSubsystem* Subsystem)
			{
				if (!Subsystem || BoundSubsystems.Contains(Subsystem)) { return; }
				Subsystem->OnSettingUpdated.AddUObject(this, &ThisClass::SettingUpdated);
				BoundSubsystems.Add(Subsystem);
			};
			
			// Without a filter every setting of the default subsystem lookup is forwarded.
			if (SettingsToListen.IsEmpty())
			{
				Bind(LocalPlayer->GetSubsystem<ULimenModularSettingsSubsystem>());
			}
			
			for (const FLimenListenedSetting& Listened : SettingsToListen)
			{
				if (Listened.SubsystemClass)
				{
					Bind(Cast<ULimenModularSettingsSubsystem>(LocalPlayer->GetSubsystemBase(Listened.SubsystemClass)));
				}
			}
			
			if (!BoundSubsystems.IsEmpty())
			{
				ModularSettingsSubsystem = BoundSubsystems[0];
			}
		}
	}
}

/** @brief Handles component deactivation and its setting-update subscription. */
void ULimenModularSettingListener::Deactivate()
{
	for (const auto& Subsystem : BoundSubsystems)
	{
		if (Subsystem.IsValid())
		{
			Subsystem->OnSettingUpdated.RemoveAll(this);
		}
	}
	BoundSubsystems.Reset();
	ModularSettingsSubsystem.Reset();
	
	Super::Deactivate();
}

/** @brief Forwards a listened subsystem setting update through this component's delegate. */
void ULimenModularSettingListener::SettingUpdated(const ULimenSetting* Setting)
{
	if (!Setting) { return; }
	
	const bool bIsListened = SettingsToListen.IsEmpty() || SettingsToListen.ContainsByPredicate([Setting](const FLimenListenedSetting& Listened)
	{
		const UClass* SettingClass = Listened.SettingClass.Get();
		return SettingClass && Listened.SubsystemClass && Setting->IsA(SettingClass)
			&& Setting->GetOwnerSubsystem()->IsA(Listened.SubsystemClass);
	});
	
	if (bIsListened)
	{
		OnSettingUpdated.Broadcast(Setting);
	}
}
