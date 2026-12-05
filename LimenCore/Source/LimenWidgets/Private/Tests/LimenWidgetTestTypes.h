// Copyright Face Software. All Rights Reserved.

#pragma once

#include "GameFramework/Pawn.h"
#include "UMG/LimenNumberPad.h"
#include "Widgets/LimenBaseHudWidget.h"
#include "LimenWidgetTestTypes.generated.h"

UCLASS()
class ULimenTestLifecycleWidget : public ULimenBaseHudWidget
{
	GENERATED_BODY()

public:
	void ConstructForTest() { NativeConstruct(); }
	void DestructForTest() { NativeDestruct(); }
	int32 PawnUpdates = 0;
	int32 HiddenCallbacks = 0;
	TWeakObjectPtr<APawn> LastPawn;

	UFUNCTION()
	void Hidden() { ++HiddenCallbacks; }

protected:
	virtual void PawnBoundUpdated_Implementation(APawn* NewPawn) override
	{
		++PawnUpdates;
		LastPawn = NewPawn;
	}
};

UCLASS()
class ULimenTestNumberPad : public ULimenNumberPad
{
	GENERATED_BODY()

public:
	void PressWithoutSlate()
	{
		ClearScreen();
		NumberPressed(nullptr);
		ClearPressed(nullptr);
		SubmitPressed(nullptr);
	}
	int32 Submissions = 0;
	UFUNCTION()
	void Submitted(bool bCorrect) { ++Submissions; }
};