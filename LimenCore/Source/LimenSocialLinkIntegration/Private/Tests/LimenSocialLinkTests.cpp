// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Developer/LimenSocialLinkSettings.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenSocialLinkLookupTest, "Limen.Core.SocialLinks.LookupMissingAndEnumeration",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
/** @brief Verifies lookup failure semantics, case-insensitive matching, and enumeration behavior. */
bool FLimenSocialLinkLookupTest::RunTest(const FString& Parameters)
{
	auto* Settings = GetMutableDefault<ULimenSocialLinkSettings>();
	TGuardValue<TArray<FSocialLink>> Restore(Settings->SocialLinks, TArray<FSocialLink>());
	FSocialLink Output;
	Output.Id = TEXT("Sentinel");
	Output.Text = FText::FromString(TEXT("Untouched"));
	Output.Hyperlink = TEXT("https://invalid.example/sentinel");
	Output.Image = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Tests/Sentinel.Sentinel")));
	const FSocialLink Sentinel = Output;
	TestFalse(TEXT("Empty enumeration lookup fails"), Settings->GetSocialLink(TEXT("Missing"), Output));
	TestTrue(TEXT("Empty enumeration"), Settings->GetSocialLinks().IsEmpty());
	FSocialLink First;
	First.Id = TEXT("Community");
	First.Text = FText::FromString(TEXT("Community label"));
	First.Hyperlink = TEXT("https://invalid.example/first");
	First.Image = Sentinel.Image;
	FSocialLink Duplicate = First;
	Duplicate.Hyperlink = TEXT("https://invalid.example/duplicate");
	Settings->SocialLinks = {First, Duplicate};
	TestFalse(TEXT("Missing ID fails"), Settings->GetSocialLink(TEXT("Absent"), Output));
	TestEqual(TEXT("Missing keeps output ID"), Output.Id, Sentinel.Id);
	TestTrue(TEXT("Missing keeps output text"), Output.Text.EqualTo(Sentinel.Text));
	TestEqual(TEXT("Missing keeps output URL"), Output.Hyperlink, Sentinel.Hyperlink);
	TestTrue(TEXT("Missing keeps output image"), Output.Image == Sentinel.Image);
	TestTrue(TEXT("FName matching is case insensitive"), Settings->GetSocialLink(TEXT("community"), Output));
	TestEqual(TEXT("First duplicate wins"), Output.Hyperlink, First.Hyperlink);
	TestTrue(TEXT("Copies text"), Output.Text.EqualTo(First.Text));
	TestTrue(TEXT("Copies image without loading it"), Output.Image == First.Image);
	Output.Hyperlink = TEXT("Changed copy");
	const auto& Links = Settings->GetSocialLinks();
	TestEqual(TEXT("Enumeration preserves duplicates"), Links.Num(), 2);
	TestEqual(TEXT("Copy mutation leaves settings untouched"), Links[0].Hyperlink, First.Hyperlink);
	TestEqual(TEXT("Enumeration preserves order"), Links[1].Hyperlink, Duplicate.Hyperlink);
	TestFalse(TEXT("None does not match configured IDs"), Settings->GetSocialLink(NAME_None, Output));
	return true;
}

#endif