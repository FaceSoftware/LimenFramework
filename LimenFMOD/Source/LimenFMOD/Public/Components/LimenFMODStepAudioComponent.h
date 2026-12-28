// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenFMODAudioComponent.h"
#include "LimenFMODStepAudioComponent.generated.h"


class UCharacterMovementComponent;

USTRUCT(BlueprintType)
/** Associates a physical material with the FMOD event used for its footsteps. */
struct LIMENFMOD_API FLimenFMODStepAudioData
{
	GENERATED_BODY()
	
	/** Physical material used to select this footstep entry. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TSoftObjectPtr<UPhysicalMaterial> PhysicalMaterial;
	
	/** FMOD event played for the matching physical material. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TObjectPtr<UFMODEvent> StepsAudio;

	/** Compares footstep entries by physical material. */
	bool operator==(const FLimenFMODStepAudioData& Other) const
	{
		return PhysicalMaterial == Other.PhysicalMaterial;
	}
};

/** Hashes a footstep entry by its physical material. */
[[nodiscard]] static UE_FORCEINLINE_HINT uint32 GetTypeHash(const FLimenFMODStepAudioData& Data)
{
	return Data.PhysicalMaterial.GetPtrTypeHash();
}


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
/** Plays configured FMOD events as a character traverses physical materials. */
class LIMENFMOD_API ULimenFMODStepAudioComponent : public ULimenFMODAudioComponent
{
	GENERATED_BODY()

public:
	/** Initializes step spacing and ticking. */
	ULimenFMODStepAudioComponent();
	/** Caches the owning character's movement component and initial foot position. */
	virtual void BeginPlay() override;
	/** Accumulates traveled distance and plays the matching step event when due. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** Resets traveled distance and enables step processing. */
	virtual void Activate(bool bReset = false) override;
	/** Stops step playback and disables step processing. */
	virtual void Deactivate() override;
	
protected:
	/** Physical-material-to-event mappings available to this component. */
	UPROPERTY(EditDefaultsOnly, Category="Step Audio Component")
	TSet<FLimenFMODStepAudioData> SoundSettingsList;
	/** Distance traveled between consecutive step events, in Unreal units. */
	UPROPERTY(EditDefaultsOnly, Category="Step Audio Component", meta=(ClampMin="0"))
	float DistanceBetweenSteps;
	
	/** Character movement component supplying position and floor information. */
	TWeakObjectPtr<UCharacterMovementComponent> MovementComponent;
	
	/** Updates the distance accumulator and reports whether a step event is due. */
	virtual bool ShouldPlayStepAudio() const;
	/** Returns the physical material beneath the character. */
	virtual UPhysicalMaterial* GetFloorMaterial() const;
	/** Finds the configured FMOD event for a physical material, if any. */
	virtual UFMODEvent* FindFloorMaterialAudio(UPhysicalMaterial* Material) const;

private:
	friend class FLimenFMODStepDistanceTest;
	friend class FLimenFMODMaterialLookupTest;

	/** Distance traveled toward the next step event. */
	mutable double DistanceAccumulator;
	/** Previous foot position, retaining its movement base context. */
	mutable FBasedPosition LastBasedPosition;
};
