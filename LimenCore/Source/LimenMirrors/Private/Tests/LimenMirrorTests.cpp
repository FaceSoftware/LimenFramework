#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Actors/LimenSceneCaptureMirror.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

/** @brief Provides controlled access to mirror components for lifecycle tests. */
struct FLimenMirrorTestAccess
{
	/** @brief Returns the mirror's scene capture component. */
	static USceneCaptureComponent2D* Capture(ALimenSceneCaptureMirror* Mirror) { return Mirror->SceneCapture; }
	/** @brief Returns the mirror's capture pivot. */
	static USceneComponent* Pivot(ALimenSceneCaptureMirror* Mirror) { return Mirror->SceneCapturePivot; }
	/** @brief Returns the mirror surface mesh. */
	static UStaticMeshComponent* Mesh(ALimenSceneCaptureMirror* Mirror) { return Mirror->MirrorMesh; }
	/** @brief Assigns the cached local player controller. */
	static void Controller(ALimenSceneCaptureMirror* Mirror, APlayerController* Controller) { Mirror->LocalPlayerController = Controller; }
};

/** @brief Verifies mirror capture setup and safe behavior across viewport, camera, and actor lifecycle changes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMirrorLifecycleTest, "Limen.Mirrors.Capture.HeadlessAndCameraLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Exercises mirror capture setup and camera/view lifecycle behavior. */
bool FLimenMirrorLifecycleTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	if (!TestNotNull(TEXT("Fixture world"), World)) { return false; }
	if (GEngine) { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
	World->InitializeActorsForPlay(FURL());
	ALimenSceneCaptureMirror* Mirror = World->SpawnActor<ALimenSceneCaptureMirror>();
	USceneCaptureComponent2D* Capture = FLimenMirrorTestAccess::Capture(Mirror);
	Capture->bCaptureEveryFrame = false;
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Mirror);
	Target->SizeX = 64;
	Target->SizeY = 32;
	Capture->TextureTarget = Target;
	Mirror->SetActorLocationAndRotation(FVector(100., 200., 300.), FRotator(0., 40., 0.));
	TestTrue(TEXT("Capture attached to pivot"), Capture->GetAttachParent() == FLimenMirrorTestAccess::Pivot(Mirror));
	TestTrue(TEXT("Pivot attached to mesh"), FLimenMirrorTestAccess::Pivot(Mirror)->GetAttachParent() == FLimenMirrorTestAccess::Mesh(Mirror));
	TestTrue(TEXT("Clip plane enabled"), Capture->bEnableClipPlane);
	Mirror->Tick(0.016f);
	TestTrue(TEXT("Clip normal follows mirror"), Capture->ClipPlaneNormal.Equals(FLimenMirrorTestAccess::Pivot(Mirror)->GetForwardVector()));
	TestTrue(TEXT("Clip base includes offset"), Capture->ClipPlaneBase.Equals(FLimenMirrorTestAccess::Pivot(Mirror)->GetComponentLocation() - Capture->ClipPlaneNormal * 3.));
	TestTrue(TEXT("Target size remains positive without a viewport"), Target->SizeX > 0 && Target->SizeY > 0);
	APlayerController* Controller = World->SpawnActor<APlayerController>();
	APlayerCameraManager* Camera = Controller->PlayerCameraManager;
	FLimenMirrorTestAccess::Controller(Mirror, Controller);
	Controller->PlayerCameraManager = nullptr;
	const FTransform Before = Capture->GetRelativeTransform();
	Mirror->Tick(0.016f);
	TestTrue(TEXT("Missing camera preserves capture transform"), Capture->GetRelativeTransform().Equals(Before));
	Controller->PlayerCameraManager = Camera;
	if (TestNotNull(TEXT("Real player camera manager"), Camera))
	{
		Camera->SetFOV(73.f);
		Mirror->Tick(0.016f);
		TestEqual(TEXT("Camera FOV propagated"), Capture->FOVAngle, Camera->GetFOVAngle());
		FTransform Plane = FLimenMirrorTestAccess::Mesh(Mirror)->GetComponentTransform();
		Plane.SetScale3D(FVector::OneVector);
		FVector Expected = Plane.InverseTransformPosition(Camera->GetCameraLocation());
		Expected.X *= -1.;
		TestTrue(TEXT("Camera position reflected in mirror space"), Capture->GetRelativeLocation().Equals(Expected));
		Mirror->SetActorScale3D(FVector(2., 3., 4.));
		Mirror->Tick(0.016f);
		TestTrue(TEXT("Scaled mirror does not scale the reflected position"),
			Capture->GetComponentLocation().Equals(Plane.TransformPosition(Expected)));
	}
	Controller->Destroy();
	Mirror->Tick(0.016f);
	TestTrue(TEXT("Destroyed controller leaves finite transform"), !Capture->GetComponentTransform().ContainsNaN());
	TWeakObjectPtr<USceneCaptureComponent2D> WeakCapture(Capture);
	Mirror->Destroy();
	TestTrue(TEXT("Destroy releases registered capture"), !WeakCapture.IsValid() || !WeakCapture->IsRegistered());
	World->DestroyWorld(false);
	if (GEngine) { GEngine->DestroyWorldContext(World); }
	return true;
}

#endif