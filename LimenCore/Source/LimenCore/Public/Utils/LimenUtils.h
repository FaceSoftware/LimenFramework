// Copyright © FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"





namespace Limen
{
	template<typename T>
	struct TAlwaysFalse : std::false_type {};
	
	template<typename... TArgs>
	class TLimenTickable
	{
		using FTickFunctorType = TFunction<bool(float, TArgs...)>;

	public:
		TLimenTickable() : bLazyIsTicking(false)
		{
			
		}

		~TLimenTickable()
		{
			Stop();
		}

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

		void Stop()
		{
			if (!IsTicking()) { return; }

			FWorldDelegates::OnWorldTickEnd.Remove(Handle);
			Handle.Reset();
		}

		bool IsTicking() const
		{
			bLazyIsTicking = Handle.IsValid();
			return bLazyIsTicking;
		}

		TLimenTickable& operator=(const FTickFunctorType& InFunctor)
		{
			Stop();
			Functor = InFunctor;
			Start();
			return *this;
		}

	private:
		FTickFunctorType Functor;
		TTuple<TDecay<TArgs>...> Args;
		FDelegateHandle Handle;
		mutable bool bLazyIsTicking;
	};

	namespace LevelSequence
	{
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
	
	namespace Process
	{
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
