// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ShaderPipelineCache.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "LimenGameInstance.generated.h"


/**
 * @brief Base game instance for Limen games.
 * Provides typed lookup helpers for retrieving the game instance from a world.
 */
UCLASS()
class LIMEN_API ULimenGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:

	/**
	 * @brief Returns the world's game instance cast to the requested type.
	 * @tparam GameInstanceClass Expected game instance class, derived from UGameInstance.
	 * @param World World to query; an invalid world is safe to pass.
	 * @return The game instance cast to GameInstanceClass, or nullptr if unavailable or of another type.
	 */
	template<typename GameInstanceClass>
	static GameInstanceClass* GetGameInstance(UWorld* World)
	{
		static_assert(std::is_base_of_v<UGameInstance, GameInstanceClass>);
		if (!IsValid(World)) { return nullptr; }
		GameInstanceClass* GameInstancePtr = Cast<GameInstanceClass>(World->GetGameInstance());
		
		return IsValid(GameInstancePtr) ? GameInstancePtr : nullptr;
	}

	/** @brief Convenience overload returning the world's ULimenGameInstance, or nullptr if unavailable. */
	static ULimenGameInstance* GetGameInstance(UWorld* World);

protected:

private:
	
};
