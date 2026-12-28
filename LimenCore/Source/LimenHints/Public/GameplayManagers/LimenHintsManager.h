// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Actors/LimenGameplayManager.h"
#include "LimenHintsManager.generated.h"


class ULimenHintWidget;
class ULimenHint;

UCLASS()
class LIMENHINTS_API ALimenHintsManager : public ALimenGameplayManager
{
	GENERATED_BODY()

public:
	/** @brief Creates a hint manager with default hint state. */
	ALimenHintsManager();
	/** @brief Releases active hint widgets when the manager leaves play. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	/** @brief Sets the widget class used to display managed hints. */
	void SetHintWidgetClass(const TSubclassOf<ULimenHintWidget>& InClass);
	/** @brief Loads and initializes the configured hint classes. */
	void InitializeHints();
	/** @brief Enables all managed hints. */
	void EnableHints();
	/** @brief Disables all managed hints. */
	void DisableHints();
	/** @brief Returns whether hints are currently enabled. */
	bool AreHintsEnabled() const;

	/** @brief Finds the managed hint of the requested class, if present. */
	template<typename HintClass>
	HintClass* GetHint() const
	{
		static_assert(std::is_base_of_v<ULimenHint, HintClass>);
		
		for (const TStrongObjectPtr<ULimenHint>& Hint : Hints)
		{
			if (HintClass* Test = Cast<HintClass>(Hint.Get()))
			{
				return Test;
			}
		}

		return nullptr;
	}
	
protected:
	/** Soft classes of hints managed by this actor. */
	UPROPERTY(EditAnywhere, Category="Limen")
	TArray<TSoftClassPtr<ULimenHint>> HintClasses;

	/** Loaded hint instances owned by this manager. */
	TArray<TStrongObjectPtr<ULimenHint>> Hints;
	
	/** Soft class of widgets used to display managed hints. */
	UPROPERTY(EditDefaultsOnly, Category="Limen")
	TSoftClassPtr<ULimenHintWidget> HintWidgetClass;
	
	/** Whether this manager currently permits hints to be shown. */
	bool bHintsEnabled;
};
