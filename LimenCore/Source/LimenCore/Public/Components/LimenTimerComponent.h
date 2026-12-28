// Copyright FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LimenTimerComponent.generated.h"


/** @brief Delegate broadcast on timer start/stop; carries the timer component. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLimenTimerUpdate, ULimenTimerComponent*, Component);

/**
 * @brief Replicated wall-clock timer component that records when a timer started and ended.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LIMENCORE_API ULimenTimerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** @brief Sentinel timestamp representing an unset start or end time. */
	inline static const FDateTime InvalidTime = FDateTime(-1);

	/** @brief Broadcast when the timer starts. */
	UPROPERTY(BlueprintAssignable)
	FLimenTimerUpdate OnStart;
	/** @brief Broadcast when the timer stops. */
	UPROPERTY(BlueprintAssignable)
	FLimenTimerUpdate OnStop;

	/** @brief Initializes start and end times to InvalidTime. */
	ULimenTimerComponent();
	/** @brief Registers the replicated start/end properties. */
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	/** @brief Starts the timer on BeginPlay if it has not been started yet. */
	virtual void BeginPlay() override;

	/** @brief Resets both the start and end times to InvalidTime. */
	UFUNCTION(BlueprintCallable)
	void ResetTimer();
	/** @brief Records the current server time as the timer's start time and broadcasts OnStart. */
	UFUNCTION(BlueprintCallable)
	void StartTimer();
	/** @brief Records the current server time as the timer's end time and broadcasts OnStop. */
	UFUNCTION(BlueprintCallable)
	void StopTimer();
	/**
	 * @brief Returns the elapsed time between start and end.
	 * @return The timespan between the recorded times; zero if either is unset.
	 */
	UFUNCTION(BlueprintCallable)
	FTimespan GetCurrentTime() const;
	/** @brief Returns the recorded start time, or InvalidTime if never started. */
	UFUNCTION(BlueprintCallable)
	FDateTime GetStartTime() const;
	/**
	 * @brief Checks whether the timer is currently running.
	 * @return True if the timer has started but not stopped, false otherwise.
	 */
	UFUNCTION(BlueprintCallable)
	bool IsTimerActive() const;

protected:
	/** @brief RepNotify handler for Start; broadcasts OnStart on clients. */
	UFUNCTION()
	virtual void OnRep_Start();
	/** @brief RepNotify handler for End; broadcasts OnStop on clients. */
	UFUNCTION()
	virtual void OnRep_End();

private:
	/** @brief Server time when the timer was started. */
	UPROPERTY(ReplicatedUsing=OnRep_Start)
	FDateTime Start;
	/** @brief Server time when the timer was stopped. */
	UPROPERTY(ReplicatedUsing=OnRep_End)
	FDateTime End;
};
