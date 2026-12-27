# Flagged Bugs
Total: **461** flagged item(s).

## limen-ability-system-api-ubtservice-compare-attribute-value.md

- [ ] **Line 57:** AttributeInstance is neither key-filtered nor resolved against the Behavior Tree blackboard asset, so its selected key may remain unset/invalid and the service then never writes a comparison result.

## limen-ability-system-api-ulimen-ability-component.md

- [ ] **Line 280:** Client readiness may broadcast OnAbilityComponentReady from both count RepNotifies when both collections are already complete; there is no one-shot guard.
- [ ] **Line 281:** OnRep_ServerAbilityCount/OnRep_ServerAttributeCount test array counts independently of both loaded flags, so OnAbilityComponentReady can run while IsReadyForGameplay() is still false.
- [ ] **Line 282:** AddAbility and AddAttribute do not register their runtime-created UObjects with AddReplicatedSubObject, despite marking their Fast Array entries dirty.
- [ ] **Line 283:** AuthAbilityCount and AuthAttributeCount use push-model RepNotify replication but are not marked dirty when instantiated counts are assigned.
- [ ] **Line 284:** DeactivateAllAttributes freezes each attribute, while reactivation does not clear the frozen flag.

## limen-ability-system-api-ulimen-active-ability.md

- [ ] **Line 189:** Multicast activation/deactivation only broadcast delegates; they never synchronize bIsActive on clients, so client IsActive() does not reflect server state.

## limen-ability-system-api-ulimen-attribute-base.md

- [ ] **Line 445:** Deinitialize is empty, leaving the initialized flag and owner/component weak references intact instead of releasing attribute lifecycle state.
- [ ] **Line 446:** SetMaxValue permits a zero maximum, while normalized and percentage getters divide directly by MaxValue.
- [ ] **Line 447:** CurrentValue, MaxValue, and RechargeRate are registered for push-model replication but are never marked dirty after mutation.
- [ ] **Line 448:** Initialize does not clear bIsFrozen, so a frozen attribute remains frozen after reinitialization.

## limen-ability-system-api-ulimen-variable-movement-ability.md

- [ ] **Line 102:** Tick subtracts SprintStaminaDrainRate once per frame instead of multiplying by DeltaTime, despite the property's per-second description.

## limen-ability-system-overview.md

- [ ] **Line 62:** BTService_CompareAttributeValue.h (FValueOrBBKey_Float) and the module tests (EAutomationTestFlags_ApplicationContextMask) use UE 5.5+ APIs, but LimenCore.uplugin names 5.3

## limen-ability-system-system-abilities.md

- [ ] **Line 75:** ULimenAbilityBase::ForceDeactivateAbility header says it disables Tick, but the implementation only sets a flag that nothing consumes
- [ ] **Line 79:** ForceDeactivateAbility on active abilities is still gated by the virtual CanDeactivateAbility
- [ ] **Line 96:** IsOnCooldown returns true on never-initialized abilities, including every client instance
- [ ] **Line 122:** SprintStaminaDrainRate is applied per frame without DeltaTime
- [ ] **Line 123:** With empty stamina the sprint ability alternates between sprint and walk speed every tick
- [ ] **Line 124:** Deinitialize while sprinting leaves MaxWalkSpeed at the sprint value
- [ ] **Line 125:** ULimenVariableMovementAbility::Initialize dereferences a possibly null CharacterMovementComponent and ability component
- [ ] **Line 126:** ULimenVariableMovementAbility::Stamina is a TObjectPtr without UPROPERTY

## limen-ability-system-system-ability-component.md

- [ ] **Line 87:** On clients OnAbilityComponentReady fires from both count OnReps; during the first call IsReadyForGameplay() is false
- [ ] **Line 99:** AddAbility and AddAttribute never call AddReplicatedSubObject, so runtime-added objects do not replicate
- [ ] **Line 100:** AddAbility and AddAttribute do not update the Auth counts, so late-joining clients never become ready
- [ ] **Line 117:** Attributes frozen by Deactivate or DeactivateAllAttributes are not unfrozen when reinitialized
- [ ] **Line 133:** AuthAbilityCount and AuthAttributeCount are push-based but MARK_PROPERTY_DIRTY is never called

## limen-ability-system-system-attributes.md

- [ ] **Line 86:** SetValue and ModifyValuePercentageBy skip the Full and Empty notifications when landing exactly on a bound
- [ ] **Line 87:** SetMaxValue does not clamp CurrentValue
- [ ] **Line 88:** SetCurrentValueAsMax and SetCurrentValueAsMin assert if an OnAttributeChanged listener modifies the value
- [ ] **Line 89:** Percentage and normalized getters divide by zero when MaxValue is 0
- [ ] **Line 99:** AttributeUpdated dereferences GetWorld() without a null check
- [ ] **Line 114:** CurrentValue, RechargeRate and MaxValue are push-based but MARK_PROPERTY_DIRTY is never called

## limen-ability-system-system-behavior-tree-integration.md

- [ ] **Line 51:** InitializeFromAsset in the BT nodes dereferences GetBlackboardAsset() without a null check
- [ ] **Line 67:** UBTTask_LimenActivateAbility checks CanActivateAbility before IsActive, so an active ability returns Failed
- [ ] **Line 87:** UBTService_CompareAttributeValue never resolves AttributeInstance, so IsSet() is false and ComparisonResult is never written

## limen-ai-api-uchase-player.md

- [ ] **Line 48:** ExecuteTask returns InProgress for a distant player but never calls FinishLatentTask, so the task does not complete on its own; aborting it also leaves the move request active.

## limen-ai-api-ulimen-aisense-exposure.md

- [ ] **Line 89:** Update clears RegisteredEvents without reading them and always returns SuspendNextUpdate, so payload data is ignored and ScanInterval does not produce periodic scans.

## limen-ai-api-umove-away-from-actor.md

- [ ] **Line 52:** Radius is passed as MoveToLocation's acceptance radius as well as the search distance, allowing the task to succeed without moving or stop far short of its selected destination.

## limen-ai-overview.md

- [ ] **Line 85:** LimenAITests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-ai-quickstart-exposure-sense.md

- [ ] **Line 126:** ULimenAISense_Exposure::Update returns SuspendNextUpdate and never reads ScanInterval, so no periodic scan happens despite the configurable interval

## limen-ai-quickstart-movement-and-targeting.md

- [ ] **Line 173:** UChasePlayer returns InProgress but never calls FinishLatentTask, so the task cannot finish on its own
- [ ] **Line 175:** UMoveAwayFromActor passes its search Radius (default 5000) as the MoveToLocation acceptance radius

## limen-ai-system-exposure-sense.md

- [ ] **Line 95:** ULimenAISense_Exposure::Update returns SuspendNextUpdate and never reads ScanInterval, so no periodic scan happens despite the configurable interval

## limen-ai-system-movement-and-targeting.md

- [ ] **Line 62:** UChasePlayer returns InProgress but never calls FinishLatentTask, so the task cannot finish on its own
- [ ] **Line 63:** UChasePlayer has no AbortTask override, so the move request keeps running after the task is aborted
- [ ] **Line 78:** UMoveAwayFromActor passes its search Radius (default 5000) as the MoveToLocation acceptance radius, so the pawn can stay in place or stop far short of the destination

## limen-archives-system-archive-collection.md

- [ ] **Line 128:** ULimenArchive::GetFullText caches a culture-resolved string built with FText::ToString, so it does not update after a culture change

## limen-archives-system-archive-pickup.md

- [ ] **Line 90:** ALimenArchiveItem::HasAlreadyBeenArchived matches subclasses (IsA) but NewArchiveAdded compares the exact class
- [ ] **Line 91:** A negative InteractAnimationTime skips immediate removal and SetTimer does not schedule it, so the collected pickup is never removed

## limen-audio-settings-api-ulimen-dynamic-audio-range-compression-setting.md

- [ ] **Line 44:** NormalOptionDisplayId and LowOptionDisplayId are configured but never used when applying a selection; the current selection ID is converted directly instead.

## limen-audio-settings-api-ulimen-volume-level-setting.md

- [ ] **Line 80:** SoundMix is exposed as a setting property but is never read, so it has no effect on volume application.

## limen-audio-settings-overview.md

- [ ] **Line 70:** LimenAudioSettingsTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-audio-settings-system-dynamic-range-compression.md

- [ ] **Line 40:** ULimenDynamicAudioRangeCompressionSetting::NormalOptionDisplayId and LowOptionDisplayId are editable but never read after construction

## limen-audio-settings-system-settings-subsystem.md

- [ ] **Line 76:** ULimenAudioSettingsSubsystem::LoadDefaultSettingsList only skips unset SettingsList entries; an unresolvable class path crashes at NewObject/check

## limen-audio-settings-system-volume-levels.md

- [ ] **Line 32:** ULimenVolumeLevelSetting::SoundMix is exposed for editing but never read

## limen-backend-api-ilimen-backend-interface.md

- [ ] **Line 152:** ULimenJsonBackendBridge::GetGlobalHeader leaves both output parameters unchanged.
- [ ] **Line 162:** GetRequestTimeout returns void and its implementation provides no timeout value.

## limen-backend-api-ulimen-json-backend-bridge.md

- [ ] **Line 173:** GetGlobalHeader does not populate either output parameter.
- [ ] **Line 183:** GetRequestTimeout has a void, no-output signature and an empty implementation.
- [ ] **Line 203:** Encrypt passes CharsToCopy + 1 to Strncpy for a 32-byte KeyBytes buffer; a key length of 32 or more can overrun that buffer.

## limen-backend-quickstart-backend-bridge.md

- [ ] **Line 181:** ULimenJsonBackendBridge::Encrypt writes past its 32-byte key buffer for keys of 32+ characters

## limen-backend-system-backend-bridge.md

