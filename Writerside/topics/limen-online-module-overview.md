# LimenOnline Module

 |                   |                                   |
 :------------------ | :-------------------------------- |
 **Plugin**        | `LimenOnline`                     |
 **Module**        | `LimenOnline`                     |
 **Type**          | `Runtime`                         |
 **Loading Phase** | `Default`                         |
 **Export Macro**  | `LIMENONLINE_API`                 |

## Overview

`LimenOnline` is the shared online utility module of the LimenOnline plugin. It currently provides one system: key-based **binary encryption**, which turns a byte array into a text-safe ciphertext string and back again.

The module contains no networking, session, lobby, or Online Subsystem code. It also declares no `UObject` types, subsystems, components, delegates, Developer Settings, or Gameplay Tags. Its public surface is two plain C++ classes:

 Type                 | Header                   | Role                                                                 |
 :------------------- | :----------------------- | :------------------------------------------------------------------- |
 [`FLimenOnlineUtils`](limen-online-api-flimen-online-utils.md) | `Utils/LimenOnlineUtils.h` | Static `Encrypt` and `Decrypt` functions for byte data.            |
 [`FLimenOnlineModule`](limen-online-api-flimen-online-module.md) | `LimenOnline.h`          | `IModuleInterface` entry point registered with `IMPLEMENT_MODULE`. |

## Systems

 System            | What it does                                                           | Documentation |
 :---------------- | :--------------------------------------------------------------------- | :------------ |
 Binary Encryption | AES encryption of `TArray<uint8>` payloads into a marked Base64 string | [Architecture](limen-online-system-binary-encryption.md) · [Quick Start](limen-online-quickstart-binary-encryption.md) |

<warning>

The ciphertext is **not authenticated**. Do not use it to prove that data is genuine or unmodified. Read the [limitations](limen-online-system-binary-encryption.md#limitations-edge-cases) before protecting anything sensitive.

</warning>

## Module Lifecycle

`FLimenOnlineModule::StartupModule()` and `FLimenOnlineModule::ShutdownModule()` are both empty. Loading the module allocates no state and registers nothing, so there is no initialization call to make and no ordering requirement beyond the module being loaded.

## Module Dependencies

From `LimenOnline.Build.cs`:

 Visibility | Modules                                      |
 :--------- | :------------------------------------------- |
 Public     | `Core`, `DeveloperSettings`, `Engine`        |
 Private    | `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

The current sources only include `Core` headers (`CoreMinimal`, `Modules/ModuleManager`, `Misc/AES`, `Misc/Base64`, `Misc/SecureHash`, and test utilities). `Engine` is listed as both a public and a private dependency.

## Plugin Dependencies

`LimenOnline.uplugin` declares the following plugin dependencies. They apply to the plugin as a whole and are all required (`Optional: false`):

* `LimenCore`
* `OnlineSubsystem`
* `OnlineSubsystemUtils`
* `OnlineSubsystemSteam`
* `SteamSockets`

The `LimenOnline` module's own `Build.cs` does not link against any of them.

## Automated Tests

`Private/Tests/LimenOnlineUtilsTests.cpp` is compiled when `WITH_DEV_AUTOMATION_TESTS` is set.

 Test name                                              | Covers |
 :----------------------------------------------------- | :----- |
 `Limen.Online.Utils.EncryptionRoundTrip`               | Round trips around block boundaries, empty inputs, empty keys. |
 `Limen.Online.Utils.UnicodeKeyUsesAllUtf8Bytes`        | Key derivation hashes every UTF-8 byte of the key. |
 `Limen.Online.Utils.RejectsMalformedCiphertext`        | Invalid Base64, wrong block size, unknown format version, empty payload. |
 `Limen.Online.Utils.TrailingZeroBytes`                 | Binary payloads keep their trailing zero bytes. |
 `Limen.Online.Utils.LegacyCiphertextCompatibility`     | Reading unmarked, zero-padded ciphertext. |
 `Limen.Online.Utils.VersionedPaddingValidation`        | Accepted and rejected PKCS#7 padding values. |
 `LimenPerformance.Online.Encryption.PayloadScaling`    | Timing for 16 B to 1 MiB payloads (performance filter). |
