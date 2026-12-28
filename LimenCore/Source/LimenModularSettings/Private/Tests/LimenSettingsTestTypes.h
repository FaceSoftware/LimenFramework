// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenSettingsTestTypes.generated.h"

/** @brief Selection setting test double with two options and an apply counter. */
UCLASS(Transient)
class ULimenTestSelectionSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	/** @brief Initializes the selectable values and default selection. */
	ULimenTestSelectionSetting()
	{
		PossibleSelections = { FSelectionSettingEntry(FName(TEXT("First"))), FSelectionSettingEntry(FName(TEXT("Second"))) };
		DefaultSelectionId = TEXT("First");
	}
	/** @brief Number of setting-application callbacks received. */
	int32 ApplyCount = 0;

protected:
	/** @brief Counts each application without applying external side effects. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override { ++ApplyCount; }
};

/** @brief Numeric setting test double with a finite range and authored default. */
UCLASS(Transient)
class ULimenTestValueSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	/** @brief Configures the numeric range, default value, and displayed precision. */
	ULimenTestValueSetting()
	{
		ValueRange = { -1.f, 1.f };
		DefaultSettingValue = 0.25f;
		DecimalsDisplayed = 2;
	}
	/** @brief Replaces the allowed value range for validation edge-case tests. */
	void SetRangeForTest(const TArray<float>& Range) { ValueRange = Range; }

protected:
	/** @brief Applies no external effect for this test-only setting. */
	virtual void ApplySettingImplementation(const bool bUserRequest) override { }
};

/** @brief Settings subsystem test double exposing registration and disabling storage initialization. */
UCLASS(Transient)
class ULimenTestSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	/** @brief Registers a setting with the subsystem's item registry. */
	void RegisterForTest(ULimenSetting* Setting) { AddItem(Setting); }
	/** @brief Returns false so tests can run without editor storage. */
	virtual bool UseStorageInEditor() const override { return false; }

protected:
	/** @brief Skips loading project-specific settings for the isolated test subsystem. */
	virtual void LoadDefaultSettingsList() override { }
};