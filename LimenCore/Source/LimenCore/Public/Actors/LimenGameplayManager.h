// Copyright Face Software. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "GameplayTagContainer.h"
#include "LimenGameplayManager.generated.h"


class AGameModeBase;

/**
 * @brief Base class for gameplay managers that own game-mode-scoped gameplay logic and actor registration.
 *
 * Represents a gameplay manager base class designed to manage gameplay logic and lifecycle interactions.
 *
 * This class provides a framework for creating and managing gameplay logic associated with a specific
 * game mode or context. It integrates core functionality like initialization, instance management,
 * and interaction with associated game modes. Derived classes should add game-specific logic,
 * using the provided virtual functions and Blueprint extension points.
 */
UCLASS(Abstract, Blueprintable)
class LIMENCORE_API ALimenGameplayManager : public AInfo
{
	GENERATED_BODY()

public:
	/**
	 * Retrieves a gameplay manager instance of the specified class from the given world context.
	 *
	 * This function searches the world associated with the provided context object for an actor
	 * of the specified gameplay manager class and returns it.
	 * If no matching instance is found, the function will return nullptr.
	 * 
	 * @warning Loops through all actors in the level. For an optimized version, see ALimenGameModeBase::GetManager.
	 *
	 * @param WorldContextObject The context object used to derive the world in which to search for the manager.
	 *                           Typically, this is a valid UObject with access to the game world.
	 * @param ManagerClass The class type of the gameplay manager to retrieve. Only one instance of this class
	 *                     can exist in the game world.
	 * @return A pointer to the gameplay manager instance of the specified class if found, otherwise nullptr.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Manager", meta=(WorldContext="WorldContextObject", DeterminesOutputType="ManagerClass"))
	static ALimenGameplayManager* GetGameplayManager(UObject* WorldContextObject, TSubclassOf<ALimenGameplayManager> ManagerClass);

	/**
	 * Retrieves an instance of the specified gameplay manager class for the given world context.
	 * This method ensures the provided manager class is derived from ALimenGameplayManager
	 * and returns the corresponding instance if found.
	 * 
	 * @warning Loops through all actors in the level. For an optimized version, see ALimenGameModeBase::GetManager.
	 *
	 * @param WorldContextObject The context object used to retrieve the world reference.
	 * Typically, this is an object that exists in the same world as the desired manager.
	 * @return A pointer to the specified gameplay manager class instance if it exists,
	 * or nullptr if no instance is found.
	 */
	/**
	 * @brief Typed convenience wrapper around the class-based GetGameplayManager overload.
	 * @tparam ManagerClass Gameplay manager type; must derive from ALimenGameplayManager.
	 * @param WorldContextObject Object used to resolve the world to search.
	 * @return The ManagerClass instance in the world, or nullptr if none exists.
	 */
	template<typename ManagerClass>
	static ManagerClass* GetGameplayManager(UObject* WorldContextObject)
	{
		static_assert(std::is_base_of_v<ALimenGameplayManager, ManagerClass>);
		return Cast<ManagerClass>(GetGameplayManager(WorldContextObject, ManagerClass::StaticClass()));
	}
	
