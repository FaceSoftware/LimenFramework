// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Settings/LimenSelectionSetting.h"
#include "Templates/SubclassOf.h"
#include "LimenHintsSetting.generated.h"

class ALimenHintsManager;


/** Toggle setting controlling whether the configured hints manager displays hints. */
UCLASS()
class LIMENGAMESETTINGS_API ULimenHintsSetting : public ULimenToggleSetting
{
	GENERATED_BODY()

public:
	/** Initializes the setting's display metadata and default hints manager class. */
	ULimenHintsSetting();

protected:
	/** Manager class used to locate the hints manager affected by this setting. */
	UPROPERTY(EditAnywhere, Category="Hints Setting")
	TSubclassOf<ALimenHintsManager> HintsManagerClass;
	
	/** Applies the toggle to the active game mode's hints manager. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
};
