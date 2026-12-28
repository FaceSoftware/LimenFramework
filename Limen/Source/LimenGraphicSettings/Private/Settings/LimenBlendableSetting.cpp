// Copyright Face Software. All Rights Reserved.


#include "Settings/LimenBlendableSetting.h"

#include "Subsystems/LimenGraphicalSettingsSubsystem.h"


ULimenBlendableSetting::ULimenBlendableSetting()
{
	DevelopmentName = TEXT("setting_blendable");
	Category = FText::FromString(TEXT("Post Process FX"));
	DisplayName = FText::FromString(TEXT("Blendable Name"));
	Description = FText::FromString(TEXT("Blendable Description."));
	EnabledEntry.SettingEntryDescriptionText = FText::FromString(TEXT("Enables this post process effect."));
	DisabledEntry.SettingEntryDescriptionText = FText::FromString(TEXT("Disables this post process effect."));
}

void ULimenBlendableSetting::SetDefaults()
{
	Super::SetDefaults();
	
	if (auto* Subsystem = GetOwnerSubsystem<ULimenGraphicalSettingsSubsystem>())
	{
		Subsystem->OnPostProcessSettingEvaluate.AddUObject(this, &ThisClass::PostProcessSettingEvaluate);
	}
}

bool ULimenBlendableSetting::ShouldReApplyOnPlayerControllerChange() const
{
	// return Super::ShouldReApplyOnPlayerControllerChange();
	return true;
}

void ULimenBlendableSetting::ApplySettingImplementation(const bool bUserRequest)
{
	// Super::ApplySettingImplementation(bUserRequest);
}

void ULimenBlendableSetting::PostProcessSettingEvaluate(FPostProcessSettings& Settings)
{
#if WITH_EDITOR
	const FWeightedBlendable* ArrayElementPtr = Settings.WeightedBlendables.Array.FindByPredicate(
		[&] (const FWeightedBlendable& Test)
		{
			return Test.Object == BlendableAsset.Get();
		});
	
	/// Post Process Setting evaluation generates a new FPostProcessSettings instance every evaluation.
	/// This is here to make sure that behaviour remains the same, if it does not, this would
	/// silently pollute the Weighted Blendables array with the same blendable and lead to a memory leak.
	check(ArrayElementPtr == nullptr)
	
#endif
	
	Settings.AddBlendable(BlendableAsset.Get(), (GetAppliedValue() == EnabledEntry) ? 1.f : 0.f);
}
