// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenHintRuntimeTestTypes.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenHintDismissalRuntimeTest, "Limen.Core.Hints.VisibilityAndDismissalEvents",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenHintDismissalRuntimeTest::RunTest(const FString& Parameters)
{
	ULimenHintRuntimeObject* Hint = NewObject<ULimenHintRuntimeObject>();
	ULimenHintRuntimeWidget* Widget = NewObject<ULimenHintRuntimeWidget>();
	FindFProperty<FObjectPropertyBase>(Hint->GetClass(), TEXT("HintWidgetInstance"))->SetObjectPropertyValue_InContainer(Hint, Widget);
	int32 Dismissals = 0;
	Hint->OnHintDismissed.AddLambda([&Dismissals] { ++Dismissals; });
	Hint->Enable();
	Hint->Enable();
	TestEqual(TEXT("Repeated enable shows only once"), Widget->Shows, 1);
	TestEqual(TEXT("Visible hint resolves text once"), Hint->TextRequests, 1);
	Hint->RequestShow();
	TestEqual(TEXT("Already visible show does not resolve text again"), Hint->TextRequests, 1);
	Hint->Disable();
	Hint->Disable();
	TestEqual(TEXT("Disable dismisses once"), Dismissals, 1);
	Hint->RequestHide();
	Hint->RequestHide();
	TestEqual(TEXT("Releasing an already hidden hint emits no extra dismissal"), Dismissals, 1);
	TestNull(TEXT("Permanent dismissal releases widget reference"), Hint->GetHintWidget());
	TestEqual(TEXT("Widget removed only once"), Widget->Removes, 1);
	Hint->OnHintDismissed.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenHintMissingContextRuntimeTest, "Limen.Core.Hints.MissingContextSafety",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLimenHintMissingContextRuntimeTest::RunTest(const FString& Parameters)
{
	ULimenHintRuntimeObject* Hint = NewObject<ULimenHintRuntimeObject>();
	Hint->Initialize();
	Hint->SetHintWidgetClass(ULimenHintRuntimeWidget::StaticClass());
	Hint->Initialize();
	Hint->Enable();
	Hint->RequestHide();
	Hint->Disable();
	TestNull(TEXT("No world/controller creates no widget"), Hint->GetHintWidget());
	TestEqual(TEXT("Missing widget never resolves text"), Hint->TextRequests, 0);
	TestFalse(TEXT("Never displayed hint was never visible"), Hint->HasEverBeenVisible());
	return true;
}

#endif