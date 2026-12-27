# Core Utilities

 | |
 :--- | :--- |
 **Module** | `LimenCore` |
 **Entry Point** | `ULimenCoreStatics`, `FLimenCoreModule` |
 **Dependencies** | `LimenCore` (public: `Engine`, `RenderCore`, `LevelSequence`; private, used internally: `EngineSettings`, `NavigationSystem`) |

## Overview & Problem Solved

A collection of general-purpose facilities shared across the framework: logging, Blueprint helper functions, header-only C++ utilities, material parameter and scalability types, a soft pointer wrapper, shared constants, and the module startup code. The parts are independent of each other; use only what you need.

## Architecture & Key Components

 Type | Role |
 :--- | :--- |
 `ULimenCoreStatics` | Exported Blueprint function library: logging, time, actor lookup, world type, navigation, project settings, packet loss. |
 `LimenLog` (free functions) | Two C++ overloads in `BlueprintLibraries/LimenCoreStatics.h` that forward to the library. |
 `LogLimen`, `LogLimenCore`, `LIMEN_LOG`, `STATIC_LIMEN_LOG` | Log categories and macros in `LogMacros/LimenLogMacros.h`. |
 `Limen::TLimenTickable` | Runs a functor on world tick end until it returns `true`. |
 `Limen::Process` | `RestartApplication`, `RestartApplicationWithDelay`. |
 `Limen::LevelSequence` | `CreateLevelSequencePlayerWithInstanceData`, documented in source as broken. |
 `Limen::TAlwaysFalse` | Dependent-false trait for `static_assert`. |
 `FLimenMaterialParameter`, `FLimenMaterialParameterList` | Named scalar, vector or texture values applied to a dynamic material. Exported. |
 `ULimenMaterialParameterHelper` | Blueprint setters for a material parameter. Not exported. |
 `FLimenDynamicParameter`, `EDynamicParameterType` | Plain descriptor: ID, display name, type, string default. Exported struct, data only. |
 `FBPQualityLevels`, `EBPQualityLevel` | Editable mirror of `Scalability::FQualityLevels`. Inline only, not exported. |
 `FLimenSoftObjectPtr` | `USTRUCT` soft pointer that keeps a strong reference after loading. Exported. |
 `ErrorInformation`, `LimenThreading` | Message colors and durations, thread exit codes. |
 `FPair`, `ELogType`, `EMinimalWorldTypes`, `ELimenComparisonOperator` | Small Blueprint types declared with the statics. `ELimenComparisonOperator` is only declared here; no evaluation function accompanies it. |
 `FLimenCoreModule` | Shader directory mapping and automation test cleanup. |

`LimenUtils.cpp`, `LimenSoftObjectPtr.cpp`, `LimenLogMacros.cpp` and `GlobalInfo.cpp` contain no logic.

### ULimenCoreStatics

 Function | Behavior from the implementation |
 :--- | :--- |
 `LimenLog(Caller, Text, Verbosity, bPrintToScreen, Key)` | Writes to `LogLimen` as `Instance Name(Class): Text`. Outside Shipping, optionally prints `ClassName: Text` on screen: green 5 s (Log), yellow 10 s (Warning), red 10 s (Error). `ELogType::None` hits `checkNoEntry`. `Caller` must not be null. |
 `StaticLimenLog(FunctionName, ...)` | Same, formatted `Static Log (FunctionName): Text`; prints through `GWorld`. |
 `IsGamePlayingInEditor` | Returns the compile-time `WITH_EDITOR` value. It is also true in editor worlds and `-game` runs of an editor build, so it does not mean "PIE". |
 `SetDynamicGlobalIlluminationMethod`, `SetReflectionMethod` | Assign the value in `Volume->Settings`. No null check, and the `bOverride_` flag is not set. |
 `GetCurrentTime` | Local time as `HH:MM:SS`. |
 `GetCurrentDate` | English `Month Dth, YYYY`, not localized. |
 `GetActorWithName`, `GetActorWithTag` | Linear search over all actors; first match or `nullptr`. Name means `GetName()`, not the editor label. Invalid world context asserts. |
 `GetWorldType` | Maps `EWorldType` to `EMinimalWorldTypes`. Invalid world context asserts. |
 `AreLocationsReachableByNavigation` | Synchronous path find; `true` only for a valid, non-partial path. `false` without a navigation system. |
 `GetGameDefaultMap` | `UGameMapsSettings::GetGameDefaultMap()`. |
 `GetGameTransitionMap` | Only the asset name of the transition map, not its path. |
 `SetCharacterAtIndex` | Copies `String` and replaces one character with `Char[0]`. Returns `false` and leaves `OutString` untouched for a bad index or empty `Char`. |
 `GetProjectTitle`, `GetProjectVersion`, `GetCopyrightNotice` | Read `ProjectName`, `ProjectVersion`, `CopyrightNotice` from the game ini, wrapped in `verify`. |
 `GetPacketLoss` | Reads in and out loss from the controller's net connection. Outputs stay unchanged if `PC` or the connection is null. <!-- TODO: verify whether GetLossPercentage returns 0..1 or 0..100 --> |

