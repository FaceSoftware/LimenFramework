# FLimenOnlineUtils

 | |
 :--- | :--- |
 **Module** | `LimenOnline` |
 **Header** | `#include "Utils/LimenOnlineUtils.h"` |
 **Inherits** | None |
 **Reflection** | Plain C++ |

## Purpose & Role

`FLimenOnlineUtils` is a stateless collection of static functions for encrypting and decrypting binary payloads represented by `TArray<uint8>`. It belongs to LimenOnline's binary-encryption system: `Encrypt` returns a text-safe Base64 representation, and `Decrypt` restores the byte array from either the current marked format or the supported unmarked legacy format.

The class does not own data or keep a key between calls. It is not a networking, identity, or key-management service; callers supply the key for every operation. The format is not authenticated, so successful decryption does not prove that the ciphertext is genuine or unmodified.

## Properties

This static utility class has no instance properties or mutable object state.

## Functions

### `Encrypt`

```cpp
[[nodiscard]] static FString Encrypt(const TArray<uint8>& Data, const FString& Key);
```

* **Specifiers:** C++ only; static; `[[nodiscard]]`.
* **Parameters:**
  * `Data` — Plain binary bytes. The input is not modified. Empty input produces an empty string.
  * `Key` — A non-empty `FString` used to derive the AES key. An empty key is rejected.
* **Returns:** A `FString` containing `LimenAES1:` followed by Base64-encoded ciphertext on success. Returns an empty string for empty input or when encryption is rejected; these outcomes are not distinguishable from the return value alone.
* **Behavior:** Checks for an empty key first and logs a warning before returning an empty string if none is supplied. With a non-empty key, empty data returns an empty string without producing ciphertext. For non-empty input, the implementation converts the key to UTF-8, hashes those bytes with SHA-1 into a zero-initialized 32-byte buffer, and uses that buffer as the AES key. It applies PKCS#7 padding, including a full block when the input is already block-aligned, encrypts the padded bytes with `FAES::EncryptData`, Base64-encodes the result, and prepends `LimenAES1:`. A guard also rejects data whose padded length would exceed `MAX_int32`. This format provides no authentication or integrity check.

### `Decrypt`

```cpp
[[nodiscard]] static TArray<uint8> Decrypt(const FString& Data, const FString& Key);
```

* **Specifiers:** C++ only; static; `[[nodiscard]]`.
* **Parameters:**
  * `Data` — Base64 ciphertext, optionally prefixed with the exact, case-sensitive `LimenAES1:` marker. Other marked versions beginning with `LimenAES` and containing `:` are rejected rather than treated as legacy data.
  * `Key` — The same non-empty key string used for encryption. An empty key is rejected.
* **Returns:** Decrypted bytes for accepted input. Returns an empty array for empty input, empty ciphertext, or rejected/malformed ciphertext; the return value alone cannot distinguish empty plaintext from failure.
* **Behavior:** Rejects an empty key with a warning. It recognizes the current format only when the exact `LimenAES1:` prefix is present, strips that prefix, and Base64-decodes the remaining text. Unmarked text is treated as legacy ciphertext unless it uses the unsupported-version marker form. Decoded ciphertext must be non-empty and its byte count must be a multiple of the AES block size. The key is derived in the same way as in `Encrypt`, then the bytes are decrypted with `FAES::DecryptData`. For marked ciphertext, the implementation validates every PKCS#7 padding byte and removes the padding; invalid padding returns an empty array. For unmarked legacy ciphertext, it removes every trailing zero byte, so original trailing zero bytes cannot be recovered. Base64 errors and other rejected cases return an empty array and log a warning. Because the format has no authentication, a wrong key or modified ciphertext is not reliably identified as invalid.

## Lifecycle & Usage Notes

The class has no UObject, allocation, or initialization lifecycle. Each function is synchronous and uses per-call local buffers; the input arrays and strings are passed as const references and are not changed. The implementation establishes no explicit threading contract. Do not treat either the ciphertext or a successful `Decrypt` result as authenticated data.

```cpp
#include "Utils/LimenOnlineUtils.h"

const TArray<uint8> Plaintext = {1, 0, 127, 255};
const FString Key = TEXT("application-key");
const FString Ciphertext = FLimenOnlineUtils::Encrypt(Plaintext, Key);
const TArray<uint8> Recovered = FLimenOnlineUtils::Decrypt(Ciphertext, Key);
```

## Related

* [Binary Encryption](limen-online-system-binary-encryption.md)
* [Quick Start: Binary Encryption](limen-online-quickstart-binary-encryption.md)
* [Module Overview](limen-online-module-overview.md)