// Copyright Face Software. All Rights Reserved.


#include "Attributes/LimenAttributeBase.h"

#include "TimerManager.h"
#include "BlueprintLibraries/LimenCoreStatics.h"
#include "Components/LimenAbilityComponent.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"


ULimenAttributeBase::ULimenAttributeBase() : FTickableGameObject(ETickableTickType::Never)
{
	MaxValue = 100.f;
	InitialValue = 100.f;
	RechargeRate = 0.f;
	CurrentValue = 0.f;
	bIsInitialized = false;
	bIsFrozen = false;
	bIsFrozenByDeactivation = false;
	bShouldFreezeWhenValueIsReached = false;
#if WITH_EDITORONLY_DATA
	bLogValue = false;
#endif
	bIsBeingUpdatedByRecharge = false;
	RechargeDelay = FFloatRange(0.f, 0.f);
}

void ULimenAttributeBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, CurrentValue,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, RechargeRate,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, MaxValue,
		FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

bool ULimenAttributeBase::IsSupportedForNetworking() const
{
	// Super::IsSupportedForNetworking();
	return true;
}

/** Selects local and remote execution based on the owning actor's net role and RPC flags. */
int32 ULimenAttributeBase::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	// return Super::GetFunctionCallspace(Function, Stack);

	if (Function->FunctionFlags & FUNC_Static || !(Function->FunctionFlags & FUNC_Net))
	{
		return FunctionCallspace::Local;
	}

	bool bIsOnServer = false;
	if (Owner.IsValid())
	{
		if (const UNetDriver* NetDriver = Owner->GetNetDriver())
		{
			bIsOnServer = NetDriver->IsServer();
		}
	}

	// get the top most function
	while (Function->GetSuperFunction() != nullptr)
	{
		Function = Function->GetSuperFunction();
	}

	// Multicast RPCs
	if ((Function->FunctionFlags & FUNC_NetMulticast))
	{
		if (bIsOnServer)
		{
			// Server should execute locally and call remotely
			return (FunctionCallspace::Local | FunctionCallspace::Remote);
		}
		else
		{
			return FunctionCallspace::Local;
		}
	}

	// if we are the authority
	if (bIsOnServer)
	{
		if (Function->FunctionFlags & FUNC_NetClient)
		{
			return FunctionCallspace::Remote;
		}
		else
		{
			return FunctionCallspace::Local;
		}

	}
	// if we are not the authority
	else
	{
		if (Function->FunctionFlags & FUNC_NetServer)
		{
			return FunctionCallspace::Remote;
		}
		else
		{
			// don't replicate
			return FunctionCallspace::Local;
		}
	}
}

/** Sends an attribute RPC through the owning actor's net driver. */
bool ULimenAttributeBase::CallRemoteFunction(UFunction* Function, void* Parameters, FOutParmRec* OutParms,
	FFrame* Stack)
{
	// return Super::CallRemoteFunction(Function, Parameters, OutParms, Stack);

	if (!Function || !GetOwner())
	{
		return false;
	}

	if (!Owner.IsValid())
	{
		return false;
	}

	UNetDriver* NetDriver = Owner->GetNetDriver();
	if (!NetDriver)
	{
		return false;
	}

	NetDriver->ProcessRemoteFunction(Owner.Get(), Function, Parameters, OutParms, Stack, this);
	return true;
}

bool ULimenAttributeBase::HasAuthority() const
{
	if (Owner.IsValid()) return Owner->HasAuthority();

	if (GetWorld() && GetWorld()->IsGameWorld() && GetWorld()->GetAuthGameMode() != nullptr) return true;

	return false;
}

void ULimenAttributeBase::Initialize(AActor* InOwner)
{
	check(InOwner != nullptr);
	Owner = InOwner;
	OwnerAbilityComponent = Owner->GetComponentByClass<ULimenAbilityComponent>();
	Initialize();
}

void ULimenAttributeBase::Deinitialize(AActor* InOwner)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RechargeDelayTimer);
	}
	SetTickableTickType(ETickableTickType::Never);
	bIsFrozenByDeactivation = true;
	bIsInitialized = false;
	Owner.Reset();
	OwnerAbilityComponent.Reset();
}

void ULimenAttributeBase::Initialize()
{
	bIsFrozenByDeactivation = false;
	SetCurrentValueAs(InitialValue);
	SetTickableTickType(ETickableTickType::Conditional);
	bIsInitialized = true;
}

bool ULimenAttributeBase::IsInitialized() const
{
	return bIsInitialized;
}