### Log categories and macros

Both categories are declared and also defined `inline` in the header, without an export macro, so each module that includes it has its own definition with the same name. `LogLimen` is used by `ULimenCoreStatics`; `LIMEN_LOG` and `STATIC_LIMEN_LOG` accept any category. `LIMEN_LOG` dereferences the calling object twice. `STATIC_LIMEN_LOG` applies `*` to its third argument, so pass an `FString`, not a `TEXT()` literal.

### Material parameters

Construction deduces the type from the value: floating point gives `Scalar`; `FLinearColor`, `FColor`, `FVector`, `FVector4` give `Vector`; exactly `UTexture*` gives `Texture`. `Set` and assignment write the matching slot and raise `ensureAlways` when the current `Type` differs; they do not change `Type`. `FVector` sets alpha to 0. `ApplyTo` ignores a null material. Equality and hashing use only the name, so a `FLimenMaterialParameterList` (a `TSet`) holds one entry per name and adding an existing name replaces it.

### FLimenSoftObjectPtr

`SoftPtr` is protected and editable in the editor and Blueprint; there is no public C++ setter or path constructor. `LoadSynchronous` stores the loaded object in a `TStrongObjectPtr`. `LoadAsync` does nothing for a null path; otherwise, on completion it casts the result, calls your callback, and **then** stores the strong reference. `ReleaseHardRef` drops it. `IsValid` reports the strong reference, `IsNull` the soft path, `SoftObjectPtr()` returns a copy of the soft pointer.

### Shared constants

`LimenThreading::ExitCodes`: `Success` 0, `EarlyStop` 1, `CriticalError` 2, `NonCriticalError` 3, `RedundancyWarning` 4. `LimenThreading::ConvertExitCodeToString` formats the thread name and code; the thread pointer must not be null. `GlobalInfo.h` also declares the stats group `STATGROUP_VectorMaths` and the cycle stat `STAT_ConeTraceMultiByChannel`. See [Threading](limen-core-system-threading.md).

## Lifecycle & Data Flow

1. **Initialization:** `LimenCore` is a `Runtime` module with loading phase `PostConfigInit`. `FLimenCoreModule::StartupModule` maps the virtual shader directory `/LimenCore` to `FPaths::ProjectPluginsDir()/LimenFramework/LimenCore/Shaders`. In builds with `WITH_DEV_AUTOMATION_TESTS` it also binds a lambda to `FAutomationTestFramework::OnTestEndEvent`.
2. **Runtime Execution:** The utilities are stateless apart from `TLimenTickable` and `FLimenSoftObjectPtr`. After every automation test whose beautified name starts with `Limen.`, the module flushes rendering commands, runs `CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS)` and flushes again.
3. **Teardown:** `ShutdownModule` removes the automation delegate. The shader mapping is not removed. `TLimenTickable` unbinds its delegate in its destructor.

## Decoupling & Extension Points

