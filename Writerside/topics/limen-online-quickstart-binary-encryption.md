# Binary Encryption

## Prerequisites

* **Plugin:** `LimenOnline` enabled in your `.uproject` or `.uplugin`:

  ```json
  {
      "Name": "LimenOnline",
      "Enabled": true
  }
  ```

  Its declared plugin dependencies (`LimenCore`, `OnlineSubsystem`, `OnlineSubsystemUtils`, `OnlineSubsystemSteam`, `SteamSockets`) must also be available.

* **Module Dependency:** Add `"LimenOnline"` to `PublicDependencyModuleNames` (or `PrivateDependencyModuleNames`) in your module's `.Build.cs`:

  ```csharp
  PrivateDependencyModuleNames.AddRange(new string[] { "Core", "LimenOnline" });
  ```

* **Required Setup:** None. No Gameplay Tags, Project Settings, Data Assets, or INI entries are read. You only need to supply a non-empty key string.

## Minimal C++ Integration

The example below encrypts a text payload and restores it. The functions work on bytes, so text is converted to UTF-8 first.

### 1. Include the Required Headers

```cpp
#include "CoreMinimal.h"
#include "Utils/LimenOnlineUtils.h"
```

### 2. Core Usage

```cpp
namespace MySecureText
{
    bool Encrypt(const FString& PlainText, const FString& Key, FString& OutCipherText)
    {
        const FTCHARToUTF8 Utf8Text(*PlainText);

        TArray<uint8> PlainBytes;
        PlainBytes.Append(reinterpret_cast<const uint8*>(Utf8Text.Get()), Utf8Text.Length());

        OutCipherText = FLimenOnlineUtils::Encrypt(PlainBytes, Key);

        // Empty output is expected for empty input; otherwise it means the call failed.
        return !OutCipherText.IsEmpty();
    }

    bool Decrypt(const FString& CipherText, const FString& Key, FString& OutPlainText)
    {
        const TArray<uint8> PlainBytes = FLimenOnlineUtils::Decrypt(CipherText, Key);
        if (PlainBytes.IsEmpty())
        {
            OutPlainText.Reset();
            return false;
        }

        const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(PlainBytes.GetData()), PlainBytes.Num());
        OutPlainText = FString::ConstructFromPtrSize(Text.Get(), Text.Length());
        return true;
    }
}

void RunEncryptionExample(const FString& Key)
{
    const FString Original = TEXT("PlayerToken=12345");

    FString CipherText;
    if (!MySecureText::Encrypt(Original, Key, CipherText))
    {
        return;
    }

    FString Restored;
    if (MySecureText::Decrypt(CipherText, Key, Restored) && Restored.Equals(Original, ESearchCase::CaseSensitive))
    {
        UE_LOG(LogTemp, Log, TEXT("Encryption round trip succeeded: %s"), *CipherText);
    }
}
```

Call `RunEncryptionExample` with a key from your own configuration or secret provider. Avoid hard-coding production keys in source code.

For binary data, skip the text conversion and pass your `TArray<uint8>` to `FLimenOnlineUtils::Encrypt` directly. Zero bytes, including trailing ones, are preserved.

## Verification

* The log shows `Encryption round trip succeeded:` followed by a string starting with `LimenAES1:`.
* The same data and key give the same ciphertext on every run.
* Run the automation tests with the filter `Limen.Online.Utils`, either from the **Test Automation** window or from the command line:

  ```text
  UnrealEditor-Cmd.exe <Project>.uproject -ExecCmds="Automation RunTests Limen.Online.Utils; Quit" -unattended -nullrhi -log
  ```

## Common Pitfalls

* **Treating decryption as verification.** A non-empty result does not prove the key was correct or the data was unmodified. Validate the decrypted content yourself (for example a header, a length, or a separate integrity check).
* **Not handling an empty result.** Every failure returns an empty value and writes a `LogTemp` warning. There is no error code or exception.
* **Empty payloads.** `Encrypt` returns an empty string for empty data, so you cannot tell it apart from a failure by the return value alone. Check the input first if empty payloads are valid for you.
* **Editing the ciphertext string.** Keep the `LimenAES1:` marker and do not add whitespace or quotes. Without the exact marker at the start, the string is handled as legacy data or rejected.
* **Legacy data with trailing zeros.** Unmarked ciphertext is decrypted by trimming all trailing zero bytes, including any that belonged to the original data.
* **Large payloads on the game thread.** Both calls are synchronous. Move large payloads to a worker thread.
* **Using it as strong security.** Read the [security limitations](limen-online-system-binary-encryption.md#limitations-edge-cases) first.

## Next Steps

* [Architecture: Binary Encryption](limen-online-system-binary-encryption.md)
* [Module Overview](limen-online-module-overview.md)

<!-- API page pending: limen-online-api-flimen-online-utils.md. Add it to Next Steps once it is written. -->