- [ ] **Line 60:** ULimenBackendBridgeSubsystem::Initialize creates every backend with the fixed name "BackendInterfaceObject", so more than one BackendDefinition overwrites the previous object or crashes
- [ ] **Line 102:** ULimenJsonBackendBridge::Encrypt passes CharsToCopy + 1 (up to 33) to Strncpy for a 32-byte buffer, writing out of bounds for keys of 32+ characters
- [ ] **Line 115:** ULimenBackendBridgeSubsystem::Deinitialize does not empty BackendInterfaces, so GetInterface can return a dangling pointer after the objects are collected
- [ ] **Line 152:** ULimenJsonBackendBridge::GetGlobalHeader and GetRequestTimeout are empty stubs

## limen-cinematics-overview.md

- [ ] **Line 69:** LimenCinematics.Build.cs lists Engine and LevelSequence as private dependencies although public headers include their headers. MovieScene is also listed as both public and private.

## limen-cinematics-system-cinematic-view-target.md

- [ ] **Line 116:** A negative ViewTargetOutTransitionParams.BlendTime leaves ALimenCinematicActor stuck in the playing state because StopCinematic uses IsNearlyEqual(BlendTime, 0) instead of <= 0.
- [ ] **Line 117:** ALimenCinematicActor::SetPostProcessSettings does not reapply settings to the cameras after BeginPlay.

## limen-cinematics-system-level-sequence-trigger.md

- [ ] **Line 119:** ALimenLevelSequenceTrigger::SequenceFinished does not destroy the actor when bDestroyAfterFinish is true.
- [ ] **Line 120:** ALimenLevelSequenceTrigger::BeginPlay applies bStartEnabled even when save data already marked the trigger as used (order-dependent).

## limen-credits-system-credits-data.md

- [ ] **Line 67:** ULimenCreditsDeveloperSettings lacks the DefaultConfig specifier, so Project Settings edits to CreditsSections are saved to Saved/Config instead of Config/DefaultLimen.ini

## limen-doors-api-alimen-lock-door.md

- [ ] **Line 140:** UnlockAllLocks is declared as a lock-release operation but currently has an empty implementation.

## limen-doors-system-door-state.md

- [ ] **Line 104:** OpenDoor/CloseDoor invoke the animation event before assigning Opening/Closing, so a synchronous NotifyAnimationFinished is overwritten
- [ ] **Line 116:** instant transitions (including BeginPlay start state) do not update the DoorComponentTag primitive's navigation relevance
- [ ] **Line 143:** bIgnoreRestrictions is declared to bypass derived restrictions but is never read

## limen-doors-system-locks-and-keys.md

- [ ] **Line 123:** InteractInsideHandle with inside unlocked and outside locked releases the outside lock with any valid key (ChangeLockedState early-return skips keyword check)
- [ ] **Line 158:** ALimenLockDoor declares PURE_VIRTUAL GetKeyFromPlayer but is not UCLASS(Abstract)
- [ ] **Line 164:** ALimenLockDoor::UnlockAllLocks has an empty implementation

## limen-fmod-api-alimen-fmod-audio-volume.md

- [ ] **Line 115:** Actor-only trigger bookkeeping can remove an actor when one of its overlapping components leaves, even while another component remains inside the volume.

## limen-fmod-system-audio-volumes.md

- [ ] **Line 80:** ALimenFMODAudioVolume lets a lower-priority volume play over an occupied higher-priority one, because suppression only runs when an actor enters the higher volume
- [ ] **Line 84:** ALimenFMODAudioVolume::BoundsEndOverlap starts an intersecting lower-priority volume even when it has no triggering actors
- [ ] **Line 88:** ALimenFMODAudioVolume with an empty ActorsAllowedToTrigger counts other audio volumes as triggering actors
- [ ] **Line 92:** ALimenFMODAudioVolume::BoundsEndOverlap removes an actor on any component end-overlap while other components of that actor may still overlap

## limen-game-framework-api-limen-base-hud.md

- [ ] **Line 108:** ShowGameplayWidget refuses to set a new gameplay widget when CurrentGameplayWidget is initially unset or expired, preventing first-time selection.
- [ ] **Line 171:** The static assertion is TIsDerivedFrom<ULimenWidget, T>, which rejects the intended derived widget type when callers request a subclass of ULimenWidget.
- [ ] **Line 359:** The base DestroyWidgets implementation only resets CurrentGameplayWidget and leaves tracked widgets and parent attachments untouched, despite being called on HUD teardown and before widget reinitialization.

## limen-game-framework-api-limen-character-base.md

- [ ] **Line 65:** EnableInput dereferences GetComponentByClass<UEnhancedInputComponent>() without checking for null, so a matching controller with no such component crashes.
- [ ] **Line 77:** DisableInput has the same unchecked enhanced-input component dereference as EnableInput.
- [ ] **Line 99:** SetCinematicMode drops bHidePlayer and Multicast_SetCinematicMode_Implementation is empty, so calling it performs no cinematic state changes in the base class.

## limen-game-framework-overview.md

- [ ] **Line 68:** Public header HUD/LimenBaseHUD.h includes UMG and LimenWidgets headers, but both modules are only private dependencies in LimenGameFramework.Build.cs

## limen-game-framework-system-character-base.md

- [ ] **Line 84:** ALimenCharacterBase::SetCinematicMode does nothing because Multicast_SetCinematicMode_Implementation is empty and bHidePlayer is dropped
- [ ] **Line 117:** ALimenCharacterBase::QueueNotification dereferences Controller, PlayerController and GetHUD without null checks
- [ ] **Line 118:** ALimenCharacterBase::EnableInput and DisableInput dereference the UEnhancedInputComponent without a null check

## limen-game-framework-system-gameplay-managers.md

- [ ] **Line 95:** ALimenGameModeBase::InitialLevelStreamingComplete is declared as a completion hook but is never called anywhere in the module
- [ ] **Line 107:** ALimenGameModeBase never prunes destroyed managers; GetManager(ManagerClass), ResetManagers and RegisterActorWithManager dereference stale weak pointers without a validity check

## limen-game-framework-system-hud-widgets.md

- [ ] **Line 66:** HideWidget_Internal resets ActiveWidget, so HideHUD followed by ShowHUD never restores the widget; it also resets ActiveWidget when a non-active widget is hidden
- [ ] **Line 76:** ALimenBaseHUD::ShowGameplayWidget returns when CurrentGameplayWidget is invalid, so a gameplay widget can never be assigned or shown
- [ ] **Line 80:** static_assert in ALimenBaseHUD::GetCurrentGameplayWidget has inverted TIsDerivedFrom arguments, so derived widget types fail to compile

## limen-game-framework-system-player-control.md

- [ ] **Line 42:** HUD refresh in ALimenPlayerControllerBase::PostInitializeComponents is unreachable because LimenBaseHUD is not assigned until ClientSetHUD
- [ ] **Line 55:** ALimenPlayerControllerBase::SetPawn calls BindWidgetDelegates before HUD UpdateWidgets recreates the widgets, so bindings are lost
- [ ] **Line 89:** SetViewTargetWithBlend timer lambda captures raw pointers and is not cancelled by a later instant blend, so BlendViewTargetSet can fire for a stale or destroyed target
- [ ] **Line 95:** Mouse sensitivity multipliers in ALimenPlayerControllerBase are private with no setter, so sensitivity cannot be changed
- [ ] **Line 104:** ALimenPlayerControllerBase::CanSeeActor is BlueprintCallable and dereferences OtherActor without a null check

## limen-game-map-api-ulimen-minimap-component.md

- [ ] **Line 28:** MiniMapRootOffset.X and .Y are not applied to the capture position; only Z is used in the clip-plane calculation.

## limen-game-map-overview.md

- [ ] **Line 51:** LimenGameMap.Build.cs lists CoreUObject and Engine as private dependencies although the public header LimenMinimapComponent.h requires them.

## limen-game-map-system-minimap.md

- [ ] **Line 90:** ULimenMinimapComponent never registers its scene capture. A capture re-created with NewObject in InitializeComponent stays unregistered and renders nothing.
- [ ] **Line 111:** ULimenMinimapComponent holds TStrongObjectPtr references to its own subobjects, so it keeps itself (and its outer chain) alive unless UninitializeComponent runs. Never-initialized instances, for example in editor worlds, can leak.
- [ ] **Line 141:** ULimenMinimapComponent::MiniMapRootOffset is never applied to the scene capture's location. X and Y are unused and Z only feeds ClipPlaneBase.
- [ ] **Line 142:** ULimenMinimapComponent sets ClipPlaneNormal and ClipPlaneBase but never sets bEnableClipPlane, so the clip plane has no effect.

## limen-game-saves-api-alimen-saveable-hints-manager.md

- [ ] **Line 129:** LoadSavedHints binds the same stale-class removal callback that SetupRemoveStaleHints binds immediately afterward, and both lambdas capture a strong hint pointer.

## limen-game-saves-api-ulimen-saves-handler.md

- [ ] **Line 16:** The header's class comment says this handler gathers all actors implementing ILimenSaveObjectInterface, but the implementation only stores a world context and does not gather actor records.

## limen-game-saves-overview.md

- [ ] **Line 26:** LimenSaveableHintsManager.h is a public header that includes a LimenHints header, but LimenHints is only a private dependency in LimenGameSaves.Build.cs
- [ ] **Line 64:** LimenGameSaves automation tests use EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-game-saves-system-saveable-hints.md

- [ ] **Line 76:** LoadSavedHints uses FSoftClassPath::ResolveClass() followed by check(), which asserts for hint classes that are not already loaded
- [ ] **Line 77:** OnHintDismissed lambdas capture a TStrongObjectPtr to the hint itself, creating a self-reference that prevents garbage collection
- [ ] **Line 78:** OnHintDismissed lambdas use AddLambda with a raw this pointer, which dangles if the manager is destroyed first
- [ ] **Line 79:** PostDataLoaded binds the dismiss handler twice per hint (LoadSavedHints and SetupRemoveStaleHints)

