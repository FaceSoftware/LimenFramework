// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenSetting.h"
#include "LimenSelectionSetting.generated.h"


/**
 * Represents an individual option or entry within a selection-based setting.
 */
USTRUCT(BlueprintType)
struct FSelectionSettingEntry
{
	GENERATED_BODY()
	
	/** Builds a stable identifier from the lower-cased display text. */
	static FName GetDeterministicId(const FString& EntryText)
	{
		return FName(TEXT("setting_entry_") + EntryText.ToLower());
	}
	
	/** Constructs an entry with no identifier or display text. */
	FSelectionSettingEntry() = default;
	/** Constructs an entry with the specified identifier. */
	explicit FSelectionSettingEntry(const FName& InId) : Id(InId) { }
	/** Constructs an entry from strings and derives its identifier from the display text. */
	explicit FSelectionSettingEntry(const FString& EntryText, const FString& DescriptionText = TEXT("")) :
		Id(GetDeterministicId(EntryText)),
		SettingEntryDisplayText(FText::FromString(EntryText)),
		SettingEntryDescriptionText(FText::FromString(DescriptionText))
	{ }
	/** Constructs an entry from localized text and derives its identifier from the display text. */
	explicit FSelectionSettingEntry(const FText& EntryText, const FText& DescriptionText = FText()) :
		Id(GetDeterministicId(EntryText.BuildSourceString())),
		SettingEntryDisplayText(EntryText),
		SettingEntryDescriptionText(DescriptionText)
	{ }

	/**
	 * @brief Unique identifier for the selection setting entry.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName Id;
	/** @brief Localized text used to display this selection entry in the user interface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SettingEntryDisplayText;
	/** @brief Localized description providing additional information about this selection entry. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SettingEntryDescriptionText;
	
	/** Compares entries by identifier. */
	bool operator==(const FSelectionSettingEntry& Other) const
	{
		return Id == Other.Id;
	}
	/** Tests whether the entry has the specified identifier. */
	bool operator==(const FName& InId) const
	{
		return Id == InId;
	}
	
	/** Returns the display text as an FString. */
	FString DisplayTextToString() const
	{
		return SettingEntryDisplayText.ToString();
	}

	/** Returns the localized display text. */
	FText DisplayText() const
	{
		return SettingEntryDisplayText;
	}
};

/**
 * @brief Configuration settings for the Limen selection mechanism.
 * This class encapsulates the parameters and criteria used to govern the selection process within the Limen framework.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenSelectionSetting : public ULimenSetting, public Limen::ModularSettings::TLimenSettingInterface<FSelectionSettingEntry>
{
	GENERATED_BODY()

public:	
	/** Constructs the selection setting with its initial state. */
	ULimenSelectionSetting();
	
	/** Selects an entry by identifier, returning false if the value is rejected. */
	bool SetNewValue(const FName& ValueId); 
	
#pragma region TLimenSettingInterface
	
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Selection Setting")
	/** Sets the selected entry after validating it. */
	virtual bool SetNewValue(const FSelectionSettingEntry& NewValue) override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Selection Setting")
	/** Returns whether the entry is among the available selections. */
	virtual bool IsValueValid(const FSelectionSettingEntry& Test) override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Selection Setting")
	/** Returns all available selection entries. */
	virtual const TArray<FSelectionSettingEntry>& GetSettingValues() const & override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Selection Setting")
	/** Returns the currently selected entry. */
	virtual FSelectionSettingEntry GetCurrentValue() const override final;
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Selection Setting")
	/** Returns the entry whose value was last applied. */
	virtual FSelectionSettingEntry GetAppliedValue() const override final;

#pragma endregion
	
	/** Reapplies the applied selection while keeping the pending selection. */
	virtual void ReapplySetting() override final;
	
#pragma region ILimenSaveObjectInterface
	
	/** @brief Restores and validates the selection after saved data has loaded. */
	virtual void PostDataLoaded() override;
	
#pragma endregion

protected:	
	/**
	 * @brief An array containing the list of valid entry options available for selection.
	 */
	UPROPERTY(EditAnywhere, Category="Selection Setting")
	TArray<FSelectionSettingEntry> PossibleSelections;
	/**
	 * @brief The selection entry that serves as the default value for this setting.
	 */
	UPROPERTY(EditAnywhere, Category="Selection Setting")
	FName DefaultSelectionId;
	
	/** @brief Copies the current selection identifier into the applied state. */
	virtual void StoreAppliedValueFromCurrentValue() override final;
	/** @brief Sets the current selection identifier to the configured default. */
	virtual void SetDefaultValueImplementation() override;
	
private:
	/** @brief Identifier of the selection most recently applied to the system. */
	UPROPERTY(SaveGame)
	FName AppliedSelection;
	/** @brief Identifier of the currently selected entry. */
	FName CurrentSelection;
};


/** @brief Boolean-like setting represented by enabled and disabled selection entries. */
UCLASS()
class LIMENMODULARSETTINGS_API ULimenToggleSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** @brief Initializes the enabled and disabled entries and defaults to enabled. */
	ULimenToggleSetting();
	/** @brief Returns whether the applied selection represents the enabled state. */
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Toggle Setting")
	bool IsEnabled() const;
	/** @brief Selects the enabled or disabled entry as the pending value. */
	UFUNCTION(BlueprintCallable, Category="Limen Modular Settings|Settings|Toggle Setting")
	bool SetNewToggleValue(const bool bNewValue);
	
protected:
	/**
	 * @brief The selection entry that represents the enabled state within the toggle setting.
	 */
	UPROPERTY(EditAnywhere, Category="Toggle Setting", meta=(AllowPrivateAccess=true))
	FSelectionSettingEntry EnabledEntry;
	/**
	 * @brief The selection entry that represents the disabled state within the toggle setting.
	 */
	UPROPERTY(EditAnywhere, Category="Toggle Setting", meta=(AllowPrivateAccess=true))
	FSelectionSettingEntry DisabledEntry;
	
	/** @brief Sets the enabled entry description from localized text. */
	void SetEnabledEntryDescription(const FText& InText);
	/** @brief Sets the enabled entry description from a string. */
	void SetEnabledEntryDescription(const FString& InTextString);
	/** @brief Sets the disabled entry description from localized text. */
	void SetDisabledEntryDescription(const FText& InText);
	/** @brief Sets the disabled entry description from a string. */
	void SetDisabledEntryDescription(const FString& InTextString);
	
	/** @brief Does nothing by default, the toggle is a stored flag that subclasses may act on. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override;
	
	/** @brief Returns the entry corresponding to the supplied enabled state. */
	virtual FSelectionSettingEntry FormatSetting(const bool bEnabled) const;
	/** @brief Converts a selected toggle entry to its enabled state. */
	virtual bool UnFormatSetting(const FSelectionSettingEntry& Selection) const;
	
private:
};
