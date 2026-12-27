// Copyright Face Software. All Rights Reserved.


#include "Actors/LimenTool.h"

#include "TimerManager.h"
#include "Actors/LimenBattery.h"
#include "Attributes/LimenBatteryAttribute.h"
#include "Components/LimenAbilityComponent.h"
#include "Engine/World.h"


ALimenTool::ALimenTool()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.f;
	
	bStartActive = false;
	bIsActive = false;
	
	AbilityComponent = CreateDefaultSubobject<ULimenAbilityComponent>(TEXT("AbilityComponent"));
	AbilityComponent->bAutoActivate = true;
}

void ALimenTool::BeginPlay()
{
	Super::BeginPlay();

	if (IsActive())
	{
		// Activated or restored before play: reapply the behavior without broadcasting again.
		ToolActivated();
	}
	else if (!bStartActive || !ActivateTool())
	{
		ToolDeactivated();
	}
}

void ALimenTool::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DeactivateTool();
	Super::EndPlay(EndPlayReason);
}

void ALimenTool::Serialize(FArchive& Ar)
{
	const bool bWasActive = bIsActive;
	const bool bIsRestoring = Ar.IsSaveGame() && Ar.IsLoading();
	if (bIsRestoring)
	{
		// Delta serialization omits default values, so a record without the field holds an inactive tool.
		bIsActive = false;
	}

	Super::Serialize(Ar);

	// Restores that precede play are applied by BeginPlay().
	if (!bIsRestoring || !HasActorBegunPlay())
	{
		return;
	}

	if (IsActive())
	{
		ToolActivated();
	}
	else
	{
		ToolDeactivated();
	}

	if (IsActive() != bWasActive)
	{
		OnToolActiveStateChanged.Broadcast(IsActive());
	}
}

bool ALimenTool::ActivateTool()
{
	if (!CanActivate())
	{
		return false;
	}
	
	bIsActive = true;
	ToolActivated();

	OnToolActiveStateChanged.Broadcast(true);
	return true;
}

void ALimenTool::DeactivateTool()
{
	if (!IsActive()) { return; }

	bIsActive = false;
	ToolDeactivated();

	OnToolActiveStateChanged.Broadcast(false);
}

bool ALimenTool::ToggleTool()
{
	if (IsActive()) { DeactivateTool(); } else { ActivateTool(); }
	return IsActive();
}

bool ALimenTool::CanActivate() const
{
	return !IsActive();
}

bool ALimenTool::IsActive() const
{
	return bIsActive;
}

void ALimenTool::ToolActivated()
{
}

void ALimenTool::ToolDeactivated()
{
}
