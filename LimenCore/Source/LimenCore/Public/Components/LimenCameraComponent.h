// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "LimenCameraComponent.generated.h"


/**
 * @brief Tilt curve shapes used to shape the camera's tilt response.
 */
UENUM(BlueprintType)
enum class ETiltFunction : uint8
{
	/** @brief Tilt responds linearly to the input value. */
	Linear,
	/** @brief Tilt eases in with the input value for a softer response. */
	EaseIn,
};

/** @brief Delegate broadcast when a zoom value changes; carries the camera component and the new value. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FZoomDelegate, ULimenCameraComponent*, CameraComponent, float, Value);

/**
 * @brief Player camera component adding tilt, zoom (with FOV conversion), rotation inertia,
 * and dynamic depth-of-field on top of the standard scene camera.
 */
UCLASS()
class LIMENCORE_API ULimenCameraComponent : public UCameraComponent
{
	GENERATED_BODY()

public:
	/** @brief Broadcast when the third-person camera zoom value changes. */
	UPROPERTY(BlueprintAssignable)
	FZoomDelegate OnCameraZoomValueChanged;
	/** @brief Broadcast when the first-person zoom value changes. */
	UPROPERTY(BlueprintAssignable)
	FZoomDelegate OnFirstPersonZoomValueChanged;

	/** @brief Sets default tilt, zoom, inertia, and dynamic DOF configuration values. */
	ULimenCameraComponent();
	/** @brief Caches the owning player controller and original rotation settings on startup. */
	virtual void BeginPlay() override;
	/** @brief Builds the desired view each frame, applying tilt, zoom-driven FOV, and dynamic DOF. */
	virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;

	/** @brief Enables or disables camera tilt at runtime. */
	FORCEINLINE void SetTiltEnabled(const bool bEnabled) { bIsTiltEnabled = bEnabled; }
	/** @brief Enables or disables rotation inertia (smoothed control rotation). */
	FORCEINLINE void SetCameraRotationInertiaEnabled(const bool bEnabled) { bEnableRotationInertia = bEnabled; }
	/** @brief Enables or disables dynamic depth-of-field. */
	FORCEINLINE void SetDynamicDOFEnabled(const bool bEnabled) { bEnableDynamicDOF = bEnabled; }
	/**
	 * @brief Adds to the current third-person camera zoom, clamped to the configured range.
	 * @param Amount Zoom amount to add (may be negative).
	 */
	UFUNCTION(BlueprintCallable)
	virtual void AddCameraZoom(float Amount);
	/**
	 * @brief Sets the third-person camera zoom directly, clamped to the configured range.
	 * @param Amount New zoom value.
	 */
	virtual void SetCameraZoom(float Amount);
	/**
	 * @brief Adds to the current first-person zoom, clamped to the configured range.
	 * @param Amount Zoom amount to add (may be negative).
	 */
	UFUNCTION(BlueprintCallable)
	virtual void AddFirstPersonZoom(float Amount);
	/**
	 * @brief Sets the first-person zoom directly, clamped to the configured range.
	 * @param Amount New zoom value.
	 */
	virtual void SetFirstPersonZoom(float Amount);
	/** @brief Returns the configured third-person zoom range. */
	UFUNCTION(BlueprintCallable)
	FFloatRange GetCameraZoomRange() const;
	/** @brief Returns the current (interpolated) third-person camera zoom value. */
	UFUNCTION(BlueprintCallable)
	float GetCurrentCameraZoom() const;
	/** @brief Returns the current (interpolated) first-person zoom value. */
	UFUNCTION(BlueprintCallable)
	float GetCurrentFirstPersonZoom() const;
	
