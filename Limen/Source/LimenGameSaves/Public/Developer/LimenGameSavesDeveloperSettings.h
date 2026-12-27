// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UMG/LimenGenericModalWidget.h"
#include "LimenGameSavesDeveloperSettings.generated.h"

class ULimenSavesHandler;
/** Project-configurable save handlers and failure handling for game saves. */
UCLASS(Config="Limen")
class LIMENGAMESAVES_API ULimenGameSavesDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Handler classes instantiated to gather and restore game save data. */
	UPROPERTY(EditAnywhere, Config)
	TArray<TSoftClassPtr<ULimenSavesHandler>> SaveHandlers;
	/** Modal parameters displayed when loading a game save fails. */
	UPROPERTY(EditAnywhere, Config)
	FModalParams LoadGameFailedModalParams = FModalParams(TEXT("Save Data Corrupted"), TEXT("Something went wrong loading the save data."));
	/** Modal parameters displayed when saving game data fails. */
	UPROPERTY(EditAnywhere, Config)
	FModalParams SaveGameFailedModalParams = FModalParams(TEXT("Save Error"),TEXT("Something went wrong saving game data."));
	/** Testing aid: whether to automatically load game data when a Play-In-Editor session starts. */
	UPROPERTY(EditAnywhere, Config)
	bool bAutoLoadGameOnBeginPlay = false;

	/** Settings container used to register this section. */
	virtual FName GetContainerName() const override;
	/** Settings category used to register this section. */
	virtual FName GetCategoryName() const override;
	/** Settings section identifier. */
	virtual FName GetSectionName() const override;

#if WITH_EDITOR
	/** Display text for this settings section in the editor. */
	virtual FText GetSectionText() const override;
	/** Description shown for this settings section in the editor. */
	virtual FText GetSectionDescription() const override;
#endif
};
