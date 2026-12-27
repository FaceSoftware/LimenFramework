// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenTool.generated.h"


class ULimenAttributeBase;
class ULimenAbilityComponent;
class ULimenBatteryAttribute;
class FThreadedFunction;
class ALimenBattery;
struct FBatteryData;


/** Broadcast when a battery's remaining charge percentage changes. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBatteryChanged, const double, BatteryPercentage);
/** Broadcast with the tool's new active state after a transition. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FToolActivationDelegate, const bool, bIsActive);

/** Base class for an activatable inventory tool with an ability component. */
UCLASS(Blueprintable, BlueprintType)
class LIMENTOOLS_API ALimenTool : public ALimenItemBase
{
	GENERATED_BODY()

public:	
	/** Broadcast when the tool's active state changes. */
	UPROPERTY(BlueprintAssignable)
	FToolActivationDelegate OnToolActiveStateChanged;
	
	/** Creates the tool and its ability component. */
	ALimenTool();
	/** Applies the configured initial active state. */
	virtual void BeginPlay() override;
	/** Deactivates the tool before ending play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/** Reapplies the active state after restoring a SaveGame archive on a tool that has begun play. */
	virtual void Serialize(FArchive& Ar) override;

	/** Activates the tool if activation is currently allowed. */
	bool ActivateTool();
	/** Deactivates the tool if it is active. */
	void DeactivateTool();
	/** Switches between active and inactive states and returns the resulting state. */
	bool ToggleTool();

	/** Returns whether the tool can be activated in its current state. */
	virtual bool CanActivate() const;
	/** Returns whether the tool is currently active. */
	bool IsActive() const;

protected:
	/** Ability component used by this tool. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Limen")
	TObjectPtr<ULimenAbilityComponent> AbilityComponent;
	
	/** Whether the tool should activate automatically at play start. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Limen")
	bool bStartActive;

	/**
	 * Called after activation succeeds; override to implement tool-specific activation behavior.
	 */
	virtual void ToolActivated();
	/**
	 * Called after deactivation; override to implement tool-specific deactivation behavior.
	 */
	virtual void ToolDeactivated();

private:
	/** Current active state, persisted with actor save data. */
	UPROPERTY(SaveGame)
	bool bIsActive;
};
