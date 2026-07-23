// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeTypes.h"
#include "Perception/AIPerceptionComponent.h"
#include "LimenAIControllerBase.generated.h"


class UBehaviorTreeComponent;
class UBlackboardComponent;
struct FActorPerceptionUpdateInfo;
struct FAIStimulus;
class UAIPerceptionComponent;

UCLASS()
class LIMENGAMEFRAMEWORK_API ALimenAIControllerBase : public AAIController
{
	GENERATED_BODY()

public:
	using FPerceptionInstigatorId = int32;
	
	explicit ALimenAIControllerBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	virtual void PostInitializeComponents() override;

	UFUNCTION(BlueprintCallable)
	void ResumeBrainLogic(const FString& Reason);
	UFUNCTION(BlueprintCallable)
	void PauseBrainLogic(const FString& Reason);
	
	const FActorPerceptionUpdateInfo* GetMostRecentActiveStimulus() const;
	const FActorPerceptionUpdateInfo* GetMostRecentRememberedStimulus() const;
	
protected:
	UPROPERTY(EditDefaultsOnly, Category="Components")
	TObjectPtr<UBehaviorTreeComponent> BehaviorTreeComponent;
	UPROPERTY(EditDefaultsOnly, Category="Components")
	TObjectPtr<UBlackboardComponent> BlackboardComponent;
	UPROPERTY(EditDefaultsOnly, Category="Components")
	TObjectPtr<UAIPerceptionComponent> Perception;
	
	virtual void BeginPlay() override;
	
	UFUNCTION()
	virtual void TargetPerceptionInfoUpdated(const FActorPerceptionUpdateInfo& UpdateInfo);
	UFUNCTION()
	virtual void TargetPerceptionForgotten(AActor* Actor);
	
	const FActorPerceptionUpdateInfo& GetActorStimuliChecked(const AActor* Actor) const;
	const FActorPerceptionUpdateInfo* GetActorStimuli(const AActor* Actor) const;
	
	UBehaviorTree* GetBehaviourTree() const;

private:
	TOptional<FActorPerceptionUpdateInfo> MostRecentActiveStimulus;
	TMap<FPerceptionInstigatorId, FActorPerceptionUpdateInfo> ActiveStimuli;
	TOptional<FActorPerceptionUpdateInfo> MostRecentRememberedStimulus;
	TMap<FPerceptionInstigatorId, FActorPerceptionUpdateInfo> RememberedStimuli;
};
