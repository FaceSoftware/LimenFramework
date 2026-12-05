// Copyright © FaceSoftware. All rights reserved.


#include "BTService/BTService_GetActorLocation.h"

#include "BehaviorTree/BlackboardComponent.h"


UBTService_GetActorLocation::UBTService_GetActorLocation()
{
	Target.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, Target), AActor::StaticClass());
	OutLocation.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, OutLocation));
}

void UBTService_GetActorLocation::OnSearchStart(FBehaviorTreeSearchData& SearchData)
{
	Super::OnSearchStart(SearchData);

}

void UBTService_GetActorLocation::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!IsValid(Blackboard) || !IsValid(Blackboard->GetBlackboardAsset())) return;

	FBlackboardKeySelector TargetKey = Target;
	FBlackboardKeySelector LocationKey = OutLocation;
	TargetKey.ResolveSelectedKey(*Blackboard->GetBlackboardAsset());
	LocationKey.ResolveSelectedKey(*Blackboard->GetBlackboardAsset());
	if (!LocationKey.IsSet()) return;

	const AActor* TargetActor = TargetKey.IsSet()
		? Cast<AActor>(Blackboard->GetValueAsObject(TargetKey.SelectedKeyName)) : nullptr;
	if (!IsValid(TargetActor) || TargetActor->GetWorld() != OwnerComp.GetWorld())
	{
		Blackboard->ClearValue(LocationKey.SelectedKeyName);
		return;
	}

	Blackboard->SetValueAsVector(LocationKey.SelectedKeyName, TargetActor->GetActorLocation());
}