## limen-game-saves-system-save-subsystem.md

- [ ] **Line 140:** ScheduleGameLoadOnMapChange has no effect unless bAutoLoadGameOnBeginPlay is true, and the setting alone never loads because nothing else sets bShouldLoadGameOnMapChange
- [ ] **Line 141:** HasLoadedGameData stays true after a map change when bAutoLoadGameOnBeginPlay is false, because OnPostWorldInitialization is not bound
- [ ] **Line 187:** InitializeHandlersForSaving and InitializeHandlersForLoading pass GetWorld() to handlers instead of the world requested through SaveCurrentGame/LoadCurrentGame

## limen-game-settings-system-hints.md

- [ ] **Line 52:** ULimenHintsSetting::ApplySettingImplementation dereferences GetWorld() without a null check

## limen-game-settings-system-settings-subsystem.md

- [ ] **Line 78:** LimenGameSettingsSubsystem::LoadDefaultSettingsList only guards IsNull(); a non-null but unloadable class entry passes a null class to NewObject

## limen-global-random-stream-api-ubt-service-find-random-location.md

- [ ] **Line 63:** AcceptanceRadius is initialized and exposed but never used when selecting or writing a destination.

## limen-global-random-stream-api-ulimen-global-random-stream-utils.md

- [ ] **Line 73:** RandomPercentage calls GetFraction() through the shared stream reference after the subsystem lock is released, so concurrent draws or reseeding can race.

## limen-global-random-stream-overview.md

- [ ] **Line 75:** LimenGlobalRandomStream.Build.cs lists Engine and CoreUObject as private dependencies although public headers include their headers.

## limen-global-random-stream-system-behavior-tree-nodes.md

- [ ] **Line 41:** UBTDecorator_RandomChance initializes MaxRandomValueRange to 0 instead of 1, so a newly placed node always passes for non-negative thresholds.
- [ ] **Line 110:** UBTService_FindRandomLocation uses CastChecked on the SearchOrigin value, which asserts when the key is unset.
- [ ] **Line 111:** UBTService_FindRandomLocation ignores the return value of GetRandomReachablePointInRadius.
- [ ] **Line 112:** UBTService_FindRandomLocation::AcceptanceRadius is exposed and initialized but never used.

## limen-global-random-stream-system-random-stream.md

- [ ] **Line 145:** GetRandomReachablePointInCircumference only projects points to the navmesh and never tests that they are reachable from Origin.
- [ ] **Line 189:** GetGlobalRandomStream returns a NotThreadSafe shared ref that is used and released outside RandomStreamSection.
- [ ] **Line 190:** RandomPercentage draws through GetGlobalRandomStream() and so bypasses the RandomStreamSection lock.

## limen-graphic-settings-api-ulimen-brightness-setting.md

- [ ] **Line 135:** SetNewValue rejects valid values and accepts invalid values whenever CanEdit() is true.

## limen-graphic-settings-api-ulimen-dynamic-depth-of-field-setting.md

- [ ] **Line 53:** ApplySettingImplementation writes the camera component's dynamic-DOF flag, which the camera component implementation does not read.

## limen-graphic-settings-api-ulimen-hardware-ray-tracing-setting.md

- [ ] **Line 97:** The Disabled entry is selected and ApplySetting() is called when Lumen GI is inactive, but no matching console-setting handle is created for that entry.

## limen-graphic-settings-api-ulimen-overall-quality-setting.md

- [ ] **Line 79:** bUseCinematicQualityLevel is checked only in the constructor before project defaults can set it, so enabling it does not add the Cinematic selection.

## limen-graphic-settings-api-ulimen-resolution-setting.md

- [ ] **Line 212:** The monitor-applied callback is subscribed using ULimenWindowModeSetting::StaticClass(), so monitor selection changes do not rebuild resolutions.

## limen-graphic-settings-api-ulimen-window-mode-setting.md

- [ ] **Line 88:** The bUseFullscreen, bUseWindowedFullscreen, and bUseWindowed flags are not used to rebuild PossibleSelections after constructor-time initialization.

## limen-graphic-settings-overview.md

- [ ] **Line 96:** LimenGraphicSettings automation tests use EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-graphic-settings-system-display-settings.md

- [ ] **Line 46:** ULimenWindowModeSetting::GetAppliedWindowMode reads GetCurrentValue, so it can report an unapplied selection
- [ ] **Line 50:** ULimenWindowModeSetting bUse flags are consumed only in the constructor, so editing them has no effect on the option list
- [ ] **Line 68:** ULimenResolutionSetting::NotifySubsystemInitialized looks up ULimenWindowModeSetting instead of ULimenDisplayMonitorSetting for the monitor handler
- [ ] **Line 99:** ULimenFramesPerSecondLimitSetting applies the FPSRange lower bound (30) as unlimited because MinClampRange includes it

## limen-graphic-settings-system-lighting-and-ray-tracing.md

- [ ] **Line 80:** ULimenHardwareRayTracingSetting has no console setting for NoneEntry, so applying it after GI leaves Lumen fails checkf

## limen-graphic-settings-system-post-process-effects.md

- [ ] **Line 77:** ULimenBrightnessSetting::SetNewValue has an inverted validity check; it rejects valid values and accepts non-finite ones
- [ ] **Line 78:** ULimenBrightnessSetting::IsValueValid ignores HighToneLimits and LowToneLimits although the header says it checks them
- [ ] **Line 79:** ULimenBrightnessSetting uses DevelopmentName setting_antialiasing, the same as ULimenAntiAliasingSetting
- [ ] **Line 88:** ULimenMotionBlurSetting::SetDefaults dereferences GetOwnerSubsystem without a null check, unlike the other post-process settings
- [ ] **Line 102:** ULimenDynamicDepthOfFieldSetting sets a ULimenCameraComponent flag that is documented as not consumed by GetCameraView

## limen-graphic-settings-system-rendering-quality.md

- [ ] **Line 38:** ULimenOverallQualitySetting::bUseCinematicQualityLevel is consumed only in the constructor, so enabling it never exposes the cinematic preset

## limen-graphic-settings-system-settings-subsystem.md

- [ ] **Line 104:** ULimenGraphicalSettingsSubsystem::LoadDefaultSettingsList only skips unset SettingsList entries; an unresolvable class path crashes at NewObject/check

## limen-hints-api-u-limen-hint.md

- [ ] **Line 158:** HasEverBeenVisible reports whether ShowHint was attempted, not whether the widget ever became visible.

## limen-hints-system-hint-lifecycle.md

- [ ] **Line 114:** ULimenHint::HasEverBeenVisible returns true after a show attempt that displayed nothing (disabled hint or missing widget)

## limen-hints-system-hint-manager.md

- [ ] **Line 71:** ALimenHintsManager::EndPlay only empties Hints; the header comment says it releases active hint widgets, but shown widgets are neither hidden nor removed

## limen-hints-system-hint-triggers.md

- [ ] **Line 37:** ALimenHintTrigger::GetHintInstance<T> returns ULimenHint* instead of T*
- [ ] **Line 49:** ALimenHintTrigger::BeginPlay passes HintClass.LoadSynchronous() to NewObject without a null check, so an unset HintClass asserts
- [ ] **Line 64:** ALimenHintTrigger::EndPlay releases the hint without hiding or removing a widget that is still shown
- [ ] **Line 79:** ALimenHintTrigger::ComponentBeginOverlap checks IsPlayerControlled instead of IsLocallyControlled, so a remote player's pawn can show the hint to the local player

## limen-interaction-api-flimen-replicated-grid-inventory-array.md

- [ ] **Line 41:** The grid inventory never assigns this serializer's OwnerInventory pointer, so replicated entry callbacks cannot reconcile client state.

## limen-interaction-api-ilimen-inventory.md

- [ ] **Line 65:** The typed GetItem/GetItems templates return the uncast FItemScriptInterface result directly as T*/TArray<T*>, which is incompatible when instantiated.

## limen-interaction-api-ulimen-drag-drop-decorator-widget.md

- [ ] **Line 29:** SetOperationData is a no-op, leaving OperationData unchanged and never notifying OperationDataSet.

## limen-interaction-api-ulimen-grid-cell-widget.md

- [ ] **Line 29:** SetPlacementHighlightCase never stores NewCase in CurrentHighlightCase, so the exposed property remains stale.

## limen-interaction-api-ulimen-grid-inventory-component.md

- [ ] **Line 74:** PeekItems(ItemClass, Count) does not enforce Count and can return every matching item.
- [ ] **Line 125:** Grid move replication does not update the replicated coordinate/rotation fields and the entry change callback does not reconcile the moved item.

## limen-interaction-system-grid-inventory.md

- [ ] **Line 89:** ULimenGridInventoryComponent never sets ReplicatedItems.OwnerInventory, so no replicated add/remove is applied on clients. The item callbacks also defer work through AsyncTask lambdas that capture a raw `this`.
- [ ] **Line 90:** ReplicateMoveItem only updates InventoryCellData (no replicated UPROPERTY members), not Coordinates or bRotated; PostReplicatedChange is empty, so moves would not replicate.
- [ ] **Line 113:** ULimenGridItemDatabase::GetItemDefinitionChecked dereferences a null FindByHash result, so unregistered classes crash placement queries.
- [ ] **Line 115:** ULimenGridInventoryComponent::GetItem(Item) ignores the requested instance and pops the stack.
- [ ] **Line 117:** PeekItems(ItemClass, Count) never compares against Count.
- [ ] **Line 119:** stacking ignores the existing stack's rotation and can overwrite unvalidated cells.
- [ ] **Line 121:** MoveItem rollback uses bRotate of the target instead of the original rotation; CanMoveItemTo lacks the IsParent check.
- [ ] **Line 123:** overlapping stack moves pass CanMoveStackTo but MoveItemStack returns 0, tripping verify() in SLimenGridInventory::OnDrop.
- [ ] **Line 129:** SLimenGridInventory::OnDrop re-adds leftovers with bRotateItem instead of the source rotation and ignores failures.
- [ ] **Line 131:** SLimenGridItem::Construct never assigns DragDropDecoratorWidgetClass (also typed as ULimenGridItemWidget); SetOperationData ignores InData.
- [ ] **Line 133:** ULimenGridCellWidget::SetPlacementHighlightCase does not assign CurrentHighlightCase.
- [ ] **Line 135:** CreateInventoryGrid computes the aspect ratio as InventorySize.X / InventorySize.Y with integers (0 for tall grids).

