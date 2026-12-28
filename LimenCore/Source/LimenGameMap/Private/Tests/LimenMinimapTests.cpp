#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Components/LimenMinimapComponent.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/CommandLine.h"
#include "RenderingThread.h"
#include "RHICommandList.h"

struct FLimenMinimapTestAccess
{
	/** @brief Installs the render target and root offset needed by the lifecycle test. */
	static void Configure(ULimenMinimapComponent* Component, UTextureRenderTarget2D* Target)
	{
		Component->MiniMapRenderTarget = Target;
		Component->MiniMapRootOffset = FVector(0., 0., 700.);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMinimapLifecycleTest, "Limen.GameMap.Minimap.CaptureLifecycle",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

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

namespace LimenMinimapRenderTests
{
	/** @brief Owns the world, minimap capture, and render target for rendered checks. */
	struct FFixture
	{
		/** @brief Transient world containing the capture and sample geometry. */
		UWorld* World = nullptr;
		/** @brief Minimap component under test. */
		ULimenMinimapComponent* Component = nullptr;
		/** @brief Render target read by the output and performance tests. */
		UTextureRenderTarget2D* Target = nullptr;
		/** @brief Releases the component, world context, world, and pending render work. */
		~FFixture()
		{
			if (Component) { Component->UninitializeComponent(); }
			if (World)
			{
				if (World->HasBegunPlay()) { World->EndPlay(EEndPlayReason::Quit); }
				World->DestroyWorld(false);
				if (GEngine) { GEngine->DestroyWorldContext(World); }
			}
			FlushRenderingCommands();
		}

		/** @brief Creates a rendered test scene, returning false if setup is unavailable. */
		bool Initialize(FAutomationTestBase& Test)
		{
			if (FParse::Param(FCommandLine::Get(), TEXT("NullRHI")))
			{
				Test.AddError(TEXT("Minimap rendering requires a real RHI; run the Rendered suite with -Render."));
				return false;
			}
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			if (!Test.TestNotNull(TEXT("Rendering world"), World)) { return false; }
			if (GEngine) { GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World); }
			AActor* Owner = World->SpawnActor<AActor>();
			USceneComponent* Root = NewObject<USceneComponent>(Owner);
			Owner->SetRootComponent(Root);
			Root->RegisterComponent();
			Owner->SetActorLocation(FVector(0, 0, 500));
			Component = NewObject<ULimenMinimapComponent>(Owner);
			Target = NewObject<UTextureRenderTarget2D>(Component);
			Target->ClearColor = FLinearColor::Black;
			Target->InitCustomFormat(64, 64, PF_B8G8R8A8, false);
			Target->UpdateResourceImmediate(true);
			FLimenMinimapTestAccess::Configure(Component, Target);
			Component->GetSceneCapture()->bCaptureEveryFrame = false;
			Component->GetSceneCapture()->bCaptureOnMovement = false;
			Component->RegisterComponent();
			if (!Component->HasBeenInitialized()) { Component->InitializeComponent(); }
			USceneCaptureComponent2D* Capture = Component->GetSceneCapture();
			Capture->OrthoWidth = 512;
			Capture->RegisterComponent();
			AActor* Geometry = World->SpawnActor<AActor>();
			UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Geometry);
			Geometry->SetRootComponent(Mesh);
			UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			if (!Test.TestNotNull(TEXT("Engine cube for transient scene geometry"), Cube)) { return false; }
			Mesh->SetStaticMesh(Cube);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->RegisterComponent();
			Geometry->SetActorScale3D(FVector(2));
			World->UpdateWorldComponents(true, false);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->Tick(LEVELTICK_All, 1.f / 60.f);
			FlushRenderingCommands();
			return true;
		}

		/** @brief Captures the scene and verifies that geometry appears in the render target. */
		bool CaptureAndCheck(FAutomationTestBase& Test)
		{
			Component->GetSceneCapture()->CaptureScene();
			FlushRenderingCommands();
			TArray<FColor> Pixels;
			if (!Test.TestTrue(TEXT("Read rendered minimap pixels"), Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels))) { return false; }
			if (!Test.TestEqual(TEXT("Complete render target readback"), Pixels.Num(), 64 * 64)) { return false; }
			const FColor Center = Pixels[32 * 64 + 32];
			const FColor Corner = Pixels[0];
			Test.AddInfo(FString::Printf(TEXT("Minimap capture location=%s direction=%s center=%s corner=%s"),
				*Component->GetSceneCapture()->GetComponentLocation().ToString(),
				*Component->GetSceneCapture()->GetForwardVector().ToString(), *Center.ToString(), *Corner.ToString()));
			Test.TestTrue(TEXT("Geometry contributes base color at the center"), Center.R > 8 || Center.G > 8 || Center.B > 8);
			Test.TestTrue(TEXT("Geometry differs from background"), Center != Corner);
			return true;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMinimapRenderedOutputTest, "LimenIntegration.Rendered.Minimap.Output",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FLimenMinimapRenderedOutputTest::RunTest(const FString& Parameters)
{
	LimenMinimapRenderTests::FFixture Fixture;
	return Fixture.Initialize(*this) && Fixture.CaptureAndCheck(*this);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenMinimapRenderPerformanceTest, "LimenIntegration.RenderPerformance.Minimap.CaptureScaling",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::PerfFilter)

bool FLimenMinimapRenderPerformanceTest::RunTest(const FString& Parameters)
{
	LimenMinimapRenderTests::FFixture Fixture;
	if (!Fixture.Initialize(*this) || !Fixture.CaptureAndCheck(*this)) { return false; }
	for (int32 Resolution : {64, 256, 512})
	{
		Fixture.Target->ResizeTarget(Resolution, Resolution);
		Fixture.Target->UpdateResourceImmediate(true);
		Fixture.Component->GetSceneCapture()->CaptureScene();
		FlushRenderingCommands();
		const FRenderQueryRHIRef StartQuery = RHICreateRenderQuery(RQT_AbsoluteTime);
		const FRenderQueryRHIRef EndQuery = RHICreateRenderQuery(RQT_AbsoluteTime);
		if (!TestTrue(TEXT("GPU timestamps supported"), StartQuery.IsValid() && EndQuery.IsValid())) { return false; }
		constexpr int32 Captures = 8;
		const double Start = FPlatformTime::Seconds();
		ENQUEUE_RENDER_COMMAND(LimenMinimapBeginTiming)([StartQuery](FRHICommandListImmediate& RHICmdList)
		{
			RHICmdList.EndRenderQuery(StartQuery);
		});
		for (int32 Index = 0; Index < Captures; ++Index) { Fixture.Component->GetSceneCapture()->CaptureScene(); }
		uint64 StartMicroseconds = 0, EndMicroseconds = 0;
		bool bQueriesReady = false;
		ENQUEUE_RENDER_COMMAND(LimenMinimapEndTiming)([&](FRHICommandListImmediate& RHICmdList)
		{
			RHICmdList.EndRenderQuery(EndQuery);
			RHICmdList.ImmediateFlush(EImmediateFlushType::FlushRHIThread);
			bQueriesReady = RHIGetRenderQueryResult(StartQuery, StartMicroseconds, true)
				&& RHIGetRenderQueryResult(EndQuery, EndMicroseconds, true);
		});
		FlushRenderingCommands();
		if (!TestTrue(TEXT("GPU timing queries completed in order"), bQueriesReady && EndMicroseconds >= StartMicroseconds)) { return false; }
		AddInfo(FString::Printf(TEXT("Baseline minimap: resolution=%d captures=%d cpu_synchronized_ms=%.3f gpu_batch_ms=%.3f"),
			Resolution, Captures, (FPlatformTime::Seconds() - Start) * 1000., double(EndMicroseconds - StartMicroseconds) / 1000.));
	}
	return true;
}

#endif