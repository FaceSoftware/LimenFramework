// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenStorageItem.h"
#include "LimenArchive.generated.h"

class UTexture;
class ULimenArchiveComponent;
class ULimenArchiveDisplayWidget;

/**
 * A saved archive entry containing readable text and optional presentation assets.
 */
UCLASS(Abstract)
class LIMENARCHIVES_API ULimenArchive : public ULimenStorageItem
{
	GENERATED_BODY()

public:
	/** Notifies listeners when this archive is marked as read. */
	DECLARE_MULTICAST_DELEGATE(FArchiveDelegate);
	FArchiveDelegate OnArchiveRead;
	
	/** Creates an unread archive entry. */
	ULimenArchive();
	
	/** Returns whether this archive has been read. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	bool HasBeenRead() const;
	/** Marks this archive as read and broadcasts `OnArchiveRead`. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	void SetHasBeenRead();
	
	/** Returns the archive's paragraphs in display order. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	const TArray<FText>& GetParagraphs() const;
	/** Returns all paragraphs joined by blank lines, cached after first access. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	const FText& GetFullText() const;
	/** Loads and returns the optional archive image. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	UTexture* GetImage() const;

	/** Loads and returns the optional widget class used to display this archive. */
	UFUNCTION(BlueprintCallable, Category="Limen|Archives")
	TSubclassOf<ULimenArchiveDisplayWidget> GetDisplayWidgetClass() const;

protected:
	/** Text paragraphs shown for this archive. */
	UPROPERTY(EditAnywhere)
	TArray<FText> Paragraphs;
	/** Optional image displayed with the archive. */
	UPROPERTY(EditAnywhere)
	TSoftObjectPtr<UTexture> ImageTexture;
	/** Optional widget class used to render the archive. */
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<ULimenArchiveDisplayWidget> DisplayWidgetClass;

private:
	/** Whether the player has read this archive; persisted with the save game. */
	UPROPERTY(SaveGame)
	bool bHasBeenRead;

	/** Lazily generated combined paragraph text. */
	mutable TOptional<FText> FullArchiveText;
};