## limen-interaction-system-interactables.md

- [ ] **Line 119:** ALimenInteractable::GetInteractableComponents<T>() uses `if` instead of `if constexpr`; it also pushes null entries for non-matching components in the other branch.
- [ ] **Line 121:** StartCinematic ignores InPlayerController/InPlayerPawn and uses the PlayerController/PlayerPawn members.
- [ ] **Line 124:** ULimenCinematicInteractableComponent::StopCinematic timer lambda captures a raw `this`; destroying the component during the blend leaves a dangling callback.

## limen-interaction-system-interaction-detection.md

- [ ] **Line 99:** the proxy clone is not exempted from bUsedAsProxyInteractable; if the flag carries over (e.g. set in class defaults), interacting with the clone spawns another clone.
- [ ] **Line 149:** FORCEINLINE members of ULimenInteractionComponent are defined in the .cpp, not in the header.

## limen-interaction-system-inventory.md

- [ ] **Line 48:** ULimenInventoryComponent declares OnItemFailedToAdd and OnItemUpdated but never broadcasts them.
- [ ] **Line 117:** ILimenInventory::GetItem<T>() and GetItems<T>() return incompatible types.

## limen-interaction-system-item-holding.md

- [ ] **Line 57:** ULimenHoldComponent::OnRep_WeaponData broadcasts WeaponData.Previous instead of OldWeaponData.Current.

## limen-interaction-system-items.md

- [ ] **Line 92:** ULimenItemAction::BoundItem is not replicated; GetBoundItem() is null on clients.
- [ ] **Line 99:** ULimenItemWidget declares a PURE_VIRTUAL ItemBound but its UCLASS is not Abstract.

## limen-interaction-system-slot-inventory.md

- [ ] **Line 93:** ULimenSlotInventoryComponent::GetItemInterfaceFromSlot<T>() has a misplaced parenthesis around .GetObject().

## limen-key-bind-settings-api-ulimen-async-action-key-rebind.md

- [ ] **Line 174:** The countdown number format allows at most two integral digits, so remaining times of 100 seconds or more display incorrectly.
- [ ] **Line 175:** After key-capture delegates run, `ConditionalBeginDestroy` invokes `BeginDestroy`, which restores controller state a second time.

## limen-key-bind-settings-api-ulimen-input-bindings-local-player-subsystem.md

- [ ] **Line 104:** Switching player controllers does not remove the previous controller’s mapping context, and the previous controller’s dynamic possession callback is not unbound.

## limen-key-bind-settings-api-ulimen-key-bind.md

- [ ] **Line 167:** `SetNewValue` accepts a mapping for a different action when its key is valid.
- [ ] **Line 168:** `SetDefaults` cannot resolve a default mapping when `DefaultKeyMappingCopy.Action` was never initialized from a live mapping.

## limen-key-bind-settings-api-ulimen-key-bind-subsystem.md

- [ ] **Line 195:** `GetActionKeyMappingByAction` dereferences a null context when no mapping is found for the requested action.
- [ ] **Line 196:** `LoadDefaultSettingsList` adds key-bind settings even when mapping metadata is not `ULimenPlayerMappableKeySettings`, leaving those setting instances uninitialized.

## limen-key-bind-settings-overview.md

- [ ] **Line 101:** LimenKeyBindTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-key-bind-settings-system-key-bindings.md

- [ ] **Line 112:** ULimenKeyBindSubsystem::LoadDefaultSettingsList adds an uninitialized ULimenKeyBind when the mappable settings are not ULimenPlayerMappableKeySettings
- [ ] **Line 116:** ULimenKeyBind::SetNewValue does not verify that the new mapping keeps this setting's Input Action
- [ ] **Line 120:** ULimenKeyBind::SetDefaults compares mappings against the null DefaultKeyMappingCopy.Action, so its fallback cannot find the intended mapping
- [ ] **Line 125:** ULimenKeyBindSubsystem::LoadDefaultSettingsList does not handle a SettingsList class that fails to load

## limen-key-bind-settings-system-key-rebinding.md

- [ ] **Line 70:** ULimenAsyncActionKeyRebind calls ConditionalBeginDestroy on completion, running ResetStates a second time and overriding input changes made in the delegate handlers
- [ ] **Line 74:** ULimenAsyncActionKeyRebind::BeginDestroy changes controller input state even if Activate never ran
- [ ] **Line 78:** ULimenAsyncActionKeyRebind::UpdateModal uses MaximumIntegralDigits = 2 and truncates remaining times of 100 seconds or more
- [ ] **Line 82:** public header LimenAsyncActionKeyRebind.h includes headers from modules listed only as private dependencies

## limen-key-bind-settings-system-mapping-contexts.md

- [ ] **Line 93:** ULimenKeyBindSubsystem::Initialize dereferences the result of LoadSynchronous without a null check; an unset or missing mapping context crashes
- [ ] **Line 101:** ULimenKeyBindSubsystem::GetActionKeyMappingByAction dereferences a null context when the action is not mapped
- [ ] **Line 105:** ULimenInputBindingsLocalPlayerSubsystem does not remove the old controller's mapping context or unbind its OnPossessedPawnChanged delegate

## limen-levels-api-ulimen-level-manager-subsystem.md

- [ ] **Line 156:** OpenInitializationLevel dereferences the result of LoadSynchronous without checking whether the configured map loaded successfully.

## limen-levels-overview.md

- [ ] **Line 41:** LimenLevels.Build.cs lists Engine and CoreUObject as private dependencies although the public subsystem header requires them

## limen-levels-system-level-configuration.md

- [ ] **Line 93:** ULimenLevelsDeveloperSettings lacks the DefaultConfig specifier, so Project Settings edits are saved to Saved/Config instead of Config/DefaultLimen.ini

## limen-levels-system-level-travel.md

- [ ] **Line 72:** Options needs a leading '?' for Connect and Server contexts but not for Local
- [ ] **Line 104:** ELevelOpenContext::Connect passes the level package name to ConnectToServer_Internal as the IP address
- [ ] **Line 107:** OpenInitializationLevel dereferences the LoadSynchronous result without a null check
- [ ] **Line 110:** OpenInitializationLevel travels by short map name instead of the long package name

## limen-level-transitions-api-ulimen-lyra-like-loading-screen-liaison.md

- [ ] **Line 183:** The Lyra-like backend ignores ELimenLoadingScreenBehaviour and KeysToDismiss, so the public behavior/dismissal settings do not control this backend's hide policy.

## limen-level-transitions-system-loading-screen.md

- [ ] **Line 82:** per-map selection uses substring matching (MapName.Contains), so an entry for /Game/Maps/Level also matches /Game/Maps/Level_02; the result then depends on map iteration order
- [ ] **Line 135:** GetPostCompleteDisplayTime() returns MinimumDisplayTime (there is no separate property), so the Lyra-like backend applies the minimum time a second time after loading work completes
- [ ] **Line 162:** PSOBatchingUpdated and LoadingCompleted are documented in the header as hooks for blueprint subclasses, but they are plain virtual functions without UFUNCTION, so only C++ subclasses can override them
- [ ] **Line 176:** ULimenLyraLikeLoadingScreenLiaison never calls BlockInput(), and FLimenLoadingScreenInputPreProcessor handlers all return false, so input is not swallowed despite the header comments
- [ ] **Line 178:** ULimenLyraLikeLoadingScreenLiaison::ChangePerformanceSettings is dead code
- [ ] **Line 180:** LimenLoadingScreenSettings.h is missing an include for Objects/LimenLoadingScreenLiaison.h

## limen-locomotion-api-ulimen-camera-shake-component.md

- [ ] **Line 79:** BeginPlay dereferences the movement component lookup without a null check, and Activate dereferences the owner-to-pawn cast without checking it; missing expected owner components can crash.
- [ ] **Line 80:** TickInterval is assigned from integer expression 1 / 64, which evaluates to zero instead of a 64 Hz interval.

## limen-locomotion-api-ulimen-step-audio-component.md

- [ ] **Line 113:** bPlayIn3DSpace is exposed and initialized but never read; it currently has no effect on audio spatialization.
- [ ] **Line 114:** Step sound/surface caches refresh only when speed changes; changing surface at a constant speed can continue using the previous surface's sound.

## limen-locomotion-overview.md

- [ ] **Line 75:** LimenLocomotion.Build.cs lists Engine and AIModule as private dependencies although public headers include their headers. LimenCore is listed as both public and private.

## limen-locomotion-system-camera-shake.md

- [ ] **Line 103:** ULimenCameraShakeComponent tick interval 1 / 64 is integer division and evaluates to 0 instead of 64 Hz
- [ ] **Line 104:** ULimenCameraShakeComponent::TickComponent divides by FastestSpeedScale.A, which defaults to 0
- [ ] **Line 105:** ULimenCameraShakeComponent::BeginPlay and Activate dereference the movement component and owner pawn without null checks

## limen-locomotion-system-movement.md

- [ ] **Line 159:** ULimenMovementComponent::HandleSlopeBoosting hits checkNoEntry() when bEnableSurfing is true, and the engine's ComputeSlideVector calls it while falling
- [ ] **Line 160:** ULimenMovementComponent does not initialize MaxWalkSpeed_Cached / MaxWalkSpeedCrouched_Cached; a modifier change before BeginPlay applies or caches wrong speeds
- [ ] **Line 161:** ULimenMovementComponent::SetupAirStrafing runs only in BeginPlay, so SetAllowAirStrafing does not restore or disable engine air control
- [ ] **Line 162:** ULimenMovementComponent does not replicate the walk modifier to simulated proxies

