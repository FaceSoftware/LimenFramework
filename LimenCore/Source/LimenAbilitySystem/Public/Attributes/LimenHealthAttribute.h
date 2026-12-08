// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenAttributeBase.h"
#include "LimenHealthAttribute.generated.h"

/** Health meter with a default range of zero to 100 and no automatic recharge. */
UCLASS()
class LIMENABILITYSYSTEM_API ULimenHealthAttribute : public ULimenAttributeBase
{
	GENERATED_BODY()

public:
	/** Creates a health attribute initialized to its maximum value. */
	ULimenHealthAttribute();
};
