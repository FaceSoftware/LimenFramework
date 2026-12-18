// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenWidgetTestTypes.h"
#include "Components/Overlay.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"

/** Verifies visibility transitions and callback cleanup for child widgets. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWidgetVisibilityTest, "Limen.Widgets.ChildVisibilityCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the child visibility callback assertions. */
bool FLimenWidgetVisibilityTest::RunTest(const FString& Parameters)
{
	UOverlay* Parent = NewObject<UOverlay>();
	ULimenTestLifecycleWidget* Widget = NewObject<ULimenTestLifecycleWidget>();
	int32 Hidden = 0;
	int32 Shown = 0;
	int32 VisibilityChanges = 0;
	Widget->OnLimenVisibilityChanged.AddLambda([&](bool) { ++VisibilityChanges; });
	const ESlateVisibility InitialVisibility = Widget->GetVisibility();
	Widget->HideAndRemoveFromParent();
	TestTrue(TEXT("Removing an unattached widget preserves visibility"), Widget->GetVisibility() == InitialVisibility);
	Parent->AddChild(Widget);
	Widget->ConstructForTest();
	TestTrue(TEXT("Visible child is showing without viewport"), Widget->IsShowing());
	TestEqual(TEXT("Attaching an unattached child does not notify a hide"), VisibilityChanges, 0);
	Widget->HideWidget(FLimenWidgetHidden::CreateLambda([&]
	{
		++Hidden;
		TestTrue(TEXT("Hide callback sees hidden state"), Widget->IsHiding());
	}));
	TestTrue(TEXT("Callback overload actually hides without animation"), Widget->IsHiding());
	Widget->ShowWidget(FLimenWidgetShown::CreateLambda([&]
	{
		++Shown;
		TestTrue(TEXT("Show callback sees visible state"), Widget->IsShowing());
	}));
	TestTrue(TEXT("Callback overload actually shows without animation"), Widget->IsShowing());
	TestEqual(TEXT("One hide completion"), Hidden, 1);
	TestEqual(TEXT("One show completion"), Shown, 1);
	TestEqual(TEXT("Both transitions notify"), VisibilityChanges, 2);
	FLimenBlueprintWidgetHidden BlueprintHidden;
	BlueprintHidden.BindDynamic(Widget, &ULimenTestLifecycleWidget::Hidden);
	Widget->HideWidgetWithCallback(BlueprintHidden);
	TestTrue(TEXT("Blueprint callback overload also hides"), Widget->IsHiding());
	TestEqual(TEXT("Blueprint completion runs once"), Widget->HiddenCallbacks, 1);
	Widget->OnLimenAnimationFinished.Broadcast(false);
	TestEqual(TEXT("Completed callbacks are not retained"), Hidden, 1);
	TestEqual(TEXT("Completed Blueprint callback is not retained"), Widget->HiddenCallbacks, 1);
	Widget->DestructForTest();
	TestFalse(TEXT("Destruction removes internal completion binding"), Widget->OnLimenAnimationFinished.IsBoundToObject(Widget));
	TestFalse(TEXT("Destruction removes internal visibility binding"), Widget->OnLimenVisibilityChanged.IsBoundToObject(Widget));
	Widget->OnLimenVisibilityChanged.Clear();
	Parent->ClearChildren();
	return true;
}

/** Verifies unconstructed child widgets can transition and detach safely. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWidgetUnconstructedRemovalTest, "Limen.Widgets.UnconstructedRemoval",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the unconstructed removal assertions. */
bool FLimenWidgetUnconstructedRemovalTest::RunTest(const FString& Parameters)
{
	UOverlay* Parent = NewObject<UOverlay>();
	ULimenTestLifecycleWidget* Widget = NewObject<ULimenTestLifecycleWidget>();
	Parent->AddChild(Widget);
	int32 Completions = 0;
	Widget->HideWidget(FLimenWidgetHidden::CreateLambda([&] { ++Completions; }));
	TestTrue(TEXT("Unconstructed child can hide without Slate"), Widget->IsHiding());
	TestEqual(TEXT("Unconstructed child completes hide"), Completions, 1);
	Widget->ShowWidget(FLimenWidgetShown::CreateLambda([&] { ++Completions; }));
	TestTrue(TEXT("Unconstructed child can show without Slate"), Widget->IsShowing());
	TestEqual(TEXT("Unconstructed child completes show"), Completions, 2);
	Widget->HideAndRemoveFromParent();
	TestNull(TEXT("Unconstructed child is detached synchronously"), Widget->GetParent());
	TestEqual(TEXT("Removal updates panel membership"), Parent->GetChildrenCount(), 0);
	return true;
}

/** Verifies HUD pawn binding follows controller possession and cleans up. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenWidgetPossessionTest, "Limen.Widgets.HudPossessionCleanup",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the controller possession binding assertions. */
bool FLimenWidgetPossessionTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	APlayerController* First = World->SpawnActor<APlayerController>();
	APlayerController* Second = World->SpawnActor<APlayerController>();
	APawn* Pawn = World->SpawnActor<APawn>();
	ULimenTestLifecycleWidget* Widget = NewObject<ULimenTestLifecycleWidget>();
	Widget->BindPlayerController(First);
	First->OnPossessedPawnChanged.Broadcast(nullptr, Pawn);
	TestTrue(TEXT("Possession forwards new pawn"), Widget->LastPawn.Get() == Pawn);
	Widget->BindPlayerController(Second);
	const int32 UpdatesAfterRebind = Widget->PawnUpdates;
	First->OnPossessedPawnChanged.Broadcast(Pawn, nullptr);
	TestEqual(TEXT("Rebinding detaches old controller"), Widget->PawnUpdates, UpdatesAfterRebind);
	Second->OnPossessedPawnChanged.Broadcast(nullptr, Pawn);
	TestEqual(TEXT("New controller delivers one update"), Widget->PawnUpdates, UpdatesAfterRebind + 1);
	Widget->DestructForTest();
	const int32 UpdatesAfterDestruct = Widget->PawnUpdates;
	Second->OnPossessedPawnChanged.Broadcast(Pawn, nullptr);
	TestEqual(TEXT("Destructed HUD receives no possession callbacks"), Widget->PawnUpdates, UpdatesAfterDestruct);
	Widget->BindPlayerController(nullptr);
	TestFalse(TEXT("Explicit unbind clears pawn"), Widget->LastPawn.IsValid());
	World->DestroyWorld(false);
	return true;
}

/** Verifies keypad input is safe before Slate construction and after release. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenNumberPadUnbuiltTest, "Limen.Widgets.NumberPad.UnbuiltInput",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Runs the keypad unbuilt-input assertions. */
bool FLimenNumberPadUnbuiltTest::RunTest(const FString& Parameters)
{
	ULimenTestNumberPad* Pad = NewObject<ULimenTestNumberPad>();
	Pad->OnCodeSubmitted.AddDynamic(Pad, &ULimenTestNumberPad::Submitted);
	Pad->PressWithoutSlate();
	TestEqual(TEXT("Unbuilt keypad does not submit a nonexistent screen"), Pad->Submissions, 0);
	Pad->ReleaseSlateResources(true);
	Pad->PressWithoutSlate();
	TestEqual(TEXT("Released keypad ignores stale input"), Pad->Submissions, 0);
	Pad->OnCodeSubmitted.Clear();
	return true;
}

#endif