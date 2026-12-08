// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Items/LimenNote.h"
#include "LimenNoteTestTypes.generated.h"

/** Test actor that provides configurable note text for automation tests. */
UCLASS(Transient)
class ALimenNoteTestActor : public ALimenNote
{
	GENERATED_BODY()

public:
	/** Creates a test note with a known default text. */
	ALimenNoteTestActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()) : Super(ObjectInitializer)
	{
		NoteText = FText::FromString(TEXT("Headless note text"));
	}
	/** Replaces this test actor's note text. */
	void SetTestText(const FText& Value) { NoteText = Value; }
};