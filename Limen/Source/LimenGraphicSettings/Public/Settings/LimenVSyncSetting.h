// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenVSyncSetting.generated.h"

/**
 * 
 */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenVSyncSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	ULimenVSyncSetting();

protected:	
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
};