	/** @brief Constructor. */
	explicit ALimenGameplayManager(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	/** @brief Collects actor registrations after all components have initialized. */
	virtual void PostInitializeComponents() override;

	/**
	 * @brief Associates a GameMode instance with this manager.
	 *
	 * Binds the specified GameMode instance to this gameplay manager.
	 * This method associates the provided GameModeBase instance with the manager,
	 * allowing the manager to interact with and manage gameplay logic related to the GameMode.
	 *
	 * @param InGameMode A pointer to the GameModeBase instance to bind to this manager.
	 *                   This can be used to access or link the manager's functionality with the game mode logic.
	 */
	void BindGameMode(AGameModeBase* InGameMode);
	/**
	 * @brief Notifies the manager that an actor with the given registration tag has entered the world.
	 * @param Id Registration tag identifying which callback should handle the actor.
	 * @param Actor The registered actor instance.
	 */
	virtual void NotifyActorRegistry(const FGameplayTag& Id, AActor* Actor);

	/**
	 * @brief Whether the manager completed initialization and is ready to run its logic.
	 *
	 * Checks whether the gameplay manager has been initialized.
	 *
	 * This method verifies if the manager has completed its initialization process
	 * and is ready to perform its functionality. It can be used to ensure preconditions
	 * are met before interacting with or relying on the manager's logic.
	 *
	 * @return True if the manager has been initialized, otherwise false.
	 */
	bool HasInitialized() const;

protected:
	/**
	 * @brief Returns the GameMode bound to this manager via BindGameMode.
	 *
	 * Retrieves the GameMode associated with this Gameplay Manager.
	 * This function returns a pointer to the GameModeBase instance that is currently associated with this manager.
	 *
	 * @return A weak pointer to the GameModeBase instance, if available. If no GameMode is associated, it returns nullptr.
	 */
	UFUNCTION(BlueprintCallable, Category="Limen|Manager")
	AGameModeBase* GetGameMode() const;
	
	/**
	 * @brief Typed convenience wrapper around GetGameMode().
	 * @tparam T Game mode type; must derive from AGameModeBase.
	 * @return The bound game mode cast to T, or nullptr if unavailable or of a different type.
	 */
	template<typename T>
	T* GetGameMode() const
	{
		static_assert(TIsDerivedFrom<T, AGameModeBase>::IsDerived);
		return Cast<T>(GetGameMode());
	}
	
	/**
	 * @brief Fills OutRegistrations with callbacks invoked when registered actors enter the world.
	 * Derived classes override this to declare which actors they care about, keyed by registration tag.
	 * @param OutRegistrations Map of registration tag to the callback handling actors with that tag.
	 */
	virtual void RegisterActors(TMap<FGameplayTag, TFunction<void(AActor*)>>& OutRegistrations);

	/**
	 * @brief Registers (or replaces) the callback invoked for actors carrying the given registration tag.
	 * @param Id Registration tag identifying the callback.
	 * @param RegistrationFunction Callback executed with the registered actor.
	 */
	void AddOrReplaceRegistration(const FGameplayTag& Id, const TFunction<void(AActor*)>& RegistrationFunction);
	/**
	 * @brief Typed overload of AddOrReplaceRegistration that casts the actor to T before invoking the callback.
	 * @tparam T Expected actor type; the cast result may be nullptr if the actor is not of this type.
	 * @param Id Registration tag identifying the callback.
	 * @param RegistrationFunction Callback executed with the cast actor.
	 */
	template<typename T>
	void AddOrReplaceRegistration(const FGameplayTag& Id, const TFunction<void(T*)>& RegistrationFunction)
	{
		AddOrReplaceRegistration(Id, [RegistrationFunction](AActor* Actor)
		{
			if (RegistrationFunction)
			{
				T* Instance = Cast<T>(Actor);
				RegistrationFunction(Instance);
			}
		});
	}
	/**
	 * @brief Registers a callback that stores the matching actor into OutPtr as a weak pointer.
	 * @tparam T Expected actor type; the stored pointer holds the cast result (may be null).
	 * @param Id Registration tag identifying the callback.
	 * @param OutPtr Weak pointer receiving the registered actor instance.
	 */
	template<typename T>
	void AddOrReplaceRegistration(const FGameplayTag& Id, TWeakObjectPtr<T>* OutPtr)
	{
		AddOrReplaceRegistration(Id, [OutPtr] (AActor* Actor)
		{
			if (LIKELY(OutPtr))
			{
				*OutPtr = TWeakObjectPtr<T>(Cast<T>(Actor));
			}
		});
	}
	/**
	 * @brief Registers a member function of Object as the callback for actors carrying the given tag.
	 * @tparam RegisteredActorType Expected actor type passed to the member function.
	 * @tparam ObjectType Type owning the member function.
	 * @param Id Registration tag identifying the callback.
	 * @param Object Instance whose member function is invoked.
	 * @param RegistrationFunction Member function receiving the cast actor.
	 */
	template<typename RegisteredActorType, typename ObjectType>
	void AddOrReplaceRegistration(const FGameplayTag& Id, ObjectType* Object, TMemFunPtrType<false, ObjectType, void(RegisteredActorType*)>::Type RegistrationFunction)
	{
		AddOrReplaceRegistration(Id, [Object, RegistrationFunction] (AActor* Actor)
		{
			if (LIKELY(Object && RegistrationFunction))
			{
				(Object->*RegistrationFunction)(Cast<RegisteredActorType>(Actor));
			}
		});
	}

	/**
	 * @brief Entry point for manager startup logic; override in derived classes.
	 *
	 * Starts the gameplay manager logic. This is a virtual method intended to be overridden by derived classes
	 * to implement specific initialization or start-up functionality for the manager.
	 *
	 * By default, this method is invoked during the GameMode's `BeginPlay` lifecycle, provided the manager passes
	 * the checks defined in the `CanStart()` method. For example, ensuring that only one instance of the manager
	 * exists, and the world context is valid and in a game state. This method is a central entry point for
	 * manager functionality initialization.
	 *
	 * In derived classes, ensure to call the superclass's `Start()` implementation if additional setup
	 * behavior is desired, or override entirely for specialized functionality. Blueprint implementation
	 * hooks should also be considered, such as `BP_Start` for Blueprint necessary logic on start.
	 *
	 * This method ensures that the manager is correctly initialized and sets the internal state indicating its readiness.
	 */
	virtual void Start();
	/**
	 * @brief Whether this manager is allowed to start (single instance, valid game world).
	 *
	 * Determines whether this instance of the gameplay manager can start.
	 *
	 * A manager can start only if there is exactly one instance of its class in the world,
	 * the world context is valid, and the world is a game world.
	 *
	 * @return True if the manager can start, otherwise false.
	 */
	virtual bool CanStart() const;

	/**
	 * @brief Blueprint event fired after the manager initialized and Start() ran.
	 *
	 * Blueprint event triggered when the gameplay manager is initialized and its logic has started.
	 *
	 * This event is called after the manager successfully passes the checks defined in `CanStart()` and
	 * the `Start()` function is executed. Derived classes or Blueprint implementations can use this
	 * event to execute additional initialization or gameplay-specific logic.
	 *
	 * To override this behavior in Blueprint, implement the event logic in the Blueprint class
	 * inheriting from `ALimenGameplayManager`.
	 *
	 * This function is intended for Blueprint-specific logic and should not be used for critical
	 * C++-level logic that requires guarantees of execution.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category="Limen|Manager", meta=(DisplayName="On Manager Initialized"))
	void BP_Start();

private:
	/** @brief Callbacks invoked by NotifyActorRegistry, keyed by registration tag. */
	TMap<FGameplayTag, TFunction<void(AActor*)>> ActorsRegistrations;
	/** @brief Weak reference to the game mode bound via BindGameMode. */
	TWeakObjectPtr<AGameModeBase> GameModeWeakPtr;

	/** @brief Whether PostInitializeComponents completed successfully. */
	bool bHasInitialized;

	/**
	 * @brief Collects every manager instance of the given class in the world.
	 *
	 * Retrieves a list of gameplay manager instances of a specified class within a given world.
	 *
	 * This method searches for and collects all instances of the specified gameplay manager class
	 * present in the provided world. It is used to identify and return gameplay managers that match
	 * the desired criteria.
	 *
	 * @param World The world context in which to search for gameplay manager instances.
	 * @param ManagerClass The class type of gameplay managers to search for.
	 * @return An array of gameplay manager instances matching the specified class within the given world.
	 */
	static TArray<ALimenGameplayManager*> GetGameplayManagers(const UWorld* World, const TSubclassOf<ALimenGameplayManager>& ManagerClass);
};