	/** @brief Converts a third-person zoom value to its equivalent field of view. */
	float CameraZoomToFOV(float InZoom);
	/** @brief Converts a first-person zoom value to its equivalent field of view. */
	float FirstPersonZoomToFOV(float InZoom);
    /** @brief Converts a field of view to the equivalent third-person zoom value. */
    float CameraFOVToZoom(float InFOV);
    /** @brief Converts a field of view to the equivalent first-person zoom value. */
    float FirstPersonFOVToZoom(float InFOV);
	
protected:
	/** @brief Curve shape applied to the tilt response. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt", meta=(EditCondition="bEnableTilt"))
	ETiltFunction TiltFunction;
	/** @brief Maximum camera tilt angle in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt", meta=(ClampMin="0", EditCondition="bEnableTilt"))
	float MaxCameraTilt;
	/** @brief Strength of the tilt response applied to the input value. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt", meta=(ClampMin="0", EditCondition="bEnableTilt"))
	float TiltStrength;
	/** @brief Speed at which the camera tilt recovers toward zero. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt", meta=(ClampMin="0", EditCondition="bEnableTilt"))
	float CameraTiltRecoverSpeed;
	/** @brief Whether to invert the tilt direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt", meta=(EditCondition="bEnableTilt"))
	bool bInvertTilt;
	/** @brief Master switch for camera tilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Tilt")
	bool bEnableTilt;

	/** @brief Master switch for the zoom system. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom")
	bool bEnableZoom;
	/** @brief Allowed range of third-person camera zoom values. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom", meta=(EditCondition="bEnableZoom"))
	FFloatRange CameraZoomRange;
	/** @brief Allowed range of first-person zoom values. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom", meta=(EditCondition="bEnableZoom"))
	FFloatRange FirstPersonZoomRange;
	/** @brief Multiplier applied to raw zoom input before clamping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom", meta=(EditCondition="bEnableZoom"))
	float ZoomMultiplier;
	/** @brief Interpolation speed of the third-person camera zoom toward its target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom", meta=(ClampMin=0), meta=(EditCondition="bEnableZoom"))
	float CameraZoomInterpolationSpeed;
	/** @brief Interpolation speed of the first-person zoom toward its target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zoom", meta=(ClampMin=0), meta=(EditCondition="bEnableZoom"))
	float FirstPersonZoomInterpolationSpeed;

	/** @brief Master switch for rotation inertia (smoothed control rotation). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inertia")
	bool bEnableRotationInertia;
	/** @brief Interpolation speed used when smoothing the camera rotation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Inertia", meta=(ClampMin=0, EditCondition=bEnableRotationInertia))
	float InterpolationSpeed;
	
	/** @brief Master switch for dynamic depth-of-field. */
	UPROPERTY(EditAnywhere, Category="Dynamic DOF")
	bool bEnableDynamicDOF;
	/** @brief Minimum focal distance used by the dynamic DOF effect. */
	UPROPERTY(EditAnywhere, Category="Dynamic DOF", meta=(ClampMin=0))
	float MinFocalDistance;
	/** @brief Maximum focal distance used by the dynamic DOF effect. */
	UPROPERTY(EditAnywhere, Category="Dynamic DOF", meta=(ClampMin=0))
	float MaxFocalDistance;
	/** @brief Interpolation speed of the focal distance toward its target. */
	UPROPERTY(EditAnywhere, Category="Dynamic DOF", meta=(ClampMin=0))
	float InterpSpeed;
	/** @brief Collision channel traced from the viewpoint to find the DOF focus distance. */
	UPROPERTY(EditAnywhere, Category="Dynamic DOF")
	TEnumAsByte<ECollisionChannel> ViewPointTraceChannel;
	
	/** @brief Query parameters used for the viewpoint DOF trace. */
	FCollisionQueryParams TraceQueryParams;
	
	/**
	 * @brief Traces from the camera viewpoint to compute the depth-of-field focus distance.
	 * @return Distance to the traced hit, clamped between MinFocalDistance and MaxFocalDistance.
	 */
	virtual float GetDOFLookAtDistance() const;
	
private:
	/** @brief Control rotation from the previous frame, used to compute rotation deltas for tilt. */
	FRotator CachedControlRotation;
	/** @brief Camera rotation from the previous frame. */
	FRotator CachedCameraRotation;
	
	/** @brief Owning player controller, cached on BeginPlay. */
	TWeakObjectPtr<APlayerController> PlayerController;
	/** @brief Relative rotation of the camera before any tilt was applied. */
	FRotator OriginalRelativeRotation;

	/** @brief Current interpolated tilt angle in degrees. */
	float CurrentTilt;
	/** @brief Runtime override of whether tilt is enabled. */
	bool bIsTiltEnabled;

	/** @brief Whether the pawn used control rotation before this component modified it. */
	bool bOriginalUsePawnControlRotation;
	/** @brief Function pointer selecting the active tilt curve (linear or ease-in). */
	TFunction<float(float)> TiltFunctionPtr;

	/** @brief Base (unzoomed) field of view for the third-person camera. */
	float BaseCameraFOV;
	/** @brief Target field of view the third-person camera interpolates toward. */
	float TargetCameraFOV;
	/** @brief Base (unzoomed) field of view for first person. */
	float BaseFirstPersonFOV;
	/** @brief Target field of view first person interpolates toward. */
	float TargetFirstPersonFOV;
	
	/** @brief Cached depth-of-field focus distance from the previous frame. */
	float CachedDOFDistance;

	/** @brief Binds TiltFunctionPtr to the function matching the current TiltFunction setting. */
	void SetTiltFunctionPtr();

	/**
	 * @brief Computes a linear tilt response.
	 * @param Target Input value driving the tilt (e.g. horizontal input axis).
	 * @return Tilt amount in degrees.
	 */
	float CalculateLinearTilt(const float Target = 0.f);
	/**
	 * @brief Computes an ease-in tilt response for a softer ramp-up.
	 * @param Target Input value driving the tilt (e.g. horizontal input axis).
	 * @return Tilt amount in degrees.
	 */
	float CalculateEaseInTilt(const float Target = 0.f);

	/**
	 * @brief Maps a zoom value to a field of view within the given FOV range.
	 * @param InZoom Zoom value to convert.
	 * @param FOVRange Field of view range corresponding to the zoom range.
	 * @return The equivalent field of view in degrees.
	 */
	float ZoomToFOV(float InZoom, const FFloatRange& FOVRange);
	/**
	 * @brief Maps a field of view to a zoom value within the given zoom range.
	 * @param InFOV Field of view in degrees to convert.
	 * @param FOVRange Field of view range corresponding to the zoom range.
	 * @return The equivalent zoom value.
	 */
	float FOVToZoom(float InFOV, const FFloatRange& FOVRange);
};
