// Copyright FaceSoftware. All Rights Reserved.


#include "Components/LimenPuzzleController.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "Algo/Count.h"
#include "DataAssets/LimenPuzzleDefinition.h"
#include "Components/LimenPuzzleElementComponent.h"
#include "Misc/FileHelper.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Utils/PuzzleHelpers.h"
#include "EngineUtils.h"
#include "TimerManager.h"


/** Initializes the controller as replicated without ticking. */
ULimenPuzzleController::ULimenPuzzleController()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

/** Adds the solved-state property to the component's replication list. */
void ULimenPuzzleController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_WITH_PARAMS_FAST(ThisClass, bSolved, FDoRepLifetimeParams(COND_None, REPNOTIFY_OnChanged, true))
}

/** Captures the configured definition, binds matching elements, and evaluates on authority. */
void ULimenPuzzleController::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority())
	{
		PuzzleDefinitionPtr = TStrongObjectPtr(PuzzleDefinition.Get());
		if (PuzzleDefinitionPtr.IsValid())
		{
			BindElements();
			Recompute();
		}
	}
}

/** Unbinds puzzle elements and clears cached runtime state when play ends. */
void ULimenPuzzleController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (const auto& Element : PuzzleElements)
	{
		if (!Element.IsValid()) continue;
		Element->OnComponentActivated.RemoveDynamic(this, &ThisClass::AnyComponentActivated);
		Element->OnComponentDeactivated.RemoveDynamic(this, &ThisClass::AnyComponentDeactivated);
	}
	PuzzleElements.Reset();
	CachedStateValues.Reset();
	for (auto& Pair : TimerHandles)
	{
		GetWorld()->GetTimerManager().ClearTimer(Pair.Value);
	}
	TimerHandles.Reset();
	TimerStates.Reset();
	bSolved = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ULimenPuzzleController, bSolved, this);
	PuzzleDefinitionPtr.Reset();
	Super::EndPlay(EndPlayReason);
}

/** Recomputes the solution and notifies listeners that an element changed. */
void ULimenPuzzleController::AnyPuzzleElementChanged()
{
	Recompute();
	OnPuzzleElementUpdated.Broadcast(this);
}

/** Finds configured elements in the world and subscribes to their activation events. */
void ULimenPuzzleController::BindElements()
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<ULimenPuzzleElementComponent*> Elements;
		It->GetComponents(Elements);
		for (ULimenPuzzleElementComponent* PuzzleElement : Elements)
		{
			if (!PuzzleDefinitionPtr->PuzzleElementIds.Contains(PuzzleElement->GetElementId())) continue;

			PuzzleElement->OnComponentActivated.AddUniqueDynamic(this, &ThisClass::AnyComponentActivated);
			PuzzleElement->OnComponentDeactivated.AddUniqueDynamic(this, &ThisClass::AnyComponentDeactivated);
			PuzzleElements.Push(TWeakObjectPtr(PuzzleElement));
		}
	}
}

/** Resolves an identifier to an active element or evaluates its graph node. */
bool ULimenPuzzleController::EvalElementOrNode(const FName& Id)
{
	// 1) element?
	for (auto& Element : PuzzleElements)
	{
		if (!Element.IsValid() || Element->GetElementId() != Id) continue;
		return Element->IsActive();
	}

	// 2) node?
	const FPuzzleConditionNode* Node = PuzzleDefinitionPtr->Graph.FindByPredicate(
		[&](const FPuzzleConditionNode& N)
		{
			return N.NodeId == Id;
		});

	if (!Node) return false;

	TArray<bool> Inputs;
	Inputs.Reserve(Node->InputIDs.Num());
	for (const FName& In : Node->InputIDs)
	{
		Inputs.Add(EvalCached(In));
	}

	switch (Node->Operator)
	{
	case EPuzzleOp::And:
		return Algo::AllOf(Inputs, [](bool v){ return v; });

	case EPuzzleOp::Or:
	    return Algo::AnyOf(Inputs, [](bool v){ return v; });

	case EPuzzleOp::Xor:
	    return (Algo::CountIf(Inputs, [](bool v){ return v; }) % 2) == 1;

	case EPuzzleOp::AtLeast:
		return Algo::CountIf(Inputs, [](bool v){ return v; }) >= Node->Threshold;

	case EPuzzleOp::TimerGate:
		return TimerGate(Id, Inputs);

	default:
		return false;
	}
}

/** Returns a cached value or evaluates and caches the requested identifier. */
bool ULimenPuzzleController::EvalCached(const FName& Id)
{
	if (const bool* V = CachedStateValues.Find(Id)) return *V;

	// Mark as in progress so a cycle's back edge reads false instead of recursing.
	CachedStateValues.Add(Id, false);
	const bool V2 = EvalElementOrNode(Id);
	CachedStateValues.Add(Id, V2);
	return V2;
}

/** Clears per-pass memoization and broadcasts when the solved state changes. */
void ULimenPuzzleController::Recompute()
{
	CachedStateValues.Reset();
	if (!PuzzleDefinitionPtr.IsValid()) return;

	if (const bool NewSolved = EvalCached(PuzzleDefinitionPtr->OutputId); NewSolved != bSolved)
	{
		bSolved = NewSolved;
		MARK_PROPERTY_DIRTY_FROM_NAME(ULimenPuzzleController, bSolved, this);
		OnRep_PuzzleState();
	}
}