void ULimenAttributeBase::Tick(float DeltaTime)
{
#if WITH_EDITORONLY_DATA
	if (bLogValue)
	{
		const FString Value = FString::SanitizeFloat(CurrentValue, 2);
		LimenLog(this, Value, ELogType::Log, true, GetFName());
	}
#endif

	check(HasAuthority())
	
	if (RechargeRate > UE_SMALL_NUMBER)
	{
		if (!GetWorld()->GetTimerManager().IsTimerActive(RechargeDelayTimer))
		{
			bIsBeingUpdatedByRecharge = true;
			Recharge(DeltaTime);
			bIsBeingUpdatedByRecharge = false;
		}
	}
}

ETickableTickType ULimenAttributeBase::GetTickableTickType() const
{
	return ETickableTickType::Conditional;
}

bool ULimenAttributeBase::IsTickable() const
{
	return !HasAnyFlags(RF_ClassDefaultObject) && bIsInitialized && HasAuthority();
}

TStatId ULimenAttributeBase::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(ULimenAttributeBase, STATGROUP_Tickables);
}

bool ULimenAttributeBase::IsTickableWhenPaused() const
{
	return false;
}

bool ULimenAttributeBase::IsTickableInEditor() const
{
	return false;
}

UWorld* ULimenAttributeBase::GetTickableGameObjectWorld() const
{
	return GetWorld();
}

void ULimenAttributeBase::SetRechargeRate(const float Value)
{
	RechargeRate = Value;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, RechargeRate, this);
}

float ULimenAttributeBase::GetRechargeRate() const
{
	return RechargeRate;
}

void ULimenAttributeBase::SetShouldFreezeWhenValueIsReached(const bool bShouldFreeze)
{
	bShouldFreezeWhenValueIsReached = bShouldFreeze;
}

bool ULimenAttributeBase::ShouldFreezeWhenValueIsReached() const
{
	return bShouldFreezeWhenValueIsReached;
}

void ULimenAttributeBase::SetFreezeRange(const FFloatRange& NewRange)
{
	FreezeRange = NewRange;
}

const FFloatRange& ULimenAttributeBase::GetFreezeRange() const
{
	return FreezeRange;
}

void ULimenAttributeBase::SetInitialValue(const float InInitialValue)
{
	InitialValue = InInitialValue;
}

float ULimenAttributeBase::GetInitialValue() const
{
	return InitialValue;
}
	
#if WITH_EDITORONLY_DATA

void ULimenAttributeBase::SetLogValue(bool bInLogValue)
{
	bLogValue = bInLogValue;
}

bool ULimenAttributeBase::IsLoggingValue() const
{
	return bLogValue;
}

#endif

void ULimenAttributeBase::SetRechargeDelay(const FFloatRange& InRechargeDelay)
{
	RechargeDelay = InRechargeDelay;
}

FFloatRange ULimenAttributeBase::GetRechargeDelay() const
{
	return RechargeDelay;
}

void ULimenAttributeBase::SetValue(const float Value)
{
	if (Value >= MaxValue)
	{
		SetCurrentValueAsMax();
	}
	else if (Value <= MinValue)
	{
		SetCurrentValueAsMin();
	}
	else
	{
		SetCurrentValueAs(Value);
	}
}

void ULimenAttributeBase::SetMaxValue(const float NewMaxValue)
{
	MaxValue = FMath::Max(NewMaxValue, MinValue);
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, MaxValue, this);
	SetValue(CurrentValue);
}

void ULimenAttributeBase::ModifyValueBy(const float Value)
{
	if (const float Test = CurrentValue + Value;
		Test >= MaxValue)
	{
		SetCurrentValueAsMax();
	}
	else if (Test <= MinValue)
	{
		SetCurrentValueAsMin();
	}
	else
	{
		SetCurrentValueAs(Test);
	}
}

float ULimenAttributeBase::SafeModifyValueBy(const float Value)
{
	const float PreviousValue = CurrentValue;
	ModifyValueBy(Value);

	return FMath::Abs(Value - (CurrentValue - PreviousValue));
}

void ULimenAttributeBase::ModifyValuePercentageBy(const float Percent)
{
	if (const float Test = CurrentValue + CurrentValue * Percent;
		Test >= MaxValue)
	{
		SetCurrentValueAsMax();
	}
	else if (Test <= MinValue)
	{
		SetCurrentValueAsMin();
	}
	else
	{
		SetCurrentValueAs(Test);
	}
}

void ULimenAttributeBase::ModifyMaxValueBy(const float Value)
{
	MaxValue = FMath::Max(MaxValue + Value, MinValue);
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, MaxValue, this);
	SetValue(CurrentValue);
}

void ULimenAttributeBase::ModifyMaxValuePercentageBy(const float Percent)
{
	ModifyMaxValueBy(MaxValue * Percent);
}

