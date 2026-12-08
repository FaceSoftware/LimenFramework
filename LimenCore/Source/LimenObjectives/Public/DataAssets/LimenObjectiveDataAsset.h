// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LimenObjectiveDataAsset.generated.h"

struct FObjectiveData;
/** @brief Defines the editor-authored name and presentation text for an objective. */
UCLASS()
class LIMENOBJECTIVES_API ULimenObjectiveDataAsset : public UDataAsset
{
	GENERATED_BODY()
	
public:
	/** @brief Stable identifier used to associate this asset with an objective. */
	UPROPERTY(EditDefaultsOnly)
	FName UniqueName;
	
	/** @brief Player-facing objective title. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FText Title;

	/** @brief Player-facing description of the objective. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FText Description;
};
