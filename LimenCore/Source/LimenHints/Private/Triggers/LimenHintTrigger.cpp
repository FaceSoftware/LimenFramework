// Copyright © FaceSoftware. All rights reserved.


#include "Triggers/LimenHintTrigger.h"

#include "Objects/LimenHint.h"
#include "UMG/LimenHintWidget.h"


void ALimenHintTrigger::BeginPlay()
{
	Super::BeginPlay();

	UClass* LoadedClass = HintClass.LoadSynchronous();
	if (!LoadedClass || LoadedClass->HasAnyClassFlags(CLASS_Abstract))
	{
		UE_LOG(LogTemp, Warning, TEXT("Hint trigger '%s' has no loadable, non-abstract HintClass."), *GetName());
		return;
	}

	HintInstance = TStrongObjectPtr(NewObject<ULimenHint>(this, LoadedClass));
	if (HintInstance.IsValid())
	{
		HintInstance->SetHintWidgetClass(HintWidgetClass.LoadSynchronous());
		HintInstance->Initialize();
	}
}

void ALimenHintTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (HintInstance.IsValid())
	{
		HintInstance->ReleaseWidget();
	}
	HintInstance.Reset();
}

void ALimenHintTrigger::ComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                              UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Super::ComponentBeginOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	if (const APawn* Pawn = Cast<APawn>(OtherActor); !Pawn || !Pawn->IsPlayerControlled() || !Pawn->IsLocallyControlled()) { return; }

	if (HintInstance.IsValid())
	{
		HintInstance->Enable();
	}
}