void ULimenAttributeBase::Empty()
{
	SetCurrentValueAsMin();
}

void ULimenAttributeBase::Full()
{
	SetCurrentValueAsMax();
}

float ULimenAttributeBase::GetMaxValue() const
{
	return MaxValue;
}

float ULimenAttributeBase::GetMinValue() const
{
	return MinValue;
}

float ULimenAttributeBase::GetCurrentValue() const
{
	return CurrentValue;
}

float ULimenAttributeBase::GetCurrentValueAsPercentage() const
{
	if (FMath::IsNearlyZero(MaxValue)) { return 0.f; }
	return CurrentValue * 100 / MaxValue;
}

float ULimenAttributeBase::GetCurrentValueNormalized() const
{
	if (FMath::IsNearlyZero(MaxValue)) { return 0.f; }
	return CurrentValue / MaxValue;
}

bool ULimenAttributeBase::IsEmpty() const
{
	return FMath::IsNearlyEqual(CurrentValue, MinValue);
}

bool ULimenAttributeBase::IsFull() const
{
	return FMath::IsNearlyEqual(CurrentValue, MaxValue);
}

float ULimenAttributeBase::GetValueUntilMax() const
{
	return MaxValue - CurrentValue;
}

bool ULimenAttributeBase::StatsMakeSense() const
{
	return MaxValue > MinValue && CurrentValue >= MinValue && CurrentValue <= MaxValue;
}

void ULimenAttributeBase::SetCurrentValueAsMax()
{
	if (IsFrozen() || IsFull())
	{
		return;
	}
	
	CurrentValue = MaxValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, CurrentValue, this);
	AttributeFull();
	OnAttributeFull.Broadcast(this, CurrentValue);
}

void ULimenAttributeBase::SetCurrentValueAsMin()
{
	if (IsFrozen() || IsEmpty())
	{
		return;
	}
	
	
	CurrentValue = MinValue;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, CurrentValue, this);
	AttributeEmpty();
	OnAttributeEmpty.Broadcast(this, CurrentValue);
}

void ULimenAttributeBase::SetCurrentValueAs(const float Value)
{
	if (IsFrozen() || FMath::IsNearlyEqual(CurrentValue, Value)) { return; }
	
	CurrentValue = Value;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenAttributeBase, CurrentValue, this);
	if (bShouldFreezeWhenValueIsReached && FreezeRange.Contains(CurrentValue)) FreezeAttribute(true);
	AttributeUpdated();
	OnAttributeChanged.Broadcast(this, CurrentValue);
}

ULimenAbilityComponent* ULimenAttributeBase::GetOwnerAbilityComponent() const
{
	return OwnerAbilityComponent.Get();
}

AActor* ULimenAttributeBase::GetOwner() const
{
	return Owner.Get();
}

void ULimenAttributeBase::FreezeAttribute(const bool bShouldFreeze)
{
	bIsFrozen = bShouldFreeze;
}

bool ULimenAttributeBase::IsFrozen() const
{
	return bIsFrozen || bIsFrozenByDeactivation;
}

ULimenAttributeBase& ULimenAttributeBase::operator+=(const float Value)
{
	ModifyValueBy(Value);
	return *this;
}

ULimenAttributeBase& ULimenAttributeBase::operator-=(const float Value)
{
	ModifyValueBy(-Value);
	return *this;
}

bool ULimenAttributeBase::IsBeingUpdatedByRecharge() const
{
	return bIsBeingUpdatedByRecharge;
}

void ULimenAttributeBase::Recharge(const float DeltaTime)
{
	ModifyValueBy(RechargeRate * DeltaTime);
}

void ULimenAttributeBase::AttributeEmpty()
{
}

void ULimenAttributeBase::AttributeFull()
{
}

void ULimenAttributeBase::AttributeUpdated()
{
	if (!bIsBeingUpdatedByRecharge && RechargeDelay.HasLowerBound())
	{
		const float Min = RechargeDelay.GetLowerBoundValue();
		const float Max = RechargeDelay.HasUpperBound() ? RechargeDelay.GetUpperBoundValue() : TNumericLimits<float>::Max();
		const float RandomTime = FMath::RandRange(Min, Max);
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(RechargeDelayTimer, RandomTime, false);
		}
	}
}

void ULimenAttributeBase::OnRep_CurrentValue()
{
	if (CurrentValue <= MinValue)
	{
		AttributeEmpty();
		OnAttributeEmpty.Broadcast(this, CurrentValue);
	}
	else if (CurrentValue >= MaxValue)
	{
		AttributeFull();
		OnAttributeFull.Broadcast(this, CurrentValue);
	}

	AttributeUpdated();
	OnAttributeChanged.Broadcast(this, CurrentValue);
}
