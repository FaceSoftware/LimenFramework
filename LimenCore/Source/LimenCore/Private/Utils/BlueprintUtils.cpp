// Copyright FaceSoftware. All rights reserved.


#include "Utils/BlueprintUtils.h"


FLimenMaterialParameter& ULimenMaterialParameterHelper::SetValueAsScalar(FLimenMaterialParameter& InParameter,
	const float Value)
{
	InParameter = Value;
	return InParameter;
}

FLimenMaterialParameter& ULimenMaterialParameterHelper::SetValueAsVector(FLimenMaterialParameter& InParameter,
	const FLinearColor Value)
{
	InParameter = Value;
	return InParameter;
}

FLimenMaterialParameter& ULimenMaterialParameterHelper::SetValueAsTexture(FLimenMaterialParameter& InParameter,
	UTexture* Value)
{
	InParameter = Value;
	return InParameter;
}
