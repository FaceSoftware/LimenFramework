// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "LimenVSyncSetting.generated.h"

/** Toggles vertical synchronization. */
UCLASS()
class LIMENGRAPHICSETTINGS_API ULimenVSyncSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	/** Creates the vertical-synchronization setting. */
	ULimenVSyncSetting();

protected:
	/** Applies the current vertical-synchronization state. */
	virtual void ApplySettingImplementation(bool bUserRequest) override;

private:
};
