// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenKey.generated.h"

UCLASS()
class LIMENDOORS_API ALimenKey : public ALimenItemBase
{
	GENERATED_BODY()

public:
	FName GetKeyword() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limen")
	FName Keyword;

private:
	
	
};
