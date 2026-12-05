// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenFMODAudioComponent.h"
#include "LimenFMODStepAudioComponent.generated.h"


class UCharacterMovementComponent;

USTRUCT(BlueprintType)
struct LIMENFMOD_API FLimenFMODStepAudioData
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, Category="Limen")
	TSoftObjectPtr<UPhysicalMaterial> PhysicalMaterial;
	
	UPROPERTY(EditAnywhere, Category="Limen")
	TObjectPtr<UFMODEvent> StepsAudio;
	
	bool operator==(const FLimenFMODStepAudioData& Other) const
	{
		return PhysicalMaterial == Other.PhysicalMaterial;
	}
};

[[nodiscard]] static UE_FORCEINLINE_HINT uint32 GetTypeHash(const FLimenFMODStepAudioData& Data)
{
	return Data.PhysicalMaterial.GetPtrTypeHash();
}


UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENFMOD_API ULimenFMODStepAudioComponent : public ULimenFMODAudioComponent
{
	GENERATED_BODY()

public:
	ULimenFMODStepAudioComponent();
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void Activate(bool bReset = false) override;
	virtual void Deactivate() override;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Step Audio Component")
	TSet<FLimenFMODStepAudioData> SoundSettingsList;
	UPROPERTY(EditDefaultsOnly, Category="Step Audio Component", meta=(ClampMin="0"))
	float DistanceBetweenSteps;
	
	TWeakObjectPtr<UCharacterMovementComponent> MovementComponent;
	
	virtual bool ShouldPlayStepAudio() const;
	virtual UPhysicalMaterial* GetFloorMaterial() const;
	virtual UFMODEvent* FindFloorMaterialAudio(UPhysicalMaterial* Material) const;

private:
	friend class FLimenFMODStepDistanceTest;
	friend class FLimenFMODMaterialLookupTest;

	mutable double DistanceAccumulator;
	mutable FBasedPosition LastBasedPosition;
};