## limen-locomotion-system-step-audio.md

- [ ] **Line 118:** ULimenStepAudioComponent arms StepsTimer only when speed changes (0 ULP compare), so footsteps stop at bitwise-constant speed
- [ ] **Line 119:** ULimenStepAudioComponent::bPlayIn3DSpace is never read
- [ ] **Line 120:** ULimenCharacterMovementAudioData::Attenuation is never applied to playback and never loaded before RegisterAudioEventForAI reads it

## limen-managed-spawns-api-alimen-atomic-spawner-actor.md

- [ ] **Line 36:** ALimenAtomicSpawnerActor has no LIMENMANAGEDSPAWNS_API export macro in its public declaration.

## limen-managed-spawns-api-fatomic-spawn-parameters.md

- [ ] **Line 42:** TotalAmount, MinAmountPerSpawner, and bSnapToFloor use edit conditions that reference undeclared bUseTotalAmount or bUseMinAmountPerSpawner properties.

## limen-managed-spawns-api-ulimen-atomic-spawner.md

- [ ] **Line 73:** SpawnItem configures SpawnParams in the constructor but calls SpawnActor without those parameters, so the intended AdjustIfPossibleButAlwaysSpawn collision policy is not applied.

## limen-managed-spawns-api-ulimen-dynamic-spawner-component.md

- [ ] **Line 135:** The default retry limit of 0, and -1, return before any transform is attempted; a failed transform with the base ShouldSpawn() can also fall through to a spawn using the default transform.
- [ ] **Line 136:** When the spawn count reaches MaxSpawns, Wrapper_TrySpawn clears the timer but does not return before attempting another spawn.
- [ ] **Line 137:** A ShouldSpawn() override that always returns false can keep the callback looping indefinitely when GetSpawnTransform() succeeds, blocking the game thread.

## limen-managed-spawns-api-ulimen-ranged-dynamic-spawner.md

- [ ] **Line 55:** MinSpawnRange is exposed as configuration but is never used when selecting the navigation point.

## limen-managed-spawns-system-atomic-spawning.md

- [ ] **Line 50:** FAtomicSpawnParameters edit conditions reference nonexistent properties: TotalAmount uses bUseTotalAmount, MinAmountPerSpawner and bSnapToFloor use bUseMinAmountPerSpawner
- [ ] **Line 117:** ULimenAtomicSpawner::SpawnItem never passes SpawnParams to SpawnActor, so AdjustIfPossibleButAlwaysSpawn is not applied
- [ ] **Line 140:** ALimenAtomicSpawnerActor is declared without LIMENMANAGEDSPAWNS_API, so other modules cannot link against it

## limen-managed-spawns-system-dynamic-spawning.md

- [ ] **Line 85:** Wrapper_TrySpawn never spawns when MaxSpawnRetries is 0 (the default) or -1, although -1 is documented as retry until success
- [ ] **Line 89:** Wrapper_TrySpawn spawns after a failed GetSpawnTransform when ShouldSpawn returns true
- [ ] **Line 93:** Wrapper_TrySpawn loops forever when ShouldSpawn returns false while GetSpawnTransform succeeds
- [ ] **Line 101:** Wrapper_TrySpawn does not return after StopTimer at the cap, so it can spawn MaxSpawns + 1 actors

## limen-mirrors-system-scene-capture-mirror.md

- [ ] **Line 76:** ALimenSceneCaptureMirror::Tick assigns TextureTarget->SizeX/SizeY without UpdateResource(), so the render target GPU resource is not resized
- [ ] **Line 107:** ALimenSceneCaptureMirror::Tick strips MirrorMesh scale when computing the capture location but applies it as a relative location, so the parent scale is re-applied and scaled mirrors capture from the wrong position

## limen-modals-quickstart-modal-dialogs.md

- [ ] **Line 307:** a Widget Blueprint parented directly to ULimenGenericModalWidget hits the fatal PURE_VIRTUAL ModalParamsUpdated stub
- [ ] **Line 308:** ModalDismissed is documented as dismissing the modal but only broadcasts
- [ ] **Line 309:** FModalParams default Title is "ModalTile" (typo)

## limen-modals-system-modal-dialogs.md

- [ ] **Line 52:** FModalParams default Title is "ModalTile" (typo for "ModalTitle")
- [ ] **Line 97:** the ModalDismissed header comment says it "dismisses the modal", but the implementation only broadcasts OnModalResponseReceived
- [ ] **Line 136:** a Widget Blueprint parented directly to ULimenGenericModalWidget hits the fatal PURE_VIRTUAL ModalParamsUpdated stub when displayed; the hook has no Blueprint override

## limen-modular-puzzles-api-ulimen-puzzle-controller.md

- [ ] **Line 109:** Graph evaluation has no cycle detection; timer gates do not schedule reevaluation after their duration, and latched state has no reset call path.

## limen-modular-puzzles-api-ulimen-puzzle-mode-listener.md

- [ ] **Line 67:** SetPuzzleMode returns on an unchanged actor pointer before checking or updating the requested mode, preventing a same-actor mode change.

## limen-modular-puzzles-overview.md

- [ ] **Line 74:** LimenModularPuzzles.Build.cs lists CoreUObject and Engine as private dependencies although public headers include their headers.

## limen-modular-puzzles-system-puzzle-evaluation.md

- [ ] **Line 124:** ULimenPuzzleController has no tick or timer to re-evaluate TimerGate nodes, so a gate with Duration > 0 never fires from elapsed time alone.
- [ ] **Line 125:** ULimenPuzzleController::TimerGate applies Cooldown to re-evaluations of an already-true holding gate, so the output drops to false while inputs stay true.
- [ ] **Line 149:** ULimenPuzzleController registers bSolved as push-based but never calls MARK_PROPERTY_DIRTY_FROM_NAME when it changes.
- [ ] **Line 150:** ULimenPuzzleController does not enable component replication by default although it replicates bSolved.
- [ ] **Line 183:** ULimenPuzzleController::EvalCached has no cycle detection; a cyclic graph causes unbounded recursion.
- [ ] **Line 184:** ULimenPuzzleController::ResetTimerGate is private and unused, so latched timer gates cannot be reset during play.

## limen-modular-puzzles-system-puzzle-mode.md

- [ ] **Line 67:** ULimenPuzzleModeListener::SetPuzzleMode early-returns on actor equality only, so SetPuzzleMode(false, CurrentActor) does not leave puzzle mode.
- [ ] **Line 68:** ULimenPuzzleModeListener::SetPuzzleMode(true, nullptr) while active asserts in editor builds but silently enters an actor-less mode in other builds.
- [ ] **Line 77:** ULimenPuzzleModeListener can remain in puzzle mode after its puzzle actor is destroyed.

## limen-modular-settings-api-ulimen-combo-box-setting-entry.md

- [ ] **Line 169:** ClearSelection() does not clear SelectedOptionId; subsequent SetSelectedIndex() for the same ID exits early and may leave the control visually unselected.

## limen-modular-settings-api-ulimen-modular-setting-listener.md

- [ ] **Line 66:** Deactivate() adds another subsystem delegate binding instead of removing its existing binding, so deactivation does not unsubscribe and can accumulate callbacks.

## limen-modular-settings-api-ulimen-settings-list-widget.md

- [ ] **Line 82:** RebuildWidget() calls CreateWidget with GetCurrentPlayerController() without checking for a valid controller, then dereferences the result; building before player context is ready can fail.

## limen-modular-settings-api-ulimen-setting-widget.md

- [ ] **Line 72:** NativeConstruct() self-binding assigns SettingPtr and calls SettingBound(), but does not bind the setting delegates, so self-bound widgets receive no setting-change events.

## limen-modular-settings-api-ulimen-toggle-setting.md

- [ ] **Line 71:** ULimenToggleSetting does not override ULimenSetting::ApplySettingImplementation; applying it without a concrete C++ subclass implementation reaches the inherited PURE_VIRTUAL failure path.

## limen-modular-settings-overview.md

- [ ] **Line 99:** LimenSettingsTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in LimenCore.uplugin

## limen-modular-settings-system-settings-subsystem.md

- [ ] **Line 81:** PlayerControllerChanged and PawnChanged call ApplySetting, which commits and saves unapplied edits
- [ ] **Line 134:** ULimenModularSettingListener::Activate only binds when bReset is true
- [ ] **Line 135:** ULimenModularSettingListener::Deactivate calls AddUObject instead of removing the binding, and asserts when never bound
- [ ] **Line 136:** ULimenModularSettingListener::SettingsToListen is ignored
- [ ] **Line 137:** ULimenModularSettingListener::Activate dereferences the subsystem lookup result without a null check

## limen-modular-settings-system-settings-widgets.md

- [ ] **Line 56:** ULimenSettingsListWidget::RebuildWidget dereferences the CreateWidget result without a null check
- [ ] **Line 66:** ULimenSettingsListWidget::SettingEntries is not cleared on rebuild, so ResolveNavigation can dereference stale entries
- [ ] **Line 99:** ULimenSettingWidget::NativeConstruct auto-binding assigns SettingPtr directly, so no delegates are subscribed and typed references stay null
- [ ] **Line 117:** ULimenComboBoxSettingEntry::ClearSelection leaves SelectedOptionId set, so reselecting that id does not update the display
- [ ] **Line 122:** ULimenComboBoxSettingEntry::UpdateOrGenerateWidget relies on DefaultComboBoxContent, which is never assigned

## limen-modular-settings-system-setting-types.md

