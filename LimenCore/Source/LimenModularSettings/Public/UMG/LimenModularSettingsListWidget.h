// Copyright FaceSoftware. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Widgets/LimenWidget.h"
#include "LimenModularSettingsListWidget.generated.h"

namespace ETextJustify
{
	enum Type : int;
}

class ULimenSetting;
class UDEPRECATED_LimenToggleSetting;
class ULimenValueSetting;
class ULimenSelectionSetting;
class ULimenModularSettingsSubsystem;


/**
 * @brief Abstract base class for widgets that represent and interact with ULimenSetting instances.
 * This class manages the lifecycle of binding to a specific setting and provides hooks
 * for responding to various setting events such as updates, applications, and state changes.
 */
UCLASS(Abstract, Blueprintable)
class LIMENMODULARSETTINGS_API ULimenSettingWidget : public ULimenWidget
{
	GENERATED_BODY()

public:
	/** @brief Constructs the base setting widget. */
	explicit ULimenSettingWidget(const FObjectInitializer& ObjectInitializer);
	/** @brief Binds this widget to a setting and subscribes to its change events. */
	virtual void BindSetting(ULimenSetting* InSetting);
	/** @brief Returns the bound setting cast to the requested derived setting type. */
	template<typename T>
	T* GetBoundSetting()
	{
		static_assert(TIsDerivedFrom<T, ULimenSetting>::Value, "T must be derived from ULimenSetting");
		return CastChecked<T>(SettingPtr.Get());
	}

protected:
	/**
	 * @brief The class type of the setting this widget manages. 
	 * @warning This is optional! Required only if not using ULimenSettingsListWidget for automatic binding.
	 */
	UPROPERTY(EditAnywhere, Category="Setting Widget")
	TSubclassOf<ULimenSetting> BoundSettingClass;
	/**
	 * @brief The subsystem class where the setting resides.
	 * @warning This is optional! Required only if not using ULimenSettingsListWidget for automatic binding.
	 */
	UPROPERTY(EditAnywhere, Category="Setting Widget")
	TSubclassOf<ULimenModularSettingsSubsystem> BoundSettingSubsystem;
	
	/** @brief Resolves optional subsystem-based setting binding and notifies the widget after construction. */
	virtual void NativeConstruct() override;
	
	/** @brief Hook called after a setting has been bound. */
	virtual void SettingBound(const ULimenSetting* Setting) { }
	/** @brief Hook called when the bound setting's value changes. */
	virtual void SettingUpdated(const ULimenSetting* Setting) { }
	/** @brief Hook called when the bound setting is applied. */
	virtual void SettingApplied(const ULimenSetting* Setting) { }
	/** @brief Hook called when the bound setting's editable state changes. */
	virtual void SettingEditableStateChanged(const ULimenSetting* Setting) { }
	/** @brief Hook called when the bound setting's possible values change. */
	virtual void SettingPossibleValuesUpdated(const ULimenSetting* Setting) { }
	
private:
	/** @brief Weak reference to the currently bound setting. */
	TWeakObjectPtr<ULimenSetting> SettingPtr;
	/** @brief Subscription handle for value update notifications. */
	FDelegateHandle SettingUpdatedDelegateHandle;
	/** @brief Subscription handle for applied notifications. */
	FDelegateHandle SettingAppliedDelegateHandle;
	/** @brief Subscription handle for editable-state notifications. */
	FDelegateHandle SettingEditableStateChangedDelegateHandle;
	/** @brief Subscription handle for available-value notifications. */
	FDelegateHandle SettingPossibleValuesUpdatedDelegateHandle;
};


/**
 * @brief A specialized widget for managing ULimenValueSetting instances.
 * This class extends ULimenSettingWidget to specifically handle settings that contain
 * discrete or continuous values, providing a type-safe interface for accessing
 * the underlying value setting.
 */
