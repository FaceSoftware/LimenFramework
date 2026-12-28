// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "LimenPlayerControllerBase.generated.h"


class UDEPRECATED_LimenMouseSensitivityComponent;
class ALimenBaseHUD;
class ULimenMenuWidget;
class ULimenNotificationComponent;
class UInputAction;
class UInputMappingContext;
class ULimenBaseHudWidget;
class ULimenGameMenuWidget;
class FLimenNotification;
struct FNotificationParams;
struct FInputActionInstance;

/** Identifies the source or context of a pause request. */
UENUM()
enum class EPauseReason : uint8
{
	Undefined, ///< No specific pause reason was supplied.
	PauseMenu, ///< Pause originated from the pause menu.
	GameMenu, ///< Pause originated from a game menu.
	Notification, ///< Pause originated from a notification.
	Other, ///< Pause originated from another source.
};

/** Identifies the input routing mode currently selected for the player controller. */
enum class ELimenInputMode : uint8
{
	Undefined, ///< No Limen input mode has been selected.
	Game, ///< Game input is active.
	UI, ///< UI input is active alongside game input.
	UIOnly, ///< Input is routed only to UI.
};


/** Base player controller that coordinates Limen HUD widgets, input modes, and pause requests. */
UCLASS(Blueprintable)
class LIMENGAMEFRAMEWORK_API ALimenPlayerControllerBase : public APlayerController
{
	GENERATED_BODY()
	
	friend FLimenNotification;

public:
	/** Notifies listeners that this controller requested unpausing. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FLimenPlayerControllerDelegate, ALimenPlayerControllerBase*);
	/** Notifies listeners that this controller requested pausing for a reason. */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FPauseRequestDelegate, ALimenPlayerControllerBase*, const EPauseReason);
	
	/** Broadcast when an unpause is requested. */
	FLimenPlayerControllerDelegate OnUnPauseRequested;
	/** Broadcast when a pause is requested. */
	FPauseRequestDelegate OnPauseRequested;

	/** Finds a Limen player controller in the caller's world by player index. */
	UFUNCTION(BlueprintCallable, BlueprintPure, meta=(WorldContext="Caller"))
	static ALimenPlayerControllerBase* GetLimenPlayerControllerBase(UObject* Caller, int32 PlayerIndex = 0);

	/** Creates the controller and initializes its default input state. */
	explicit ALimenPlayerControllerBase(const FObjectInitializer& InObjectInitializer = FObjectInitializer::Get());
	/** Initializes controller components. */
	virtual void PostInitializeComponents() override;
	/** Updates the controlled pawn and binds or unbinds related delegates. */
	virtual void SetPawn(APawn* InPawn) override;
	/** Stores the Limen HUD after the client HUD is created and initializes its widgets and bindings. */
	virtual void ClientSetHUD_Implementation(TSubclassOf<AHUD> NewHUDClass) override;
	/** Refreshes HUD widgets and bindings after player-state replication. */
	virtual void OnRep_PlayerState() override;
	/** Sets the view target and notifies when its blend completes. */
	virtual void SetViewTargetWithBlend(AActor* NewViewTarget, float BlendTime = 0, EViewTargetBlendFunction BlendFunc = VTBlend_Linear, float BlendExp = 0, bool bLockOutgoing = false) override;

	/** Requests pausing with the specified reason. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	void RequestPause(const EPauseReason Reason);
	/** Requests unpausing. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	void RequestUnPause();
	/** Toggles between pause and unpause requests. */
	void ToggleRequestPause(const EPauseReason Reason);

	/** Selects game-focused input mode. */
	UFUNCTION(BlueprintCallable)
	virtual void SetGameInput();
	/** Selects combined UI and game input mode. */
	UFUNCTION(BlueprintCallable)
	virtual void SetUIInput();
	/** Selects UI-only input mode and optionally shows the mouse cursor. */
	UFUNCTION(BlueprintCallable)
	void SetUIOnlyInput(const bool bShowMouse = true);
	/** Applies one of the Limen input modes. */
	void SetInputMode(const ELimenInputMode InInputMode);
	/** Returns the currently selected Limen input mode. */
	ELimenInputMode GetInputMode() const;

	/** Applies an Unreal input-mode configuration and updates controller state. */
	virtual void SetInputMode(const FInputModeDataBase& InData) override;

	/** Returns whether the controller can see a world location. */
	UFUNCTION(BlueprintCallable)
	bool CanSeeLocation(const FVector& InLocation) const;
	/** Returns whether the controller can see the specified actor. */
	UFUNCTION(BlueprintCallable)
	bool CanSeeActor(const AActor* OtherActor) const;	

	/** Sets the mouse yaw sensitivity multiplier. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	void SetMouseYawMultiplier(const float InMultiplier);
	/** Returns the mouse yaw sensitivity multiplier. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	float GetMouseYawMultiplier() const;
	/** Sets the mouse pitch sensitivity multiplier. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	void SetMousePitchMultiplier(const float InMultiplier);
	/** Returns the mouse pitch sensitivity multiplier. */
	UFUNCTION(BlueprintCallable, Category="Limen|Controller")
	float GetMousePitchMultiplier() const;

	/** Applies yaw input using this controller's sensitivity multiplier. */
	virtual void AddYawInput(const float Val) override;
	/** Applies pitch input using this controller's sensitivity multiplier. */
	virtual void AddPitchInput(const float Val) override;

protected:
	/** Limen HUD associated with this controller, when available. */
	TWeakObjectPtr<ALimenBaseHUD> LimenBaseHUD;

	/** Binds controller delegates to the specified pawn. */
	virtual void BindPawnDelegates(APawn* NewPawn);
	/** Removes controller delegate bindings from the specified pawn. */
	virtual void UnbindPawnDelegates(APawn* InPawn);
	/** Binds delegates to the currently managed widgets. */
	virtual void BindWidgetDelegates();
	/** Removes delegates from the currently managed widgets. */
	virtual void UnbindWidgetDelegates();
	/** Called after a view-target transition has completed. */
	virtual void BlendViewTargetSet(AActor* NewViewTarget);
	
	/** Updates the internal input-mode value. */
	void SetCurrentInputMode(const ELimenInputMode InInputMode);
	
private:
	/** Whether the controlled pawn's begin-play event has been bound. */
	bool bPawnBeginPlayBound;
	/** Current Limen input routing mode. */
	ELimenInputMode CurrentInputMode;

	/** Mouse yaw sensitivity multiplier. */
	float MouseYawMultiplier;
	/** Mouse pitch sensitivity multiplier. */
	float MousePitchMultiplier;

	/** Timer used to detect completion of a view-target blend. */
	FTimerHandle ViewTargetTransitionTimerHandle;
	/** Handle for the loading-screen visibility delegate binding. */
	FDelegateHandle LoadingScreenVisibilityChangedDelegateHandle;
};
