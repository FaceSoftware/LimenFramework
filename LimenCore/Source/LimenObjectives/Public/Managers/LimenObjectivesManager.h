// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LimenObjective.h"
#include "Actors/LimenGameplayManager.h"
#include "LimenObjectivesManager.generated.h"


struct FObjectiveData;

UCLASS()
class LIMENOBJECTIVES_API ALimenObjectivesManager : public ALimenGameplayManager
{
	GENERATED_BODY()

public:
	/** @brief Delegate broadcast after the objectives manager has initialized. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FObjectivesManagerInit, ALimenObjectivesManager* /* ObjectivesManager */);

	/** @brief Notifies listeners that this manager has initialized. */
	FObjectivesManagerInit OnInitialized;
	
	/** @brief Creates the objectives manager. */
	ALimenObjectivesManager();
	/** @brief Starts the manager and initializes its configured objectives. */
	virtual void Start() override;

	/** @brief Loads the specified objectives for a player and returns their instances. */
	TArray<ALimenObjective*> LoadObjectivesForPlayer(APlayerController* Controller, APawn* Pawn, const TArray<TSubclassOf<ALimenObjective>>& InObjectives) const;
	/** @brief Gets the objective instances applicable to a player. */
	TArray<ALimenObjective*> GetObjectivesForPlayer(const APlayerController* Controller, const APawn* Pawn) const;
	/** @brief Gets all objective instances owned by this manager. */
	const TArray<ALimenObjective*>& GetObjectivesInstances() const;

	/** @brief Finds the first objective instance of the requested class, or null if none exists. */
	template<typename ObjectiveClass>
	ObjectiveClass* FindObjective() const
	{
		static_assert(std::is_base_of_v<ALimenObjective, ObjectiveClass>);
		for (ALimenObjective* Objective : ObjectiveInstances)
		{
			if (Objective->IsA<ObjectiveClass>())
			{
				return Objective;
			}
		}
		return nullptr;
	}

	/** @brief Finds the first objective instance matching a class, or null if none exists. */
	ALimenObjective* FindObjective(const TSubclassOf<ALimenObjective>& ObjectiveClass) const;
	
private:
	/** @brief Objective classes created and managed by this manager. */
	UPROPERTY(EditDefaultsOnly, Category="Limen|Setup")
	TArray<TSubclassOf<ALimenObjective>> ObjectivesClassList;
	/** @brief Runtime instances of the configured objectives. */
	UPROPERTY()
	TArray<ALimenObjective*> ObjectiveInstances;

	/** @brief Handles an objective being added to a player. */
	UFUNCTION()
	void ObjectiveAdded(ALimenObjective* Objective, const FObjectiveData& Data);
};
