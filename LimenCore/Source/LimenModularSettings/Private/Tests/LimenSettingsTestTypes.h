// Copyright Face Software. All Rights Reserved.

#pragma once

#include "Settings/LimenSelectionSetting.h"
#include "Settings/LimenValueSetting.h"
#include "Subsystems/LimenModularSettingsSubsystem.h"
#include "LimenSettingsTestTypes.generated.h"

UCLASS(Transient)
class ULimenTestSelectionSetting : public ULimenSelectionSetting
{
	GENERATED_BODY()

public:
	ULimenTestSelectionSetting()
	{
		PossibleSelections = { FSelectionSettingEntry(FName(TEXT("First"))), FSelectionSettingEntry(FName(TEXT("Second"))) };
		DefaultSelectionId = TEXT("First");
	}
	int32 ApplyCount = 0;

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override { ++ApplyCount; }
};

UCLASS(Transient)
class ULimenTestValueSetting : public ULimenValueSetting
{
	GENERATED_BODY()

public:
	ULimenTestValueSetting()
	{
		ValueRange = { -1.f, 1.f };
		DefaultSettingValue = 0.25f;
		DecimalsDisplayed = 2;
	}
	void SetRangeForTest(const TArray<float>& Range) { ValueRange = Range; }

protected:
	virtual void ApplySettingImplementation(const bool bUserRequest) override { }
};

UCLASS(Transient)
class ULimenTestSettingsSubsystem : public ULimenModularSettingsSubsystem
{
	GENERATED_BODY()

public:
	void RegisterForTest(ULimenSetting* Setting) { AddItem(Setting); }
	virtual bool UseStorageInEditor() const override { return false; }

protected:
	virtual void LoadDefaultSettingsList() override { }
};