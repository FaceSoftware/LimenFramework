// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ComboBox.h"
#include "LimenComboBoxSettingEntry.generated.h"

struct FSelectionSettingEntry;


/** @brief UMG combo box that displays and selects structured setting entries. */
UCLASS()
class LIMENMODULARSETTINGS_API ULimenComboBoxSettingEntry : public UWidget
{
	GENERATED_BODY()
	
	/** @brief Broadcast when the selected option changes. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSelectionChangedEvent, const FSelectionSettingEntry&, SelectedItem, ESelectInfo::Type, SelectionType);
	/** @brief Broadcast when the option list is opened. */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnOpeningEvent);
	
	/** @brief Generates a custom widget for a selection setting entry. */
	DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(UWidget*, FGenerateWidgetForSettingEntry, FSelectionSettingEntry, Item);
	
public:
	/** @brief Initializes the combo box styles and default behavior. */
	explicit ULimenComboBoxSettingEntry(const FObjectInitializer& ObjectInitializer = FObjectInitializer());
	
private:
	/** @brief Options populated into the combo box after initialization. */
	UPROPERTY(EditAnywhere, Category=Content)
	TArray<FSelectionSettingEntry> DefaultOptions;

	/** @brief Identifier of the option selected by default. */
	UPROPERTY(EditAnywhere, FieldNotify, Category=Content)
	FName SelectedOptionId;

public:
	/** @brief Combo box style used to render the control. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category=Style, meta=( DisplayName="Style" ))
	FComboBoxStyle WidgetStyle;

	UE_DEPRECATED(5.2, "Direct access to ItemStyle is deprecated. Please use the getter or setter.")
	/** @brief Style applied to each option row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category=Style)
	FTableRowStyle ItemStyle;
	
	UE_DEPRECATED(5.2, "Direct access to ScrollBarStyle is deprecated. Please use the getter. Note that this property is only set at construction and is not modifiable at runtime.")
	/** @brief Style applied to the option-list scrollbar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category="Style")
    FScrollBarStyle ScrollBarStyle;

	UE_DEPRECATED(5.2, "Direct access to ContentPadding is deprecated. Please use the getter or setter.")
	/** @brief Padding around the selected combo box content. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category=Content)
	FMargin ContentPadding;
	
	/** @brief Maximum height of the opened option list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter, Setter, Category=Content, AdvancedDisplay)
	float MaxListHeight;

	UE_DEPRECATED(5.2, "Direct access to HasDownArrow is deprecated. Please use the getter or setter.")
	/**
	 * When false, the down arrow is not generated and it is up to the API consumer
	 * to make their own visual hint that this is a drop down.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter = "IsHasDownArrow", Setter = "SetHasDownArrow", Category = Content, AdvancedDisplay)
	bool HasDownArrow;

	UE_DEPRECATED(5.2, "Direct access to EnableGamepadNavigationMode is deprecated. Please use the getter or setter.")
	/**
	* When false, directional keys will change the selection. When true, ComboBox 
	* must be activated and will only capture arrow input while activated.
	*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Getter = "IsEnableGamepadNavigationMode", Setter = "SetEnableGamepadNavigationMode", Category = Content, AdvancedDisplay)
	bool EnableGamepadNavigationMode;

	UE_DEPRECATED(5.2, "Direct access to Font is deprecated. Please use the getter. Note that this property is only set at construction and is not modifiable at runtime.")
	/**
	 * The default font to use in the combobox, only applies if you're not implementing OnGenerateWidgetEvent
	 * to factory each new entry.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category=Style)
	FSlateFontInfo Font;

	UE_DEPRECATED(5.2, "Direct access to ForegroundColor is deprecated. Please use the getter. Note that this property is only set at construction and is not modifiable at runtime.")
	/** @brief Foreground color propagated through the widget hierarchy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter, Category=Style, meta=(DesignerRebuild))
	FSlateColor ForegroundColor;

	UE_DEPRECATED(5.2, "Direct access to bIsFocusable is deprecated. Please use the getter. Note that this property is only set at construction and is not modifiable at runtime.")
	/** @brief Whether the combo box can receive keyboard focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Getter= "IsFocusable", Category=Interaction)
	bool bIsFocusable;

public: // Events

	/** @brief Generates the widget used to display an option. */
	UPROPERTY(EditAnywhere, Category=Events, meta=( IsBindableEvent="True" ))
	FGenerateWidgetForSettingEntry OnGenerateEntryWidgetEvent;

	/** @brief Broadcast when a new option is selected. */
	UPROPERTY(BlueprintAssignable, Category=Events)
	FOnSelectionChangedEvent OnSelectionChanged;

	/** @brief Broadcast when the option list is opening. */
	UPROPERTY(BlueprintAssignable, Category=Events)
	FOnOpeningEvent OnOpening;

