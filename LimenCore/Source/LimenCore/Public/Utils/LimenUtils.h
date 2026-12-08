// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"





/** @brief General-purpose Limen utility types and helpers. */
namespace Limen
{
	/** @brief Helper trait that is always false; used to trigger static_assert on unsupported types. */
	template<typename T>
	struct TAlwaysFalse : std::false_type {};
	
	/**
	 * @brief Binds a tick functor to the world tick delegate so it runs every frame until it returns true.
	 * @tparam TArgs Extra argument types forwarded to the functor after DeltaSeconds.
	 */
	template<typename... TArgs>
	class TLimenTickable
	{
		using FTickFunctorType = TFunction<bool(float, TArgs...)>;

	public:
		/** @brief Default constructor; not ticking. */
		TLimenTickable() : bLazyIsTicking(false)
		{
			
		}

		/** @brief Destructor; stops ticking if still active. */
		~TLimenTickable()
		{
			Stop();
		}

		/** @brief Starts invoking the functor on every world tick end, if not already ticking. */
		void Start()
		{
			if (IsTicking()) return;

			Handle = FWorldDelegates::OnWorldTickEnd.AddLambda([this](UWorld* World, ELevelTick, float DeltaSeconds)
			{
				if (!Functor) return;

				const bool bDone = std::apply([this, DeltaSeconds] <typename... T0>(T0&&... UnpackedArgs)
					{
						return Functor(DeltaSeconds, Forward<T0>(UnpackedArgs)...);
					}
					, Args);

				if (bDone) Stop();
			});
		}

		/** @brief Stops invoking the functor and removes the tick delegate binding. */
		void Stop()
		{
			if (!IsTicking()) { return; }

			FWorldDelegates::OnWorldTickEnd.Remove(Handle);
			Handle.Reset();
		}

		/** @return True if the tick delegate is currently bound. */
		bool IsTicking() const
		{
			bLazyIsTicking = Handle.IsValid();
			return bLazyIsTicking;
		}

		/**
		 * @brief Replaces the tick functor, restarting ticking with the new function.
		 * @param InFunctor Functor returning true when the tick sequence is done.
		 * @return Reference to this instance for chaining.
		 */
		TLimenTickable& operator=(const FTickFunctorType& InFunctor)
		{
			Stop();
			Functor = InFunctor;
			Start();
			return *this;
		}

	private:
		/** @brief The per-tick function invoked with DeltaSeconds and Args. */
		FTickFunctorType Functor;
		/** @brief Extra arguments forwarded to the functor on every tick. */
		TTuple<TDecay<TArgs>...> Args;
		/** @brief Handle of the OnWorldTickEnd delegate binding. */
		FDelegateHandle Handle;
		/** @brief Cached ticking state, refreshed by IsTicking(). */
		mutable bool bLazyIsTicking;
	};

	/** @brief Helpers for spawning and configuring level sequence players. */
	namespace LevelSequence
	{
		/**
		 * @brief Spawns a transient level sequence actor with custom instance data and returns its player.
		 * @warning Marked as broken via static_assert ("DO NOT USE THIS FUNCTION"); does not achieve the desired result.
		 * @param WorldContextObject Object used to resolve the world.
		 * @param InLevelSequence The sequence to play; null yields nullptr.
		 * @param InInstanceData Instance data assigned to the spawned actor.
		 * @param Settings Playback settings applied to the actor and its player.
		 * @param OutActor Receives the spawned level sequence actor.
		 * @return The sequence player, or nullptr if the sequence or world is invalid.
		 */
		static ULevelSequencePlayer* CreateLevelSequencePlayerWithInstanceData(const UObject* WorldContextObject, ULevelSequence* InLevelSequence, UObject* InInstanceData, FMovieSceneSequencePlaybackSettings Settings, ALevelSequenceActor*& OutActor)
		{
			static_assert(true, "DO NOT USE THIS FUNCTION -> Does not achieve desired result");
			if (InLevelSequence == nullptr)
			{
				return nullptr;
			}

			UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
			if (World == nullptr || World->bIsTearingDown)
			{
				return nullptr;
			}

			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnParams.ObjectFlags |= RF_Transient;
			SpawnParams.bAllowDuringConstructionScript = true;

			// Defer construction for autoplay so that BeginPlay() is called
			SpawnParams.bDeferConstruction = true;

			ALevelSequenceActor* Actor = World->SpawnActor<ALevelSequenceActor>(SpawnParams);

			Actor->PlaybackSettings = Settings;
			Actor->GetSequencePlayer()->SetPlaybackSettings(Settings);

			Actor->SetSequence(InLevelSequence);
			
			Actor->bOverrideInstanceData = true;
			Actor->DefaultInstanceData = InInstanceData;
		
			Actor->InitializePlayer();

			const auto* InstanceData = Cast<UDefaultLevelSequenceInstanceData>(Actor->DefaultInstanceData.Get());
			const FTransform DefaultTransform = InstanceData ? InstanceData->NativeGetTransformOrigin() : FTransform::Identity;
			Actor->FinishSpawning(DefaultTransform);

			OutActor = Actor;

			return Actor->GetSequencePlayer();
		}
	}
	
	/** @brief Helpers for restarting the running application. */
	namespace Process
	{
		/** @brief Spawns a new instance of the current executable with the same command line, then exits immediately. */
		inline void RestartApplication()
		{
			// 1. Get the path to the current running executable
			const FString ExecutablePath = FPlatformProcess::ExecutablePath();

			// 2. Get the command-line parameters the process was launched with
			const FString Params = FCommandLine::Get();

			// 3. Spawn a new process instance
			FPlatformProcess::CreateProc(
				*ExecutablePath,
				*Params,
				true,
				false,
				false,
				nullptr,
				0,
				nullptr,
				nullptr
			);
			
			// 4. Request the current process to exit immediately
			FGenericPlatformMisc::RequestExit(false);
		}

		/**
		 * @brief Restarts the application after a delay using a platform shell (PowerShell on Windows, /bin/sh elsewhere).
		 * @param DelayInSeconds Delay before relaunching; clamped to at least 1 second.
		 */
		inline void RestartApplicationWithDelay(const float DelayInSeconds)
		{
			const FString ExecutablePath = FPlatformProcess::ExecutablePath();
			const FString Params = FCommandLine::Get();
			const int32 DelaySec = FMath::Max(1, FMath::CeilToInt(DelayInSeconds));
			FString Command;
			FString URL;

#if PLATFORM_WINDOWS
			
			URL = TEXT("powershell.exe");
			Command = FString::Printf(TEXT("-NoProfile -ExecutionPolicy Bypass -Command \"Start-Sleep -Seconds %d; Start-Process -FilePath '%s' -ArgumentList '%s'\""),
				DelaySec,
				*ExecutablePath,
				*Params
			);
			
#elif PLATFORM_MAC || PLATFORM_LINUX || PLATFORM_UNIX
			
			URL = TEXT("/bin/sh");
			Command = FString::Printf(
				TEXT("-c \"sleep %d && '%s' %s\""),
				DelaySec,
				*ExecutablePath,
				*Params
			);
			
#endif
			
			FPlatformProcess::CreateProc(
				*URL,
				*Command,
				true,
				true,
				true,
				nullptr,
				0,
				nullptr,
				nullptr
			);
			
			FGenericPlatformMisc::RequestExit(false);
		}
	}
}
