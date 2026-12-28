// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenAttributeBase.h"
#include "LimenStaminaAttribute.generated.h"

/** Stamina meter with a default capacity of 100 and a recharge rate of five per second. */
UCLASS()
class LIMENABILITYSYSTEM_API ULimenStaminaAttribute : public ULimenAttributeBase
{
	GENERATED_BODY()

public:
	/** Creates the default stamina attribute and assigns its development metadata. */
	ULimenStaminaAttribute();
	/** Initializes stamina for the actor that owns it. */
	virtual void Initialize(AActor* InOwner) override;

protected:


private:
};
