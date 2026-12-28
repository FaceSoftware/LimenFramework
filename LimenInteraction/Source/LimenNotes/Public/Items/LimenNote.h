// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Items/LimenItemBase.h"
#include "LimenNote.generated.h"

class ULimenNoteDataAsset;

/** Interactable item that carries text to be read as a note. */
UCLASS()
class LIMENNOTES_API ALimenNote : public ALimenItemBase
{
	GENERATED_BODY()

public:
	/** Returns the note text configured on the class default object, or empty text for a null class. */
	UFUNCTION(BlueprintCallable, Category="Limen|Interaction|Notes", BlueprintPure)
	static FText GetNoteText(const TSubclassOf<ALimenNote>& Class);

	/** Creates a note without the item image scene-capture subobject. */
	explicit ALimenNote(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

public:
	/** Returns this note instance's text. */
	const FText& GetNoteText() const;
	
protected:
	/** Text displayed when this note is read. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Limen")
	FText NoteText;
	
private:
	
};
