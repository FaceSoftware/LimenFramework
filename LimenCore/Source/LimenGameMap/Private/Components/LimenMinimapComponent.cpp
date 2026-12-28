// Copyright FaceSoftware. All rights reserved.


#include "Components/LimenMinimapComponent.h"

#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"


DEFINE_LOG_CATEGORY_STATIC(LogLimenMinimap, Log, All);


ULimenMinimapComponent::ULimenMinimapComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	MaterialParameter = TEXT("Texture");
	bWantsInitializeComponent = true;
	MiniMapRootOffset = FVector(0.f, 0.f, 500.f);

	SceneCaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("SceneCaptureComponent"));
}

void ULimenMinimapComponent::InitializeComponent()
{
	Super::InitializeComponent();

	UE_LOG(LogLimenMinimap, Display, TEXT("%s: ULimenMinimapComponent is a work in progress and may be broken and/or partially implemented."),
		*GetPathName());

	if (!IsValid(SceneCaptureComponent))
	{
		SceneCaptureComponent = NewObject<USceneCaptureComponent2D>(this);
	}
	OwnerHalfHeight = 0.f;

	if (GetOwner())
	{
		FVector Origin, Extent;
		GetOwner()->GetActorBounds(true, Origin, Extent, false);
		OwnerHalfHeight = Extent.Z;

		if (USceneComponent* Root = GetOwner()->GetRootComponent())
		{
			SceneCaptureComponent->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
			SceneCaptureComponent->SetRelativeLocation(MiniMapRootOffset);
		}
	}
	SceneCaptureComponent->SetRelativeRotation(FVector::DownVector.Rotation());
	SceneCaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
	SceneCaptureComponent->CaptureSource = SCS_BaseColor;
	SceneCaptureComponent->TextureTarget = MiniMapRenderTarget.Get();
	SceneCaptureComponent->ClipPlaneNormal = FVector::DownVector;
	SceneCaptureComponent->bEnableClipPlane = true;
	UpdateClipPlaneBase();
	if (GetOwner() && GetWorld() && !SceneCaptureComponent->IsRegistered())
	{
		SceneCaptureComponent->RegisterComponent();
	}

	RenderTargetMaterialInstance = nullptr;
	if (UMaterialInterface* Material = RenderTargetMaterial.LoadSynchronous())
	{
		auto* Instance = UMaterialInstanceDynamic::Create(Material, this, TEXT("MiniMapMaterial"));
		RenderTargetMaterialInstance = Instance;
		if (Instance)
		{
			Instance->SetTextureParameterValue(MaterialParameter, SceneCaptureComponent->TextureTarget.Get());
		}
	}
}

void ULimenMinimapComponent::UninitializeComponent()
{
	Super::UninitializeComponent();

	RenderTargetMaterialInstance = nullptr;
	if (IsValid(SceneCaptureComponent))
	{
		SceneCaptureComponent->DestroyComponent();
	}
	SceneCaptureComponent = nullptr;
}

void ULimenMinimapComponent::BeginPlay()
{
	Super::BeginPlay();
}

void ULimenMinimapComponent::TickComponent(float DeltaTime, enum ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateClipPlaneBase();
}

UMaterialInstanceDynamic* ULimenMinimapComponent::GetMiniMapMaterial() const
{
	return RenderTargetMaterialInstance;
}

USceneCaptureComponent2D* ULimenMinimapComponent::GetSceneCapture() const
{
	return SceneCaptureComponent;
}

void ULimenMinimapComponent::UpdateClipPlaneBase()
{
	if (GetOwner() && IsValid(SceneCaptureComponent))
	{
		SceneCaptureComponent->ClipPlaneBase = GetOwner()->GetActorLocation()
			+ FVector(0.f, 0.f, MiniMapRootOffset.Z - OwnerHalfHeight);
	}
}
