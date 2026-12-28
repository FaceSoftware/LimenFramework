// Copyright Face Software. All Rights Reserved.


#include "Actors/LimenBattery.h"

#include "Attributes/LimenBatteryAttribute.h"


namespace
{
/** Marks the absence of a saved charge; valid charges are never negative. */
constexpr float NoSavedCharge = -1.f;
}

ALimenBattery::ALimenBattery()
{
	PrimaryActorTick.bCanEverTick = false;
	Capacity = CreateDefaultSubobject<ULimenBatteryAttribute>("BatteryAttribute");
	check(Capacity);
	SavedCharge = NoSavedCharge;
}

void ALimenBattery::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Capacity->Initialize();

	if (SavedCharge >= 0.f)
	{
		Capacity->SetCurrentValueAs(SavedCharge);
		SavedCharge = NoSavedCharge;
	}
}

void ALimenBattery::BeginPlay()
{
	Super::BeginPlay();
}

void ALimenBattery::Serialize(FArchive& Ar)
{
	if (!Ar.IsSaveGame() || !Capacity)
	{
		Super::Serialize(Ar);
		return;
	}

	// Delta serialization omits default values. The negative default keeps an empty battery in the record
	// and identifies records that carry no charge.
	SavedCharge = Ar.IsSaving() ? Capacity->GetCurrentValue() : NoSavedCharge;

	Super::Serialize(Ar);

	if (Ar.IsLoading() && SavedCharge >= 0.f)
	{
		Capacity->SetCurrentValueAs(SavedCharge);
	}

	// A charge restored before construction is kept so OnConstruction() can reapply it after initialization.
	if (Ar.IsSaving() || IsActorInitialized())
	{
		SavedCharge = NoSavedCharge;
	}
}

bool ALimenBattery::ShouldLoadData() const
{
	return Super::ShouldLoadData();
}

bool ALimenBattery::ShouldSaveData() const
{
	return Super::ShouldSaveData();
}

bool ALimenBattery::IsEmpty() const
{
	return Capacity->IsEmpty();
}

float ALimenBattery::GetPercentage() const
{
	if (!Capacity)
	{
		return 0;
	}
	
	return Capacity->GetCurrentValueAsPercentage();
}

void ALimenBattery::Drain(const float Value)
{
	Capacity->ModifyValueBy(-FMath::Abs(Value));
}

ULimenBatteryAttribute* ALimenBattery::GetBatteryCapacity() const
{
	return Capacity.Get();
}