* The namespaces and macros are header-only and need no subsystem.
* `TLimenTickable` accepts any functor returning `bool`.
* Derive a `USTRUCT` from `FLimenSoftObjectPtr` to set the protected `SoftPtr` from C++.
* Any test named with the `Limen.` prefix, including your own, receives the post-test cleanup.

## Limitations & Edge Cases

### Module startup

<warning>
The shader mapping assumes the plugin is installed at <code>Plugins/LimenFramework/LimenCore</code> in the project. <code>LimenCore.Build.cs</code> instead uses <code>PluginDirectory/Shaders</code> for runtime dependencies and the receipt. With any other layout (for example <code>Plugins/LimenCore</code> or an engine plugin) the two disagree and <code>/LimenCore/...</code> shader includes cannot resolve.
</warning>

<!-- TODO: verify whether AddShaderSourceDirectoryMapping asserts or only logs when the directory is missing in the target engine version -->

### Statics

* `GetCurrentDate` picks the suffix from the last digit only, producing `11st`, `12nd` and `13rd`.
* The GI and reflection setters have no visible effect unless the volume's override flag is already enabled.
* `SetCharacterAtIndex` must not receive the same string as input and output: it empties `OutString` first, then indexes into the now empty string.
* A missing ini key trips `verify` in development builds.
* `StaticLimenLog` has a `WorldContext=Caller` metadata entry without a `Caller` parameter.
* `FPair`, `FBPQualityLevels` and `ULimenMaterialParameterHelper` lack `LIMENCORE_API`. Inline code of the structs is usable from other modules; reflection symbols such as `StaticStruct()` and the helper's functions are not linkable.

### Utility headers

* `FLimenMaterialParameter::Get` **cannot be instantiated for any type**: its closing `static_assert` is outside the `if constexpr` chain. Read `Scalar`, `Vector` or `Texture` directly. <!-- TODO: verify by compiling; concluded from the header -->
* A temporary `FName` combined with a type enum (for example `FLimenMaterialParameter(TEXT("A"), ELimenMaterialParameterType::Vector)`) selects the `FName&&` template and hits its `static_assert`. Pass a named `FName` variable. <!-- TODO: verify by compiling -->
* `Utils/BlueprintUtils.h` is not self-contained: include `Kismet/BlueprintFunctionLibrary.h`, `Materials/MaterialInstanceDynamic.h` and `Engine/Texture.h` before it.
* `Utils/LimenUtils.h` uses `GEngine` without including `Engine/Engine.h`. Include that header first; this also applies to `Utils/LimenReplicationUtils.h`, which includes `LimenUtils.h`.
* `FLimenSoftObjectPtr::LoadAsync` captures raw `this`. If the struct is destroyed or relocated (for example by a `TArray` reallocation) before completion, the callback writes to freed memory. Inside the callback, `Get` and `IsValid` do not yet see the new object.
* `FLimenSoftObjectPtr::operator T()` returns the result of a pointer cast as `T`, so no useful instantiation is expected to compile. Use `Get`. <!-- TODO: verify by compiling -->
* `TLimenTickable` stores `TDecay` trait objects rather than decayed values and offers no way to set arguments; only the no-argument form is meaningful. It is not instantiated anywhere in the module. <!-- TODO: verify that it compiles, including std::apply on an empty TTuple -->
* `TLimenTickable` binds `OnWorldTickEnd`, which fires for every ticking world, so the functor can run several times per frame. The lambda captures `this`; do not copy or move an active instance, and do not replace the functor from inside itself.
* `CreateLevelSequencePlayerWithInstanceData` should not be used. Its `static_assert(true, ...)` never fails, so the compiler will not stop you.
* `RestartApplication` and `RestartApplicationWithDelay` request a non-forced exit; in an editor process that closes the editor. The delayed variant builds a shell command by string formatting: quotes in the path or command line break it, and an empty command line makes PowerShell `Start-Process -ArgumentList ''` fail, so nothing relaunches. Platforms other than Windows, Mac, Linux and Unix get an empty executable name.

## Related

* [Quick Start: Core Utilities](limen-core-quickstart-core-utilities.md)
* [Module Overview](limen-core-module-overview.md)
