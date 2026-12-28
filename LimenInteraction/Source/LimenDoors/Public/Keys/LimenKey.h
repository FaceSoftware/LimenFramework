// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenKey.generated.h"

/** Item carrying the keyword used to operate a matching lock. */
UCLASS()
class LIMENDOORS_API ALimenKey : public ALimenItemBase
{
	GENERATED_BODY()

public:
	/** Returns this key's matching lock keyword. */
	FName GetKeyword() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limen")
	FName Keyword; ///< Keyword compared against a lock's configured keyword.

private:
	
	
};
