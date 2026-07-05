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
	
	static FName GetDeterministicId(const FString& EntryText)
	{
		return FName(TEXT("setting_entry_") + EntryText.ToLower());
	}
	
	FSelectionSettingEntry() = default;
	explicit FSelectionSettingEntry(const FName& InId) : Id(InId) { }
	explicit FSelectionSettingEntry(const FString& EntryText, const FString& EntryDescription = TEXT("")) :
		Id(GetDeterministicId(EntryText)),
		SettingEntryDisplayText(FText::FromString(EntryText)),
		SettingEntryDescriptionText(FText::FromString(EntryDescription))
	{ }
	explicit FSelectionSettingEntry(const FText& EntryText, const FText& EntryDescription = FText()) :
		Id(GetDeterministicId(EntryText.ToString())),
		SettingEntryDisplayText(EntryText),
		SettingEntryDescriptionText(EntryDescription)
	{ }

	/**
	 * @brief Unique identifier for the selection setting entry.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame)
	FName Id;
	/**
	 * The localized text used to display this selection entry in the user interface.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SettingEntryDisplayText;
	/**
	 * The localized description text providing additional information about this selection entry.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText SettingEntryDescriptionText;
	
	bool operator==(const FSelectionSettingEntry& Other) const
	{
		return Id == Other.Id;
	}
	bool operator==(const FName& InId) const
	{
		return Id == InId;
	}
	
	FString DisplayTextToString() const
	{
		return SettingEntryDisplayText.ToString();
	}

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
	ULimenSelectionSetting();
	
	bool SetNewValue(const FName& ValueId); 
	
#pragma region TLimenSettingInterface
	
	virtual bool SetNewValue(const FSelectionSettingEntry& NewValue) override final;
	virtual bool IsValueValid(const FSelectionSettingEntry& Test) override final;
	virtual const TArray<FSelectionSettingEntry>& GetSettingValues() const & override final;
	virtual FSelectionSettingEntry GetCurrentValue() const override final;
	virtual FSelectionSettingEntry GetAppliedValue() const override final;

#pragma endregion
	
#pragma region ILimenSaveObjectInterface
	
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
	
	virtual void StoreAppliedValueFromCurrentValue() override final;
	virtual void SetDefaultValueImplementation() override;
	
private:
	UPROPERTY(SaveGame)
	FSelectionSettingEntry AppliedSelection;
	FSelectionSettingEntry CurrentSelection;
};


UCLASS()
class LIMENMODULARSETTINGS_API ULimenToggleSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	ULimenToggleSetting();
	
	bool IsEnabled() const;
	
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
	/**
	 * @brief Determines whether the toggle setting defaults to an enabled state.
	 */
	UPROPERTY(EditAnywhere, Category="Toggle Setting")
	bool bEnabledByDefault;
	
	void SetEnabledEntryDescription(const FText& InText);
	void SetEnabledEntryDescription(const FString& InTextString);
	void SetDisabledEntryDescription(const FText& InText);
	void SetDisabledEntryDescription(const FString& InTextString);
	
	virtual FSelectionSettingEntry FormatSetting(const bool bEnabled) const;
	virtual bool UnFormatSetting(const FSelectionSettingEntry& Selection) const;
	
private:
};