- [ ] **Line 65:** ULimenToggleSetting is instantiable but has no ApplySettingImplementation override, so initializing it hits PURE_VIRTUAL and is fatal
- [ ] **Line 117:** ULimenValueSetting::PostDataLoaded neither applies nor range-checks the loaded value, although the header says it validates it
- [ ] **Line 121:** ULimenSelectionSetting::PostDataLoaded drops the saved choice when CanEdit() returns false at load time and replaces it with the default
- [ ] **Line 125:** ULimenSelectionSetting::PostDataLoaded logs DefaultSelectionId instead of AppliedSelection when the saved id is not found
- [ ] **Line 185:** FSelectionSettingEntry ids are derived from localized display text, so saved selections can be lost after a culture change (affects ULimenToggleSetting)
- [ ] **Line 189:** ULimenToggleSetting::Set*EntryDescription does not update the matching entry in PossibleSelections

## limen-module-overview.md

- [ ] **Line 20:** public header LimenGameInstance.h exposes Engine/CoreUObject types, but Limen.Build.cs lists Engine and CoreUObject as private dependencies

## limen-notifications-api-ulimen-notification-widget.md

- [ ] **Line 100:** GetDelayTime ignores its InShowAnimation and InHideAnimation arguments and instead reads ShowAnimation and HideAnimation members.

## limen-notifications-system-hud-notifications.md

- [ ] **Line 72:** TryAssignPlayerController logs "Notifications won't be displayed" when no player controller is found, but QueueNotification continues to queue and broadcast anyway
- [ ] **Line 138:** ULimenNotificationWidget::GetDelayTime ignores InShowAnimation and InHideAnimation, and dereferences the ShowAnimation and HideAnimation members without a null check
- [ ] **Line 168:** with bIgnoreDuplicate=false, queueing the same FLimenNotification instance while it is active overwrites its timer handle without clearing the timer, so MaxConsecutiveNotifications can be exceeded
- [ ] **Line 174:** LimenNotifications public headers depend on CoreUObject, Engine, UMG and LimenWidgets, which are declared only in PrivateDependencyModuleNames

## limen-objectives-api-alimen-objective.md

- [ ] **Line 290:** No objective progress update path or OnObjectiveUpdated broadcast is implemented in this module.

## limen-objectives-api-ulimen-objective-component.md

- [ ] **Line 104:** UntrackObjective does not remove the objective's dynamic delegate bindings or broadcast OnObjectivesUntracked; LoadObjectives also skips event binding for loaded objectives.

## limen-objectives-overview.md

- [ ] **Line 55:** LimenObjectives.Build.cs lists LimenCore, LimenWidgets, UMG, Engine and CoreUObject as private dependencies although public headers include their types

## limen-objectives-system-objective-lifecycle.md

- [ ] **Line 132:** BindToPlayer and BindToCurrentPlayer accept a null pawn, but ALimenObjectivesManager::ObjectiveAdded does check(GetBoundPawn() != nullptr), so binding a manager-created objective without a pawn asserts
- [ ] **Line 140:** CompleteObjective called from ObjectiveStarted fires completion before the objective is tracked, and OnObjectiveAdded then broadcasts stale InProgress data
- [ ] **Line 190:** ALimenObjective never calls ObjectiveDataChanged or broadcasts OnObjectiveUpdated, and offers no way to update CurrentProgress or MaxProgress during play
- [ ] **Line 195:** ALimenObjectivesManager stores spawned objectives that fail CanStart and are destroyed, without validating them

## limen-objectives-system-objective-tracking.md

- [ ] **Line 47:** ULimenObjectiveComponent declares OnObjectivesUntracked but neither UntrackObjective nor ResetObjectives broadcasts it
- [ ] **Line 89:** ULimenObjectiveComponent::LoadObjectives does not bind OnObjectiveUpdated/OnObjectiveCompleted on the loaded objectives
- [ ] **Line 97:** UntrackObjective and ResetObjectives never remove the dynamic delegate bindings, although the header says UntrackObjective removes them
- [ ] **Line 98:** UntrackObjective and ResetObjectives call AActor::Reset() instead of ALimenObjective::ResetObjective()

## limen-online-chat-api-u-limen-chat-box.md

- [ ] **Line 48:** BindChatHandler dereferences Handler without a null check, and its lambda captures the widget without an unbind path, allowing a dangling callback after widget destruction.

## limen-online-chat-system-replicated-chat.md

- [ ] **Line 103:** FChatMessage per-item replication delegates cannot be bound on receiving clients. Items are created by replication with unbound delegates, and ChatMessages is private with no mutable accessor.
- [ ] **Line 113:** OnRep_ChatMessages broadcasts only Items.Last(). Messages that arrive in the same update are never notified, and if a later update adds only an older-timestamped item, the previous latest message is notified again.
- [ ] **Line 131:** ULimenChatBox::BindChatHandler binds a raw-this lambda with AddLambda, never removes it, and does not null-check Handler. A destroyed widget leaves a dangling listener.
- [ ] **Line 152:** FChatMessage forward-declares a nested FMessageArrayContainer that is distinct from the global container and never defined.

## limen-online-manager-api-u-limen-steam-online-manager.md

- [ ] **Line 68:** ShouldCreateSubsystem always returns false because the SteamAPI_Init check is commented out, preventing automatic subsystem creation.

## limen-online-manager-overview.md

- [ ] **Line 21:** ULimenSteamOnlineManager::ShouldCreateSubsystem always returns false (SteamAPI_Init() check is commented out); header says it returns true when Steam can be used
- [ ] **Line 57:** LimenOnlineManager public headers depend on CoreUObject, Engine and Steamworks, which Build.cs declares as private dependencies

## limen-online-manager-quickstart-steam-lobby-management.md

- [ ] **Line 45:** public headers need CoreUObject, Engine and Steamworks, but LimenOnlineManager.Build.cs declares them as private dependencies
- [ ] **Line 79:** ULimenSteamOnlineManager::ShouldCreateSubsystem always returns false
- [ ] **Line 237:** ConnectToGameServer only travels when the PlayerController already has an open net connection

## limen-online-manager-system-steam-lobby-management.md

- [ ] **Line 29:** ULimenSteamOnlineManager::ShouldCreateSubsystem always returns false; header says it returns true when Steam online services can be used
- [ ] **Line 112:** ConnectToGameServer only calls ClientTravel when the PlayerController already has an open net connection; a standalone client never travels and the 0.5s timer loops indefinitely
- [ ] **Line 142:** late joiners never receive the lobby game server ID because GetLobbyGameServer is never called in LobbyJoined
- [ ] **Line 143:** creating/joining a new lobby does not leave the previous Steam lobby; the create path can retain the previous CurrentLobbyGameServerID
- [ ] **Line 153:** FLimenOnlineUser::Avatar is never populated; avatar loading in GetLobbyParticipants is commented out

## limen-quickstart-runtime-foundations.md

- [ ] **Line 11:** public header LimenGameInstance.h exposes Engine/CoreUObject types, but Limen.Build.cs lists Engine and CoreUObject as private dependencies
- [ ] **Line 107:** LimenGameInstanceTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-save-system-api-f-actor-save-data.md

- [ ] **Line 158:** FActorSaveData captures ActorTransform but LoadData/LoadActorData never applies it to the target actor.

## limen-save-system-system-object-serialization.md

- [ ] **Line 80:** FActorSaveData::LoadActorData is documented to return true if loading succeeded but always returns true and ignores archive errors; LoadData also discards the result
- [ ] **Line 81:** FObjectSaveData stores DeterministicId but exposes no getter or comparison, so records cannot be matched to objects by identifier through the public API

## limen-save-system-system-save-indicator.md

- [ ] **Line 57:** ULimenSaveSubsystem::Initialize does not null-check the CreateWidget result before binding OnLimenAnimationFinished

## limen-save-system-system-slot-persistence.md

- [ ] **Line 60:** ULimenSaveSubsystem::Get is documented as returning the subsystem "if available" but dereferences a null World and asserts when there is no game instance

## limen-social-link-integration-api-f-social-link.md

- [ ] **Line 54:** The out-of-line default constructor is not exported with the struct, preventing consumer modules from default-constructing FSocialLink in modular builds.

## limen-social-link-integration-system-social-links.md

- [ ] **Line 106:** FSocialLink lacks LIMENSOCIALLINKINTEGRATION_API while its constructor is defined in the .cpp, so other modules cannot default-construct it in modular builds, which makes GetSocialLink impractical to call from external C++
- [ ] **Line 116:** ULimenSocialLinkSettings lacks the DefaultConfig specifier, so Project Settings edits to SocialLinks are saved to Saved/Config instead of Config/DefaultLimen.ini

## limen-storage-api-flimen-storage-subsystem.md

- [ ] **Line 278:** Static loading maps each record to the first eligible item of its exact class, preventing distinct same-class items from restoring independently.
- [ ] **Line 279:** Dynamic Load() does not clear existing items, so repeated loads can append duplicate restored objects.
- [ ] **Line 280:** A slot that loads but cannot cast to ULimenStorageSaveData is treated as absent and overwritten by an initial save.

## limen-storage-overview.md

- [ ] **Line 37:** LimenStorage.Build.cs keeps CoreUObject and Engine private although public headers expose their types; LimenSaveSystem is also listed twice
- [ ] **Line 67:** LimenStorageTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), but LimenCore.uplugin names 5.3

## limen-storage-system-item-storage.md

- [ ] **Line 92:** InitializeStorage overwrites an existing slot when LoadData returns null or a non-ULimenStorageSaveData object
- [ ] **Line 181:** Static load applies every record of a class to the first stored instance of that class
- [ ] **Line 182:** Dynamic Load() and repeated InitializeStorage() duplicate items already restored
- [ ] **Line 183:** ULimenLocalPlayerStorageSubsystem default SaveDataName ignores the local player, so all players share one slot

## limen-subtitles-api-udialogue-player-base.md

- [ ] **Line 108:** BeginDestroy tests whether the optional completion state is set, then checks the optional itself rather than its contained boolean value; this does not detect a session whose value remains false.