/** Resets the elapsed, cooldown, and latch state of a timer-gate node, then reevaluates on authority. */
void ULimenPuzzleController::ResetTimerGate(FName NodeId)
{
	if (!GetOwner() || !GetOwner()->HasAuthority()) return;

	if (FTimerGateState* S = TimerStates.Find(NodeId))
	{
		S->TrueStartTime = -1.f;
		S->LastOutputTime = -FLT_MAX;
		S->bLatched = false;
		S->bOutputActive = false;
	}
	ClearGateTimer(NodeId);
	Recompute();
}

/** Computes the fraction of currently bound puzzle elements that are active. */
float ULimenPuzzleController::GetCompletionNormalized() const
{
	if (!PuzzleDefinitionPtr.IsValid()) return 0.f;
	if (PuzzleElements.IsEmpty()) return 0.f;

	int32 TotalPuzzleElements = 0;
	int32 CompletedPuzzleElements = 0;
	for (const auto& Element : PuzzleElements)
	{
		if (!Element.IsValid()) continue;
		TotalPuzzleElements++;
		if (Element->IsActive()) CompletedPuzzleElements++;
	}

	return TotalPuzzleElements > 0
		? static_cast<float>(CompletedPuzzleElements) / static_cast<float>(TotalPuzzleElements)
		: 0.f;
}

/** Broadcasts the newly replicated solved state. */
void ULimenPuzzleController::OnRep_PuzzleState()
{
	OnPuzzleStateChanged.Broadcast(bSolved);
}

/** Evaluates elapsed-time, latch, and cooldown rules for a timer-gate node. */
bool ULimenPuzzleController::TimerGate(const FName& NodeId, const TArray<bool>& Inputs)
{
	const FPuzzleConditionNode* Node = PuzzleDefinitionPtr->Graph.FindByPredicate(
		[&](const FPuzzleConditionNode& N){ return N.NodeId == NodeId; });
	if (!Node) return false;

	const bool bAllTrue = Algo::AllOf(Inputs, [](bool v){ return v; });
	FTimerGateState& S = TimerStates.FindOrAdd(NodeId);
	const float Now = GetWorld()->GetTimeSeconds();

	// LATCH MODE: once fired, stays true until ResetTimerGate(NodeId) is called.
	if (Node->bLatch)
	{
		if (S.bLatched) return true;

		if (bAllTrue)
		{
			if (S.TrueStartTime < 0.f) S.TrueStartTime = Now;
			if (Now - S.TrueStartTime >= Node->Duration)
			{
				S.bLatched = true;
				ClearGateTimer(NodeId);
				return true;
			}
			ScheduleGateTimer(NodeId, Node->Duration - (Now - S.TrueStartTime));
			return false;
		}
		// Lost condition, reset the continuous-true timer
		S.TrueStartTime = -1.f;
		ClearGateTimer(NodeId);
		return false;
	}

	// HOLD MODE: true only while condition has been true for Duration; false otherwise.
	if (bAllTrue)
	{
		if (S.TrueStartTime < 0.f) S.TrueStartTime = Now;

		if (Now - S.TrueStartTime >= Node->Duration)
		{
			// An active output holds for as long as the inputs stay true.
			if (S.bOutputActive) return true;

			// Optional rate limit on the false-to-true transition
			if (Node->Cooldown > 0.f && (Now - S.LastOutputTime) < Node->Cooldown)
			{
				ScheduleGateTimer(NodeId, Node->Cooldown - (Now - S.LastOutputTime));
				return false;
			}

			S.LastOutputTime = Now;
			S.bOutputActive = true;
			ClearGateTimer(NodeId);
			return true;
		}
		ScheduleGateTimer(NodeId, Node->Duration - (Now - S.TrueStartTime));
		return false;
	}

	// Condition went false: clear timer and output false.
	S.TrueStartTime = -1.f;
	S.bOutputActive = false;
	ClearGateTimer(NodeId);
	return false;
}

/** Replaces any pending timer of the node with a one-shot reevaluation. */
void ULimenPuzzleController::ScheduleGateTimer(const FName& NodeId, float Delay)
{
	GetWorld()->GetTimerManager().SetTimer(TimerHandles.FindOrAdd(NodeId), this, &ThisClass::Recompute, Delay, false);
}

/** Cancels the node's pending reevaluation timer, if any. */
void ULimenPuzzleController::ClearGateTimer(const FName& NodeId)
{
	if (FTimerHandle* Handle = TimerHandles.Find(NodeId))
	{
		GetWorld()->GetTimerManager().ClearTimer(*Handle);
	}
}

/** Re-evaluates the graph after a bound component is activated. */
void ULimenPuzzleController::AnyComponentActivated(UActorComponent* Component, bool bReset)
{
	AnyPuzzleElementChanged();
}

/** Re-evaluates the graph after a bound component is deactivated. */
void ULimenPuzzleController::AnyComponentDeactivated(UActorComponent* Component)
{
	AnyPuzzleElementChanged();
}

