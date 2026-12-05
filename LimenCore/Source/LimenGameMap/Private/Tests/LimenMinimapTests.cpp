#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/LimenMinimapComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

struct FLimenMinimapTestAccess
{
	static void Configure(ULimenMinimapComponent* Component, UTextureRenderTarget2D* Target)
	{
		Component->MiniMapRenderTarget = Target;
		Component->MiniMapRootOffset = FVector(0., 0., 700.);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMinimapLifecycleTest, "Limen.GameMap.Minimap.CaptureLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenMinimapLifecycleTest::RunTest(const FString& Parameters)
{
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	if (!TestNotNull(TEXT("Fixture world"), World)) { return false; }
	if (GEngine) { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
	AActor* Owner = World->SpawnActor<AActor>();
	USceneComponent* Root = NewObject<USceneComponent>(Owner);
	Owner->SetRootComponent(Root);
	Root->RegisterComponent();
	ULimenMinimapComponent* Component = NewObject<ULimenMinimapComponent>(Owner);
	UTextureRenderTarget2D* Target = NewObject<UTextureRenderTarget2D>(Component);
	FLimenMinimapTestAccess::Configure(Component, Target);
	Component->GetSceneCapture()->bCaptureEveryFrame = false;
	Component->GetSceneCapture()->bCaptureOnMovement = false;
	Component->RegisterComponent();
	if (!Component->HasBeenInitialized()) { Component->InitializeComponent(); }
	USceneCaptureComponent2D* Capture = Component->GetSceneCapture();
	if (TestNotNull(TEXT("Capture initialized"), Capture))
	{
		TestTrue(TEXT("Configured target assigned"), Capture->TextureTarget == Target);
		TestTrue(TEXT("Capture attached to owner root"), Capture->GetAttachParent() == Root);
		TestTrue(TEXT("Orthographic projection"), Capture->ProjectionType == ECameraProjectionMode::Orthographic);
		TestTrue(TEXT("Base color capture"), Capture->CaptureSource == SCS_BaseColor);
		TestTrue(TEXT("Capture faces down"), Capture->GetForwardVector().Equals(FVector::DownVector));
		TestTrue(TEXT("Clip normal faces down"), Capture->ClipPlaneNormal.Equals(FVector::DownVector));
		TestEqual(TEXT("Clip offset configured"), Capture->ClipPlaneBase.Z, 700.);
	}
	TestNull(TEXT("No material configured"), Component->GetMiniMapMaterial());
	Component->UninitializeComponent();
	TestNull(TEXT("Capture released"), Component->GetSceneCapture());
	TestEqual(TEXT("Capture detached on teardown"), Root->GetAttachChildren().Num(), 0);
	Component->InitializeComponent();
	if (TestNotNull(TEXT("Capture recreated on reinitialize"), Component->GetSceneCapture()))
	{
		TestTrue(TEXT("Reinitialized target retained"), Component->GetSceneCapture()->TextureTarget == Target);
		TestTrue(TEXT("Reinitialized attachment"), Component->GetSceneCapture()->GetAttachParent() == Root);
	}
	Component->UninitializeComponent();
	World->DestroyWorld(false);
	if (GEngine) { GEngine->DestroyWorldContext(World); }
	return true;
}

#endif