## limen-subtitles-api-ulimen-subtitle.md

- [ ] **Line 107:** SetSubtitleData replaces the strong table reference but never clears SubtitleRows; assigning a second table leaves pointers from the prior table in the sequence.
- [ ] **Line 108:** ShowCurrentSubtitle logs when CurrentCue is null but then dereferences CurrentCue to calculate CueDuration.

## limen-subtitles-api-ulimen-subtitle-display.md

- [ ] **Line 95:** AddSubtitle starts the cue sequence before adding the widget to ActiveSubtitles; if all cue completion happens synchronously (for example, a zero-duration final cue), the finish lambda removes nothing and the finished widget is then appended as active.

## limen-subtitles-system-dialogue-playback.md

- [ ] **Line 146:** UDialoguePlayerBase::BeginDestroy uses checkf(bHasFinished) on a TOptional<bool>, which tests IsSet() instead of the stored value, so the check never fires.

## limen-subtitles-system-subtitle-display.md

- [ ] **Line 104:** ULimenSubtitle::HideCurrentSubtitle and ShowCurrentSubtitle pass negative delays to SetTimer for overlapping cues or EndTime < StartTime, which stalls the sequence.
- [ ] **Line 105:** ULimenSubtitleDisplay::RemoveSubtitle does not remove the widget from ActiveSubtitles or from its parent.
- [ ] **Line 106:** ULimenSubtitleDisplay::AddSubtitle adds to ActiveSubtitles after StartDisplayingSubtitles, so a synchronously finished sequence is never removed from the list.
- [ ] **Line 107:** ULimenSubtitle::ShowCurrentSubtitle dereferences CurrentCue after detecting that it is null, and logs &RowName with %p.

## limen-system-runtime-foundations.md

- [ ] **Line 78:** public header LimenGameInstance.h exposes Engine/CoreUObject types, but Limen.Build.cs lists Engine and CoreUObject as private dependencies
- [ ] **Line 82:** LimenGameInstanceTests.cpp uses EAutomationTestFlags_ApplicationContextMask (UE 5.5+), which does not compile on the UE 5.3 named in Limen.uplugin

## limen-thread-pool-api-ulimen-thread-pool-subsystem.md

- [ ] **Line 136:** The worker's queued-job count excludes a job while ExecuteSlice is running, despite the header comment saying the count includes an active sliced job.

## limen-thread-pool-overview.md

- [ ] **Line 41:** public headers expose UObject and UGameInstanceSubsystem types, but CoreUObject and Engine are only private dependencies in LimenThreadPool.Build.cs

## limen-thread-pool-system-job-scheduling.md

- [ ] **Line 126:** a sliced job that returns false while the worker is stopping is dropped, but is still logged as "completed job"
- [ ] **Line 157:** FPoolWorker::Run decrements QueuedJobsCount before ExecuteSlice, so GetAvailableThread treats a busy worker as idle, although the QueuedJobsCount comment says the count includes an active sliced job

## limen-tools-api-a-limen-battery.md

- [ ] **Line 69:** ShouldLoadData() and ShouldSaveData() invert their superclass results; confirm whether the inverse behavior is intentional.

## limen-tools-overview.md

- [ ] **Line 61:** public header Attributes/LimenBatteryAttribute.h includes Attributes/LimenAttributeBase.h, but LimenAbilitySystem is only a private dependency in LimenTools.Build.cs

## limen-tools-system-battery.md

- [ ] **Line 69:** ALimenBattery::Capacity lacks the SaveGame specifier, so battery charge is lost when the battery actor is saved and restored

## limen-tools-system-tool-activation.md

- [ ] **Line 73:** restoring the SaveGame bIsActive flag does not call ToolActivated/ToolDeactivated or broadcast OnToolActiveStateChanged, so tool behavior does not match IsActive() after load
- [ ] **Line 74:** ALimenTool::BeginPlay calls ToolDeactivated() without clearing bIsActive when the tool is already active (activated or restored before BeginPlay)

## limen-triggers-overview.md

- [ ] **Line 41:** LimenTriggers public headers include LimenCore and LimenNotifications headers (and use CoreUObject and Engine types), but those modules are declared only in PrivateDependencyModuleNames

## limen-triggers-system-collision-triggers.md

- [ ] **Line 111:** LimenTrigger.h includes a LimenCore header and exposes CoreUObject/Engine types while LimenTriggers.Build.cs lists those modules only as private dependencies

## limen-triggers-system-notification-triggers.md

- [ ] **Line 108:** LimenNotificationTrigger.h includes a LimenNotifications header while LimenTriggers.Build.cs lists LimenNotifications only as a private dependency

## limen-upgrades-api-ulimen-credits-component.md

- [ ] **Line 64:** A negative floored deposit is converted to uint64 before addition, turning it into a large unsigned value instead of rejecting or subtracting it.
- [ ] **Line 102:** Assigning a negative int32 starting value to uint64 converts it to a very large unsigned balance.

## limen-upgrades-api-ulimen-upgrade-shop-component.md

- [ ] **Line 29:** RerollCost is editor-enabled only when bOnlyAllowSpecificQuantity is true, but RerollShop charges it regardless of that flag; it is also marked Replicated but omitted from GetLifetimeReplicatedProps().

## limen-upgrades-overview.md

- [ ] **Line 61:** LimenCore, Engine, CoreUObject and NetCore are declared as private dependencies although public headers include their headers

## limen-upgrades-system-credits.md

- [ ] **Line 55:** ULimenCreditsComponent::BeginPlay has no authority check, so a client overwrites an already replicated balance with its local StartingCredits
- [ ] **Line 71:** DepositCredits accepts negative amounts or a negative multiplier and can wrap the unsigned balance
- [ ] **Line 75:** A negative balance is stored in a uint64 and GetCreditsString prints it as a huge positive number

## limen-upgrades-system-upgrades.md

- [ ] **Line 93:** The multiplier history pairs start as (0, 0), so GetCost(0) and GetUpgradeValue(0) return 0 until the matching setter has been called
- [ ] **Line 137:** ProcessUpgrade relies on check() for eligibility; with checks disabled an ineligible purchase (no funds or max level) is still applied

## limen-upgrades-system-upgrade-shop.md

- [ ] **Line 101:** GenerateAvailableUpgrades changes the offers without broadcasting OnShopUpdated on the authority
- [ ] **Line 105:** RerollCost is declared Replicated but is not registered in GetLifetimeReplicatedProps
- [ ] **Line 109:** Rerolls is never incremented
- [ ] **Line 113:** RerollShop relies on check() for affordability; with checks disabled an unaffordable reroll still happens for free

## limen-weapons-api-a-limen-weapon.md

- [ ] **Line 631:** ImpactDistanceFalloffMultiplier is exposed, settable, and replicated but is not consumed by any LimenWeapons implementation to calculate distance-based damage falloff.
- [ ] **Line 632:** WeaponOwnerPawn is marked UPROPERTY(Replicated) but is not registered in GetLifetimeReplicatedProps, so this actor does not replicate that owner-pawn reference through its declared lifetime properties.

## limen-weapons-api-u-limen-line-trace-fire-method.md

- [ ] **Line 134:** The tracer multicast ignores its End argument and advances the effect along the full firing direction, so the rendered tracer can continue past the hitscan impact.

## limen-weapons-api-u-limen-procedural-recoil.md

- [ ] **Line 80:** ProcessRecoil only updates a random seed and never samples recoil ranges or applies/updates recoil rotations, so it does not produce a recoil impulse.

## limen-weapons-system-ammunition-and-reload.md

- [ ] **Line 90:** Multicast_ReloadStart/Multicast_ReloadCanceled return early for a locally controlled owner and nothing else calls ReloadStart/ReloadCancelled, so the local owner never gets OnWeaponReload or OnWeaponReloadCanceled
- [ ] **Line 109:** ALimenWeapon::BeginPlay overwrites replicated CurrentAmmo with InitialAmmo on clients

## limen-weapons-system-fire-methods.md

- [ ] **Line 26:** ULimenLineTraceFireMethod is declared in a public header without LIMENWEAPONS_API
- [ ] **Line 59:** ImpactDistanceFalloffMultiplier is exposed and replicated but never applied to damage
- [ ] **Line 78:** Multicast_SpawnBulletTracer ignores the GetFiringLocationAndDirection result and never uses its End parameter
- [ ] **Line 108:** ALimenWeapon never registers FireMethodObject as a replicated subobject

## limen-weapons-system-weapon-firing.md

- [ ] **Line 145:** ALimenWeapon::RecoilClass is never instantiated and ULimenProceduralRecoil::ProcessRecoil applies no recoil rotation
- [ ] **Line 151:** ALimenWeapon::Fire treats the fire-rate cooldown as end of fire, so StartWeaponFire/StopWeaponFire toggle every shot
- [ ] **Line 155:** ALimenWeapon::WeaponOwnerPawn is UPROPERTY(Replicated) but not registered in GetLifetimeReplicatedProps

## limen-widgets-api-fcrosshair-style-parameters.md

- [ ] **Line 23:** The configured CrosshairBrush is not used by SLimenCrosshair::OnPaint.
- [ ] **Line 24:** The configured CenterDotBrush is not used by SLimenCrosshair::OnPaint.

## limen-widgets-api-slimen-button.md

- [ ] **Line 77:** OnMouseLeave hides the hover/selected icon even when the button remains selected.

## limen-widgets-api-slimen-crosshair.md

- [ ] **Line 44:** OnPaint ignores CrosshairBrush and CenterDotBrush, so their configured draw/rounding settings are not applied.

## limen-widgets-api-slimen-slider.md

