// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "LimenMinimapComponent.generated.h"


class USpringArmComponent;
class UTextureRenderTarget2D;

/** Captures the owner's surrounding scene into a minimap render target. */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENGAMEMAP_API ULimenMinimapComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Creates the minimap component and its capture defaults. */
	ULimenMinimapComponent();
	/** Creates or prepares minimap resources during component initialization. */
	virtual void InitializeComponent() override;
	/** Releases minimap resources during component teardown. */
	virtual void UninitializeComponent() override;
	/** Completes minimap setup when play begins. */
	virtual void BeginPlay() override;
	/** Updates the minimap capture to follow the owner. */
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Returns the dynamic material displaying the minimap render target. */
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	UMaterialInstanceDynamic* GetMiniMapMaterial() const;
	/** Returns the scene-capture component producing the minimap image. */
	UFUNCTION(BlueprintCallable, Category = "Minimap")
	USceneCaptureComponent2D* GetSceneCapture() const;

protected:
	/** Render target receiving the captured minimap image. */
	UPROPERTY(EditDefaultsOnly, Category = "Minimap")
	TObjectPtr<UTextureRenderTarget2D> MiniMapRenderTarget;
	/** Material asset instantiated to display the minimap render target. */
	UPROPERTY(EditDefaultsOnly, Category = "Minimap")
	TSoftObjectPtr<UMaterialInterface> RenderTargetMaterial;
	/** Texture parameter in the display material assigned the render target. */
	UPROPERTY(EditDefaultsOnly, Category = "Minimap")
	FName MaterialParameter;
	/** Offset from the owner's root used to position the capture. */
	UPROPERTY(EditDefaultsOnly, Category = "Minimap")
	FVector MiniMapRootOffset;

private:
	friend struct FLimenMinimapTestAccess;
	/** Strong reference to the instantiated minimap display material. */
	TStrongObjectPtr<UMaterialInstanceDynamic> RenderTargetMaterialInstance;
	/** Strong reference to the component capturing the minimap scene. */
	TStrongObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent;
	/** Cached vertical half-height of the owner used when positioning capture. */
	float OwnerHalfHeight;
};
