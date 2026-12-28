// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Actors/LimenSceneCaptureMirror.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"


/** Creates the mirror mesh hierarchy and scene capture component. */
ALimenSceneCaptureMirror::ALimenSceneCaptureMirror()
{
	RenderTargetMaterialParameterName = TEXT("Texture");
	ClipPlaneOffset = -3.f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	MirrorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MirrorMesh"));
	MirrorMesh->SetupAttachment(GetRootComponent());

	SceneCapturePivot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneCapturePivot"));
	SceneCapturePivot->SetupAttachment(MirrorMesh.Get());

	SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCapture"));
	SceneCapture->SetupAttachment(SceneCapturePivot.Get());
	SceneCapture->bEnableClipPlane = true;
}

/** Binds the capture render target to the mirror material when available. */
void ALimenSceneCaptureMirror::BeginPlay()
{
	Super::BeginPlay();

	if (auto* Inst = Cast<UMaterialInstanceDynamic>(MirrorMesh->GetMaterial(0)))
	{
		Inst->SetTextureParameterValue(RenderTargetMaterialParameterName, SceneCapture->TextureTarget.Get());
	}
}

/** Updates capture dimensions, clipping, field of view, and reflected viewer transform. */
void ALimenSceneCaptureMirror::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	FVector2D ViewportSize = FVector2D::ZeroVector;
	if (GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
	}
	if (SceneCapture->TextureTarget && ViewportSize.X > 0. && ViewportSize.Y > 0.)
	{
		CachedViewportSize = ViewportSize;
		SceneCapture->TextureTarget->ResizeTarget(FMath::RoundToInt(ViewportSize.X), FMath::RoundToInt(ViewportSize.Y));
	}

	if (SceneCapture->bEnableClipPlane)
	{
		SceneCapture->ClipPlaneBase = SceneCapturePivot->GetComponentLocation() + SceneCapturePivot->GetForwardVector() * ClipPlaneOffset;
		SceneCapture->ClipPlaneNormal = SceneCapturePivot->GetForwardVector();
	}


	if (!LocalPlayerController.IsValid())
	{
		LocalPlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	}
	if (LocalPlayerController.IsValid() && IsValid(LocalPlayerController->PlayerCameraManager))
	{
		
		if (LocalPlayerController->PlayerCameraManager)
		{
			if (const float CurrentFOV = LocalPlayerController->PlayerCameraManager->GetFOVAngle();
				CurrentFOV != CachedFOV)
			{
				CachedFOV = CurrentFOV;
				SceneCapture->FOVAngle = CachedFOV;
			}
		}

		const FVector EyesLocation = LocalPlayerController->PlayerCameraManager->GetCameraLocation();
		const FRotator EyesRotation = LocalPlayerController->PlayerCameraManager->GetCameraRotation();

		FTransform MirrorRelevantTransform = MirrorMesh->GetComponentTransform();
		MirrorRelevantTransform.SetScale3D(FVector::OneVector);

		const FVector PlayerLocationRelativeToMirror = MirrorRelevantTransform.InverseTransformPosition(EyesLocation);
		FVector SceneCaptureLocation = PlayerLocationRelativeToMirror;
		SceneCaptureLocation.X *= -1;

		const FRotator PlayerRelativeRotationToMirror = MirrorRelevantTransform.InverseTransformRotation(
			EyesRotation.Quaternion()).Rotator();

		FRotator SceneCaptureRotation = PlayerRelativeRotationToMirror.Clamp();
		SceneCaptureRotation.Yaw += 180.f;
		SceneCaptureRotation.Yaw *= -1.f;
		SceneCaptureRotation.Roll *= -1.f;

		SceneCapture->SetWorldLocationAndRotation(MirrorRelevantTransform.TransformPosition(SceneCaptureLocation),
			MirrorRelevantTransform.TransformRotation(SceneCaptureRotation.Quaternion()));
	}
}