- [ ] **Line 27:** The bUserCanEditValue flag does not make the numeric value text read-only when false.
- [ ] **Line 54:** The bUserCanEditValue flag does not make the numeric value text read-only when false.
- [ ] **Line 100:** OnHover always sets the horizontal resize cursor, including for vertical slider orientation.
- [ ] **Line 117:** Keyboard-repeat value changes are reported with the MouseDrag input origin.
- [ ] **Line 128:** The bUserCanEditValue flag does not make the numeric value text read-only when false.
- [ ] **Line 128:** SLimenSlider::OnMoved computes a zero mouse delta in Drag mode by overwriting LastMousePosition before subtraction.
- [ ] **Line 128:** UpdateSliderPositionWithDelta divides vertical delta by widget width rather than height.

## limen-widgets-api-smouse-detector.md

- [ ] **Line 53:** Unhandled SMouseDetector drop events fall back to the base drag-over handler, not the base drop handler.

## limen-widgets-api-ulimen-button.md

- [ ] **Line 22:** OnButtonSelected is never wired to SLimenButton's OnSelectedStateChange, so this UMG delegate is not broadcast by selection changes.
- [ ] **Line 23:** OnButtonUnselected is never wired to SLimenButton's OnSelectedStateChange, so this UMG delegate is not broadcast by selection changes.

## limen-widgets-api-ulimen-centered-scroll-box.md

- [ ] **Line 24:** ULimenCenteredScrollBox is currently an empty UWidget subclass and does not implement scrolling or centered layout.

## limen-widgets-api-ulimen-crosshair.md

- [ ] **Line 34:** The UMG crosshair wrapper omits both brush properties when building the Slate style; SLimenCrosshair::OnPaint also uses a static brush instead.

## limen-widgets-api-ulimen-draggable-widget.md

- [ ] **Line 19:** The CustomWidget class property is editable only in Brush mode according to its EditCondition.
- [ ] **Line 33:** RebuildWidget dereferences the custom-widget instance without checking whether NewObject succeeded.

## limen-widgets-api-ulimen-label.md

- [ ] **Line 22:** ULimenLabel::RebuildWidget uses LabelValueHorizontalAlignment for the title slot.
- [ ] **Line 44:** ULimenLabel title setters are empty and have no effect.
- [ ] **Line 62:** The Blueprint-facing typed GetLabelValue overload ignores its requested class and returns the uncast instance.

## limen-widgets-api-ulimen-menu-wrapper-widget.md

- [ ] **Line 33:** ReturnToGame has no implementation, so calling it does not close the menu or change input mode.

## limen-widgets-api-ulimen-slider.md

- [ ] **Line 27:** The bUserCanEditValue flag does not make the numeric value text read-only when false.
- [ ] **Line 108:** SetUserCanEditValue changes the flag but does not reconstruct the slider's conditional input detector.
- [ ] **Line 108:** The bUserCanEditValue flag does not make the numeric value text read-only when false.

## limen-widgets-api-ulimen-tab-menu.md

- [ ] **Line 57:** ClearTabs dereferences TabInstance even for entries whose TabMenuClass was unset.
- [ ] **Line 80:** The tab menu's selection notifications depend on ULimenButton delegates that are not wired by ULimenButton::RebuildWidget.
- [ ] **Line 90:** SetupTabNavigation overwrites its initial first/last horizontal wraparound rules.

## limen-widgets-api-ulimen-text-label.md

- [ ] **Line 52:** SetLabelValueFont applies LabelTitleFont to ValueTextBlock instead of InValueFont/LabelValueFont.
- [ ] **Line 52:** SetLabelValuePadding writes LabelTitlePadding, leaving LabelValuePadding unchanged.

## limen-widgets-api-ulimen-widget.md

- [ ] **Line 117:** HideAndRemoveFromParent does not retain its removal callback when a visibility animation is already active.

## limen-widgets-system-buttons-and-tabs.md

- [ ] **Line 85:** ULimenButton never binds SLimenButton::OnSelectedStateChange, so ULimenButton::OnButtonSelected/OnButtonUnselected (and therefore ULimenTabMenu::OnButtonSelected/OnButtonUnselected) never broadcast.
- [ ] **Line 88:** SLimenButton::OnMouseLeave hides a hover-only icon even when the button is selected.
- [ ] **Line 91:** ULimenTabMenu::ClearTabs dereferences Data.TabInstance without a null check; a tab without TabMenuClass crashes it.
- [ ] **Line 94:** ULimenTabMenu::AddTab honors Index only in the Tabs array; the live button is always appended.
- [ ] **Line 97:** ULimenTabMenu::SetupTabNavigation overwrites its own wrap-around rules in the second loop.

## limen-widgets-system-display-widgets.md

- [ ] **Line 82:** ULimenCrosshair ignores CrosshairBrush and CenterDotBrush; OnPaint always uses an internal static box brush.
- [ ] **Line 88:** ULimenTextLabel::SetLabelValueFont applies LabelTitleFont to the value text block.
- [ ] **Line 91:** ULimenTextLabel::SetLabelValuePadding writes LabelTitlePadding instead of LabelValuePadding.
- [ ] **Line 94:** ULimenLabel::SetLabelTitle, SetLabelTitleFont, and SetLabelTitlePadding have empty bodies.
- [ ] **Line 97:** ULimenLabel::SetLabelValue does not replace the live Slate content, and a rebuild overwrites it when the LabelValue class is set.
- [ ] **Line 100:** ULimenLabel::GetLabelValue(TSubclassOf) ignores the Class argument.
- [ ] **Line 103:** ULimenLabel uses LabelValueHorizontalAlignment for the title slot; LabelTitleHorizontalAlignment is unused.
- [ ] **Line 108:** ULimenDraggableWidget::CustomWidget has EditCondition WidgetType==Brush, so it is disabled in CustomWidget mode.

## limen-widgets-system-player-bound-widgets.md

- [ ] **Line 92:** ULimenMenuWrapperWidget::NumChecks is a uint8 that increments on every bind and possession change; it wraps after 255 and raises OnWidgetInitialized again.
- [ ] **Line 106:** ULimenMenuWrapperWidget::OnWidgetInitialized_Implementation is not declared virtual, so a C++ subclass cannot override the BlueprintNativeEvent.

## limen-widgets-system-slider.md

- [ ] **Line 96:** SLimenSlider::OnMoved assigns LastMousePosition before subtracting it, so the Drag input method always gets a zero delta (and an inverted slider jumps in one direction only).
- [ ] **Line 99:** The SEditableText is never set read-only, so bUserCanEditValue == false does not block typed or keyboard edits.
- [ ] **Line 102:** SLimenSlider::SetUserCanEditValue only invalidates; it does not create or remove the mouse detector after construction.
- [ ] **Line 105:** SetValueInternal stores the previous raw value as CurrentFillPercent, so smooth interpolation starts from a wrong position for ranges other than 0..1.
- [ ] **Line 108:** Stopping a blink does not restore colors when no ValueColors range matches; the widgets keep BlinkColor.
- [ ] **Line 111:** SLimenSlider::ELimenSliderInput declares Undefined = 0 and Code = 0, so the two are indistinguishable.
- [ ] **Line 114:** SMouseDetector::OnDrop falls back to SCompoundWidget::OnDragOver instead of OnDrop.

## procedural-maps-api-alimen-procedural-map-builder.md

- [ ] **Line 386:** EndPlay retires map instances without calling StartDestroyingMap, so built content is not cleaned up by the base builder.
- [ ] **Line 387:** bEndingPlay is set by EndPlay and never reset, permanently blocking subsequent operations if the same builder instance begins play again.
- [ ] **Line 388:** A failed generation removes the map instance without a finish-load notification; LoadMap has already returned a valid ID and broadcast begin-load.
- [ ] **Line 389:** UnloadMap broadcasts before removal without marking an operation in flight, so a listener can re-enter unload and trigger duplicate completion notifications.

## procedural-maps-api-fprocedural-map-group.md

- [ ] **Line 38:** Duplicate GroupName values are not rejected; DoesMapExist can match a later group while LoadMap_Internal resolves the first matching group and indexes it with the requested index.

## procedural-maps-api-ulimen-map-algorithm.md

- [ ] **Line 113:** The asynchronous API documents game-thread completion, but invalid requests and thread-creation failure execute the callback inline on the caller thread.
- [ ] **Line 114:** CreateMap<T> uses CastChecked on a nullable synchronous result, so generation failure asserts instead of returning nullptr.

## procedural-maps-overview.md

- [ ] **Line 23:** ProceduralMaps public headers include CoreUObject, Engine and LimenCore headers, but those modules are only private dependencies in ProceduralMaps.Build.cs
- [ ] **Line 71:** ProceduralMaps tests use EAutomationTestFlags_ApplicationContextMask (UE 5.5+), but LimenProceduralGeneration.uplugin names 5.3

## procedural-maps-system-map-generation.md

- [ ] **Line 142:** ULimenMapAlgorithm::CreateMap<T> uses CastChecked, so a failed request asserts instead of returning nullptr as documented

## procedural-maps-system-map-lifecycle.md

- [ ] **Line 200:** LoadMap_Internal uses the first group with a matching name, while DoesMapExist accepts any matching group, so duplicate names can index GroupMaps out of range
- [ ] **Line 201:** ALimenProceduralMapBuilder never resets bEndingPlay or rebinds AlgorithmFinishDelegate, so it stays inert if play begins again
- [ ] **Line 202:** MapBeginBuild holds an FMapInstance& across SpawnActor; re-entrant LoadMap can reallocate MapInstances and leave it dangling
- [ ] **Line 203:** UnloadMap sets no pending-operation marker, so BuildMap from OnMapBeginUnload builds a map that is then removed without destroying its manager

## procedural-mesh-overview.md

- [ ] **Line 62:** Engine and CoreUObject are private dependencies of ProceduralMesh although its public headers expose their types.

## procedural-mesh-system-random-mesh-scattering.md

- [ ] **Line 89:** ULimenRandomMeshInstance::StartSpawningInstances does not check the result of LoadSynchronous before spawning.