public:

	/** @brief Adds an option to the combo box. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	void AddOption(const FSelectionSettingEntry& Option);

	/** @brief Removes the option with the specified identifier. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	bool RemoveOption(const FName& OptionId);

	/** @brief Finds the index of the option with the specified identifier, or -1 if absent. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	int32 FindOptionIndex(const FName& OptionId) const;

	/** @brief Returns the option at the specified index. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	FSelectionSettingEntry GetOptionAtIndex(int32 Index) const;

	/** @brief Removes all options from the combo box. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	void ClearOptions();

	/** @brief Clears the current selection. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	void ClearSelection();

	/** @brief Rebuilds the displayed option list from the current options. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	void RefreshOptions();

	/** @brief Selects the option identified by OptionId. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	void SetSelectedOption(const FName& OptionId);

	/** @brief Selects the option at the specified index. */
	UFUNCTION(BlueprintCallable, Category = "ComboBox")
	void SetSelectedIndex(const int32 Index);

	/** @brief Returns the currently selected option. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	FSelectionSettingEntry GetSelectedOption() const;

	/** @brief Returns the index of the selected option, or an invalid index when none is selected. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	int32 GetSelectedIndex() const;

	/** @brief Returns the number of available options. */
	UFUNCTION(BlueprintCallable, Category="ComboBox")
	int32 GetOptionCount() const;
	
	/** @brief Returns whether the option list is currently open. */
	UFUNCTION(BlueprintCallable, Category="ComboBox", Meta = (ReturnDisplayName = "bOpen"))
	bool IsOpen() const;

	//~ Begin UVisual Interface
	/** @brief Releases Slate resources owned by this widget. */
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	//~ End UVisual Interface

	/** @brief Sets the padding around selected content. */
	void SetContentPadding(FMargin InPadding);

	/** @brief Returns the padding around selected content. */
	FMargin GetContentPadding() const;

	/** @brief Returns whether gamepad activation is required for directional navigation. */
	bool IsEnableGamepadNavigationMode() const;

	/** @brief Sets whether gamepad activation is required for directional navigation. */
	void SetEnableGamepadNavigationMode(bool InEnableGamepadNavigationMode);

	/** @brief Returns whether the drop-down arrow is shown. */
	bool IsHasDownArrow() const;

	/** @brief Sets whether the drop-down arrow is shown. */
	void SetHasDownArrow(bool InHasDownArrow);

	/** @brief Returns the maximum height of the opened option list. */
	float GetMaxListHeight() const;

	/** @brief Sets the maximum height of the opened option list. */
	void SetMaxListHeight(float InMaxHeight);

	/** @brief Returns the default font used when no custom option widget is generated. */
	const FSlateFontInfo& GetFont() const;

	/** @brief Returns the combo box style. */
	const FComboBoxStyle& GetWidgetStyle() const;

	/** @brief Sets the combo box style. */
	void SetWidgetStyle(const FComboBoxStyle& InWidgetStyle);

	/** @brief Returns the option row style. */
	const FTableRowStyle& GetItemStyle() const;

	/** @brief Sets the option row style. */
	void SetItemStyle(const FTableRowStyle& InItemStyle);

	/** @brief Returns the scrollbar style. */
	const FScrollBarStyle& GetScrollBarStyle() const;

	/** @brief Returns whether the control supports keyboard focus. */
	bool IsFocusable() const;

	/** @brief Returns the foreground color applied to the combo box hierarchy. */
	FSlateColor GetForegroundColor() const;

	//~ Begin UObject Interface
	/** @brief Initializes the option list after object properties are constructed. */
	virtual void PostInitProperties() override;
	/** @brief Serializes this widget and registers the editor custom version. */
	virtual void Serialize(FArchive& Ar) override;
	/** @brief Restores legacy combo box defaults and initializes configured options. */
	virtual void PostLoad() override;
	//~ End UObject Interface

#if WITH_EDITOR
	/** @brief Returns the editor palette category for this widget. */
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	/** @brief Refreshes the selected content widget for the supplied option. */
	void UpdateOrGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item);

	/** @brief Generates an option widget when Slate requests one. */
	virtual TSharedRef<SWidget> HandleGenerateWidget(TSharedPtr<FSelectionSettingEntry> Item) const;

	/** @brief Handles a selection change reported by the Slate combo box. */
	virtual void HandleSelectionChanged(TSharedPtr<FSelectionSettingEntry> Item, ESelectInfo::Type SelectionType);

	/** @brief Handles the Slate combo box opening event. */
	virtual void HandleOpening();

	//~ Begin UWidget Interface
	/** @brief Builds the Slate combo box and binds its selection events. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	//~ End UWidget Interface

	/** @brief Initializes the scrollbar style before constructing the Slate widget. */
	void InitScrollBarStyle(const FScrollBarStyle& InScrollBarStyle);

	/** @brief Initializes the default font before constructing the Slate widget. */
	void InitFont(const FSlateFontInfo& InFont);

	/** @brief Initializes keyboard focus support before constructing the Slate widget. */
	void InitIsFocusable(bool InIsFocusable);

	/** @brief Initializes the foreground color before constructing the Slate widget. */
	void InitForegroundColor(const FSlateColor& InForegroundColor);

protected:
	/** @brief Option objects bound to the Slate combo box. */
	TArray< TSharedPtr<FSelectionSettingEntry> > Options;

	/** @brief Shared reference to the underlying Slate combo box. */
	TSharedPtr< SComboBox< TSharedPtr<FSelectionSettingEntry> > > MyComboBox;

	/** @brief Shared reference to the container showing the selected option content. */
	TSharedPtr< SBox > ComboBoxContent;

	/** @brief Weak reference to the default text widget when no custom generator is bound. */
	TWeakPtr<STextBlock> DefaultComboBoxContent;

	/** @brief Shared reference to the currently selected option. */
	TSharedPtr<FSelectionSettingEntry> CurrentOptionPtr;
};
