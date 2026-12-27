// Copyright FaceSoftware. All Rights Reserved.


#include "BTServices/BTService_CompareAttributeValue.h"

#include "Attributes/LimenAttributeBase.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BlueprintLibraries/LimenCoreStatics.h"


UBTService_CompareAttributeValue::UBTService_CompareAttributeValue()
{
	NodeName = TEXT("Compare Attribute Value");
#if WITH_EDITOR
	bCanTickOnSearchStartBeExposed = true;
#endif
	AttributeInstance.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, AttributeInstance), ULimenAttributeBase::StaticClass());
	ComparisonResult.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, ComparisonResult));
}

void UBTService_CompareAttributeValue::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	if (const UBlackboardData* BlackboardData = Asset.GetBlackboardAsset())
	{
		AttributeInstance.ResolveSelectedKey(*BlackboardData);
		ComparisonResult.ResolveSelectedKey(*BlackboardData);
	}
}

void UBTService_CompareAttributeValue::OnSearchStart(FBehaviorTreeSearchData& SearchData)
{
	Super::OnSearchStart(SearchData);
}

void UBTService_CompareAttributeValue::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	if (!AttributeInstance.IsSet()) return;

	UBlackboardComponent* BlackboardComponent = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComponent) return;
	UObject* TempAttribute = BlackboardComponent->GetValueAsObject(AttributeInstance.SelectedKeyName);
	const auto* Attribute = Cast<ULimenAttributeBase>(TempAttribute);
	if (!Attribute) return;

	const float CurrentValue = Attribute->GetCurrentValue();
	const float ComparatorValue = ValueToCompareAgainst.GetValue(BlackboardComponent);

	bool bComparisonValue = false;
	switch (ComparisonOperator)
	{
	case ELimenComparisonOperator::GreaterThan:
		bComparisonValue = CurrentValue > ComparatorValue;
		break;

	case ELimenComparisonOperator::LessThan:
		bComparisonValue = CurrentValue < ComparatorValue;
		break;

	case ELimenComparisonOperator::Equal:
		bComparisonValue = CurrentValue == ComparatorValue;
		break;

	case ELimenComparisonOperator::NotEqual:
		bComparisonValue = CurrentValue != ComparatorValue;
		break;

	case ELimenComparisonOperator::GreaterThanOrEqualTo:
		bComparisonValue = CurrentValue >= ComparatorValue;
		break;

	case ELimenComparisonOperator::LessThanOrEqualTo:
		bComparisonValue = CurrentValue <= ComparatorValue;
		break;
		
	default:
		break;
	}

	BlackboardComponent->SetValueAsBool(ComparisonResult.SelectedKeyName, bComparisonValue);
}
