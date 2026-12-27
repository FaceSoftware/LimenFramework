// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "LimenMinimapComponent.generated.h"


class USpringArmComponent;
class UTextureRenderTarget2D;

/**
 * Captures the owner's surrounding scene into a minimap render target.
 * WIP: this class may be broken and/or partially implemented.
 * The capture clip plane requires the project's global clip plane setting (r.AllowGlobalClipPlane).
 */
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
	/** Moves the capture clip plane to its world-space position relative to the owner. */
	void UpdateClipPlaneBase();
	/** Instantiated minimap display material. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RenderTargetMaterialInstance;
	/** Component capturing the minimap scene. */
	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> SceneCaptureComponent;
	/** Cached vertical half-height of the owner used when positioning capture. */
	float OwnerHalfHeight;
};
