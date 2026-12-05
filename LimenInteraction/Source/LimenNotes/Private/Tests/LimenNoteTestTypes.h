// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Items/LimenNote.h"
#include "LimenNoteTestTypes.generated.h"

UCLASS(Transient)
class ALimenNoteTestActor : public ALimenNote
{
	GENERATED_BODY()

public:
	ALimenNoteTestActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()) : Super(ObjectInitializer)
	{
		NoteText = FText::FromString(TEXT("Headless note text"));
	}
	void SetTestText(const FText& Value) { NoteText = Value; }
};