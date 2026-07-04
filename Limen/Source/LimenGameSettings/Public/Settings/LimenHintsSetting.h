// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Templates/SubclassOf.h"
#include "LimenHintsSetting.generated.h"

class ALimenHintsManager;


/**
 * 
 */
UCLASS()
class LIMENGAMESETTINGS_API ULimenHintsSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	ULimenHintsSetting();

protected:
	UPROPERTY(EditAnywhere, Category="Hints Setting")
	TSubclassOf<ALimenHintsManager> HintsManagerClass;
	
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
