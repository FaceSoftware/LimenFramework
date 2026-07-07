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
	explicit ULimenSettingWidget(const FObjectInitializer& ObjectInitializer);
	virtual void BindSetting(ULimenSetting* InSetting);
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
	
	virtual void NativeConstruct() override;
	
	virtual void SettingBound(const ULimenSetting* Setting) { }
	virtual void SettingUpdated(const ULimenSetting* Setting) { }
	virtual void SettingApplied(const ULimenSetting* Setting) { }
	virtual void SettingEditableStateChanged(const ULimenSetting* Setting) { }
	virtual void SettingPossibleValuesUpdated(const ULimenSetting* Setting) { }
	
private:
	TWeakObjectPtr<ULimenSetting> SettingPtr;
	FDelegateHandle SettingUpdatedDelegateHandle;
	FDelegateHandle SettingAppliedDelegateHandle;
	FDelegateHandle SettingEditableStateChangedDelegateHandle;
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
	virtual void BindSetting(ULimenSetting* InSetting) override;
	FORCEINLINE ULimenValueSetting* GetValueSetting() const { return BoundSetting.Get(); }
	

protected:

private:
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
	virtual void BindSetting(ULimenSetting* InSetting) override;
	FORCEINLINE ULimenSelectionSetting* GetSelectionSetting() const { return BoundSetting.Get(); }

protected:

private:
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
	ULimenSettingsListWidget();

protected:
	UPROPERTY(EditAnywhere, Category="Settings Subsystem")
	TSubclassOf<ULimenModularSettingsSubsystem> ModularSettingsSubsystem;
	UPROPERTY(EditAnywhere, Category="Settings Display", meta=(AllowAbstract="true"))
	TMap<TSubclassOf<ULimenSetting>, TSubclassOf<ULimenSettingWidget>> SettingWidgetClasses;
	UPROPERTY(EditAnywhere, Category="Settings")
	TEnumAsByte<EVerticalAlignment> SettingVerticalAlignment;
	UPROPERTY(EditAnywhere, Category="Settings")
	TEnumAsByte<EHorizontalAlignment> SettingHorizontalAlignment;
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<EVerticalAlignment> CategoryVerticalAlignment;
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<EHorizontalAlignment> CategoryHorizontalAlignment;
	UPROPERTY(EditAnywhere, Category="Categories")
	FSlateColor CategoryTextColor;
	UPROPERTY(EditAnywhere, Category="Categories")
	FSlateFontInfo CategoryFont;
	UPROPERTY(EditAnywhere, Category="Categories")
	TEnumAsByte<ETextJustify::Type> CategoryTextJustification;
	UPROPERTY(EditAnywhere, Category="Categories")
	FMargin CategoryTextMargin;

	virtual TSharedRef<SWidget> RebuildWidget() override;
	
	virtual bool AreParamsValid() const;
	virtual void ResolveSubsystem();
	virtual void ResolveNavigation();

private:
	TArray<TWeakObjectPtr<ULimenSettingWidget>> SettingEntries;
	TWeakObjectPtr<ULimenModularSettingsSubsystem> Subsystem;

	TSubclassOf<ULimenSettingWidget> GetSettingWidget(const ULimenSetting* Setting);
};