UCLASS(Blueprintable)
class LIMENMODULARSETTINGS_API ULimenValueSettingWidget : public ULimenSettingWidget
{
	GENERATED_BODY()

public:
	/** @brief Binds the base widget to a numeric setting. */
	virtual void BindSetting(ULimenSetting* InSetting) override;
	/** @brief Returns the bound numeric setting. */
	FORCEINLINE ULimenValueSetting* GetValueSetting() const { return BoundSetting.Get(); }
	

protected:

private:
	/** @brief Weak reference to the numeric setting represented by this widget. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))
	TWeakObjectPtr<ULimenValueSetting> BoundSetting;
};


/**
 * @brief A specialized widget for interacting with ULimenSelectionSetting instances.
 * This class provides functionality specifically tailored for settings that involve
 * choosing from a set of predefined values, facilitating the binding and access
 * of selection-based data.
 */
UCLASS(Blueprintable)
class LIMENMODULARSETTINGS_API ULimenSelectionSettingWidget : public ULimenSettingWidget
{
	GENERATED_BODY()

public:
	/** @brief Binds the base widget to a selection setting. */
	virtual void BindSetting(ULimenSetting* InSetting) override;
	/** @brief Returns the bound selection setting. */
	FORCEINLINE ULimenSelectionSetting* GetSelectionSetting() const { return BoundSetting.Get(); }

protected:

private:
	/** @brief Weak reference to the selection setting represented by this widget. */
	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess="true"))
	TWeakObjectPtr<ULimenSelectionSetting> BoundSetting;
};


/**
 * @brief A widget that dynamically generates a list of setting widgets based on a specified modular settings subsystem.
 * This widget automates the creation and binding of setting-specific widgets by looking up a mapping of setting types to widget classes,
 * providing a structured way to display various configuration options in a single UI list.
 */
UCLASS(Blueprintable, BlueprintType)
class LIMENMODULARSETTINGS_API ULimenSettingsListWidget : public UWidget
{
	GENERATED_BODY()

public:
	/** @brief Constructs a settings list with default category and entry alignment. */
	ULimenSettingsListWidget();

protected:
	/** @brief Settings subsystem class providing settings for this list. */
	UPROPERTY(EditAnywhere, Category="Settings Subsystem")
	TSubclassOf<ULimenModularSettingsSubsystem> ModularSettingsSubsystem;
	/** @brief Mapping from setting classes to the entry widget classes used to display them. */
	UPROPERTY(EditAnywhere, Category="Settings Display", meta=(AllowAbstract="true"))
	TMap<TSubclassOf<ULimenSetting>, TSubclassOf<ULimenSettingWidget>> SettingWidgetClasses;
	/** @brief Vertical alignment for setting entry widgets. */
	UPROPERTY(EditAnywhere, Category="Settings")
	TEnumAsByte<EVerticalAlignment> SettingVerticalAlignment;
	/** @brief Horizontal alignment for setting entry widgets. */
	UPROPERTY(EditAnywhere, Category="Settings")
	TEnumAsByte<EHorizontalAlignment> SettingHorizontalAlignment;
	/** @brief Vertical alignment for category headings. */
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<EVerticalAlignment> CategoryVerticalAlignment;
	/** @brief Horizontal alignment for category headings. */
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<EHorizontalAlignment> CategoryHorizontalAlignment;
	/** @brief Tint for category heading text. */
	UPROPERTY(EditAnywhere, Category="Categories")
	FSlateColor CategoryTextColor;
	/** @brief Font for category heading text. */
	UPROPERTY(EditAnywhere, Category="Categories")
	FSlateFontInfo CategoryFont;
	/** @brief Justification for category heading text. */
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<ETextJustify::Type> CategoryTextJustification;
	/** @brief Margin around category heading text. */
	UPROPERTY(EditAnywhere, Category="Categories")
	FMargin CategoryTextMargin;

	/** @brief Builds the scrollable category and setting-entry widget tree. */
	virtual TSharedRef<SWidget> RebuildWidget() override;
	
	/** @brief Returns whether the subsystem and widget-class configuration are usable. */
	virtual bool AreParamsValid() const;
	/** @brief Resolves the configured settings subsystem. */
	virtual void ResolveSubsystem();
	/** @brief Connects navigation among the generated setting entries. */
	virtual void ResolveNavigation();

private:
	/** @brief Weak references to setting entry widgets generated for the list. */
	TArray<TWeakObjectPtr<ULimenSettingWidget>> SettingEntries;
	/** @brief Resolved settings subsystem supplying the entries. */
	TWeakObjectPtr<ULimenModularSettingsSubsystem> Subsystem;

	/** @brief Finds the configured entry widget class for a setting instance. */
	TSubclassOf<ULimenSettingWidget> GetSettingWidget(const ULimenSetting* Setting);
};
