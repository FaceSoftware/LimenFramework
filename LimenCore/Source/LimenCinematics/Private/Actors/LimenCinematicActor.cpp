// Copyright Face Software. All Rights Reserved.


#include "Actors/LimenCinematicActor.h"

#include "TimerManager.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/LimenBaseHudWidget.h"


const FName ALimenCinematicActor::MainCameraComponentName = TEXT("MainCamera");

ALimenCinematicActor::ALimenCinematicActor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	
	ViewTargetInTransitionParams.BlendExp = 1.f;
	ViewTargetInTransitionParams.BlendFunction = VTBlend_EaseIn;
	ViewTargetInTransitionParams.BlendTime = .0f;
	ViewTargetInTransitionParams.bLockOutgoing = false;
	
	ViewTargetOutTransitionParams.BlendExp = 1.f;
	ViewTargetOutTransitionParams.BlendFunction = VTBlend_EaseIn;
	ViewTargetOutTransitionParams.BlendTime = .0f;
	ViewTargetOutTransitionParams.bLockOutgoing = false;

	bIsCinematicPlaying = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
	
	CameraComponent = CreateOptionalDefaultSubobject<UCameraComponent>(MainCameraComponentName);
	if (CameraComponent != nullptr)
	{
		CameraComponent->SetupAttachment(GetRootComponent());
	}
}

void ALimenCinematicActor::BeginPlay()
{
	Super::BeginPlay();

	if (bOverrideCamerasPostProcessSettings)
	{
		GetComponents<UCameraComponent>(CinematicCameras, false);
		for (UCameraComponent*& Camera : CinematicCameras)
		{
			Camera->PostProcessSettings = CinematicCamerasPostProcessSettings;
			Camera->PostProcessBlendWeight = 1.0f;
		}
	}
}

void ALimenCinematicActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelCinematic();
	Super::EndPlay(EndPlayReason);
}

void ALimenCinematicActor::StartCinematic(APlayerController* InPlayerController)
{
	if (bIsCinematicPlaying || !IsValid(InPlayerController) || !GetWorld()) return;

	CinematicContextPlayerController = InPlayerController;
	OriginalViewTarget = OriginalViewTarget == nullptr ? CinematicContextPlayerController->GetViewTarget()
													   : OriginalViewTarget;

	CinematicContextPlayerController->SetCinematicMode(true, true, true);
	CinematicContextPlayerController->SetViewTarget(this, ViewTargetInTransitionParams);
	
	bIsCinematicPlaying = true;
	
	if (ViewTargetInTransitionParams.BlendTime <= 0.f)
	{
		OnViewTargetSetToSelf_Internal();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(ViewTargetTransitionTimerHandle, this,
										   &ThisClass::OnViewTargetSetToSelf_Internal,
										   ViewTargetInTransitionParams.BlendTime,
										   false);
	}

}

void ALimenCinematicActor::StopCinematic()
{
	if (!bIsCinematicPlaying) return;
	if (!CinematicContextPlayerController.IsValid())
	{
		CancelCinematic();
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(ViewTargetTransitionTimerHandle);
	CinematicContextPlayerController->SetViewTarget(OriginalViewTarget.Get(), ViewTargetOutTransitionParams);


	if (ViewTargetOutTransitionParams.BlendTime <= 0.f)
	{
		OnViewTargetRestored_Internal();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(ViewTargetTransitionTimerHandle, this,
											   &ThisClass::OnViewTargetRestored_Internal,
											   ViewTargetOutTransitionParams.BlendTime,
											   false);
	}
}

void ALimenCinematicActor::CancelCinematic()
{
	if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(ViewTargetTransitionTimerHandle);
	if (!bIsCinematicPlaying) return;
	if (CinematicContextPlayerController.IsValid())
	{
		CinematicContextPlayerController->SetViewTarget(OriginalViewTarget.Get());
	}
	bIsCinematicPlaying = false;
	OnViewTargetRestored();
}

bool ALimenCinematicActor::IsCinematicPlaying() const
{
	return bIsCinematicPlaying;
}

AActor* ALimenCinematicActor::GetOriginalViewTarget() const
{
	return OriginalViewTarget.Get();
}

const FPostProcessSettings& ALimenCinematicActor::GetPostProcessSettings() const
{
	return CinematicCamerasPostProcessSettings;
}

void ALimenCinematicActor::SetPostProcessSettings(const FPostProcessSettings& NewSettings)
{
	CinematicCamerasPostProcessSettings = NewSettings;

	if (bOverrideCamerasPostProcessSettings && HasActorBegunPlay())
	{
		GetComponents<UCameraComponent>(CinematicCameras, false);
		for (UCameraComponent*& Camera : CinematicCameras)
		{
			Camera->PostProcessSettings = CinematicCamerasPostProcessSettings;
			Camera->PostProcessBlendWeight = 1.0f;
		}
	}
}

void ALimenCinematicActor::OnViewTargetSetToSelf()
{
	if (!CinematicContextPlayerController.IsValid()) return;
	if (APawn* Pawn = CinematicContextPlayerController->GetPawn())
	{
		Pawn->DisableInput(CinematicContextPlayerController.Get());
	}
}

void ALimenCinematicActor::OnViewTargetRestored()
{
	if (CinematicContextPlayerController.IsValid())
	{
		if (APawn* Pawn = CinematicContextPlayerController->GetPawn())
		{
			Pawn->EnableInput(CinematicContextPlayerController.Get());
		}
		CinematicContextPlayerController->SetCinematicMode(false, true, true);
	}
	
	OriginalViewTarget.Reset();
	CinematicContextPlayerController.Reset();
}

void ALimenCinematicActor::OnViewTargetSetToSelf_Internal()
{
	GetWorld()->GetTimerManager().ClearTimer(ViewTargetTransitionTimerHandle);
	if (!bIsCinematicPlaying || !CinematicContextPlayerController.IsValid()) return;
	OnViewTargetSetToSelf();
	CinematicStart();
}

void ALimenCinematicActor::OnViewTargetRestored_Internal()
{
	GetWorld()->GetTimerManager().ClearTimer(ViewTargetTransitionTimerHandle);
	bIsCinematicPlaying = false;
	OnViewTargetRestored();
}
