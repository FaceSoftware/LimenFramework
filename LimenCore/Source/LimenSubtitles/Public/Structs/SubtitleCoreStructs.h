// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SubtitleCoreStructs.generated.h"

/** A timed subtitle cue and its speaker presentation data. */
USTRUCT(BlueprintType)
struct FLimenDialogueCue : public FTableRowBase
{
	GENERATED_BODY()

public:
	/** Creates a cue with default field values. */
	FLimenDialogueCue() = default;

	/** Time in seconds when this cue begins. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StartTime = 0.f;
	/** Time in seconds when this cue ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EndTime = 0.f;
	/** Name shown for the cue's speaker. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SpeakerDisplayName = FText::FromString("Speaker");
	/** Color used to render the speaker name. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FColor SpeakerTextColor = FColor::Cyan;
	/** Text displayed for this cue. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SubtitleText = FText::FromString("SubtitleText");
	/** Color used to render the subtitle text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FColor SubtitleTextColor = FColor::White;
	/** Identifier of the speaker associated with this cue. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName SpeakerID;
};
