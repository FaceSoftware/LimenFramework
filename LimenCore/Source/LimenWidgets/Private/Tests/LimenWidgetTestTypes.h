// Copyright Face Software. All Rights Reserved.

#pragma once

#include "GameFramework/Pawn.h"
#include "UMG/LimenNumberPad.h"
#include "Widgets/LimenBaseHudWidget.h"
#include "LimenWidgetTestTypes.generated.h"

/** HUD widget fixture exposing lifecycle hooks and pawn-binding observations. */
UCLASS()
class ULimenTestLifecycleWidget : public ULimenBaseHudWidget
{
	GENERATED_BODY()

public:
	/** Invokes the widget construction hook in a test. */
	void ConstructForTest() { NativeConstruct(); }
	/** Invokes the widget destruction hook in a test. */
	void DestructForTest() { NativeDestruct(); }
	/** Number of pawn-binding updates observed by this fixture. */
	int32 PawnUpdates = 0;
	/** Number of hidden callbacks observed by this fixture. */
	int32 HiddenCallbacks = 0;
	/** Most recently observed pawn. */
	TWeakObjectPtr<APawn> LastPawn;

	/** Records hidden-callback invocation. */
	UFUNCTION()
	void Hidden() { ++HiddenCallbacks; }

protected:
	/** Records the pawn passed to the HUD binding notification. */
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override
	{
		++PawnUpdates;
		LastPawn = NewPawn;
	}
};

/** Number-pad fixture exposing input handlers without constructing Slate. */
UCLASS()
class ULimenTestNumberPad : public ULimenNumberPad
{
	GENERATED_BODY()

public:
	/** Exercises keypad input handlers while no Slate screen exists. */
	void PressWithoutSlate()
	{
		ClearScreen();
		NumberPressed(nullptr);
		ClearPressed(nullptr);
		SubmitPressed(nullptr);
	}
	/** Number of submitted-code delegate calls observed. */
	int32 Submissions = 0;
	/** Records code-submission delegate invocation. */
	UFUNCTION()
	void Submitted(bool bCorrect) { ++Submissions; }
};