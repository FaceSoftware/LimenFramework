# Binary Encryption

 |                  |                                                                |
 :----------------- | :------------------------------------------------------------- |
 **Module**       | `LimenOnline`                                                  |
 **Entry Point**  | `FLimenOnlineUtils` (static functions, no instance)            |
 **Dependencies** | `Core` (`Misc/AES.h`, `Misc/Base64.h`, `Misc/SecureHash.h`)    |

## Overview & Problem Solved

Encrypted data often has to travel through places that only accept text, such as string properties, JSON fields, or key-value metadata. This system encrypts an arbitrary `TArray<uint8>` with a caller-supplied string key and returns an `FString` containing a format marker followed by Base64. The reverse call restores the original bytes.

It exists as a dedicated system to provide:

* **Binary safety.** Payloads may contain zero bytes anywhere, including at the end.
* **Format versioning.** Current ciphertext starts with `LimenAES1:`, so it can be told apart from older data and from unsupported future versions.
* **Backward reads.** Unmarked, zero-padded ciphertext from the earlier format can still be decrypted.

Use it to obscure data from casual inspection. Do **not** use it where you need tamper detection, semantic security, or password-grade key protection. Use a vetted authenticated encryption scheme (for example AES-GCM) with a proper key derivation function in those cases.

## Architecture & Key Components

 Type                             | Role |
 :------------------------------- | :--- |
 `FLimenOnlineUtils`              | Exported (`LIMENONLINE_API`) class with the two static entry points, `Encrypt` and `Decrypt`. |
 `BinaryFormatPrefix`             | File-local constant `LimenAES1:` in `LimenOnlineUtils.cpp`. It is not exposed in the public header. |
 `FAES`, `FSHA1`, `FBase64`       | Engine primitives for the block cipher, key hashing, and text encoding. |

<!-- API page pending: limen-online-api-flimen-online-utils.md. Link `FLimenOnlineUtils` above once it is written. -->

The public signatures are:

```cpp
[[nodiscard]] static FString Encrypt(const TArray<uint8>& Data, const FString& Key);
[[nodiscard]] static TArray<uint8> Decrypt(const FString& Data, const FString& Key);
```

Both are `[[nodiscard]]` and neither is exposed to Blueprint.

### Ownership

There is no subsystem, component, or cached object. Every call derives the key again, works on local copies, and returns its result by value. The caller owns the key, the plaintext, and the ciphertext.

### Key Derivation

Both directions derive the 32-byte AES key the same way:

1. Convert `Key` to UTF-8 (`FTCHARToUTF8`).
2. Zero a 32-byte buffer.
3. Write the 20-byte SHA-1 digest of the UTF-8 bytes into the start of the buffer.

The last 12 bytes of the AES key are therefore always zero. There is no salt and no iteration count.

### Ciphertext Format

```text
LimenAES1:<Base64 of AES( plaintext + PKCS#7 padding )>
```

* Padding length is `16 - (PlaintextBytes % 16)`, so it is always 1 to 16 bytes. Each padding byte holds the padding length. Block-aligned input gains a full extra block.
* The cipher bytes number `(PlaintextBytes / 16 + 1) * 16` (integer division).
* The string length is `10 + 4 * ceil(CipherBytes / 3)` characters.

 Plaintext bytes | Cipher bytes | String length |
 --------------: | -----------: | ------------: |
 0               | 0            | 0             |
 1               | 16           | 34            |
 16              | 32           | 54            |
 1,024           | 1,040        | 1,398         |
 1,048,576       | 1,048,592    | 1,398,134     |

Empty plaintext is the exception: it produces an empty string with no marker.

## Lifecycle & Data Flow

### Initialization

None. The functions can be called as soon as the `LimenOnline` module is loaded. `FLimenOnlineModule::StartupModule()` does nothing.

### Encrypt

1. An empty `Key` logs `Encryption key is empty!` and returns an empty string. This check runs first, even if `Data` is also empty.
2. Empty `Data` returns an empty string without logging.
3. The AES key is derived.
4. The padding size is computed. If adding it would exceed `MAX_int32`, the call logs `Plaintext is too large to pad!` and returns an empty string.
5. `Data` is copied, padded, and encrypted in place with `FAES::EncryptData`.
6. The result is Base64-encoded and prefixed with `LimenAES1:`.

### Decrypt

1. An empty `Key` logs `Decryption key is empty!` and returns an empty array.
2. The input is classified, using case-sensitive comparisons:

    Input | Treatment |
    :---- | :-------- |
    Starts with `LimenAES1:` | Current format. The 10-character marker is removed. |
    Starts with `LimenAES`, contains `:`, but is not the above | Rejected with `Unsupported encryption format!`. |
    Anything else | Legacy format. The whole string is treated as Base64. |

   Base64 text never contains `:`, so legacy ciphertext that happens to begin with the letters `LimenAES` is still read as legacy.
3. Base64 decoding failure logs `Failed to decode Base64 data!` and returns empty.
4. A decoded length of zero returns empty. It logs `Versioned ciphertext is empty!` only for the current format.
5. A length that is not a multiple of 16 logs `Ciphertext size is not a multiple of the AES block size!` and returns empty. This happens before any AES work.
6. The AES key is derived and the data is decrypted with `FAES::DecryptData`.
7. Padding is removed according to the format:
    * **Current:** the last byte must be 1 to 16, and that many trailing bytes must all equal it. Otherwise the call logs `Invalid ciphertext padding!` and returns empty. There is no fallback to legacy trimming.
    * **Legacy:** all trailing zero bytes are removed. No validation is performed.

All messages are `Warning` severity in the `LogTemp` category. None of them includes the key or the data.

### Teardown

None. There are no handles, delegates, or persistent allocations.

### Migrating Legacy Data

The module only writes the current format. To upgrade a stored value, decrypt it and encrypt the result again:

```cpp
const TArray<uint8> Bytes = FLimenOnlineUtils::Decrypt(StoredValue, Key);
if (!Bytes.IsEmpty())
{
    StoredValue = FLimenOnlineUtils::Encrypt(Bytes, Key);
}
```

If the original legacy plaintext ended in zero bytes, they were indistinguishable from padding and are already lost. Restore them from your own length information before re-encrypting, if you have it.

<!-- TODO: verify how the legacy writer derived its key from non-ASCII key strings. The writer is not in the current source; the tests assume it hashed the full UTF-8 bytes. -->

## Decoupling & Extension Points

The system has no interfaces, virtual methods, `BlueprintNativeEvent` hooks, or Gameplay Tags. The cipher, key derivation, and format marker are fixed in `LimenOnlineUtils.cpp`.

To change behavior without modifying the module, wrap the two functions in your own code. For example, you can:

* Supply the key from your own secret provider.
* Compress data before encrypting it.
* Add an integrity check computed over the ciphertext with a separate secret.
* Expose a `UBlueprintFunctionLibrary` if Blueprint access is required.

The system depends only on `Core`. It has no knowledge of sessions, lobbies, or any backend that might transport the ciphertext.

## Limitations & Edge Cases {id="limitations-edge-cases"}

### Security

* **No authentication.** Modified ciphertext is not reliably detected. Padding validation only inspects the end of the final block.
* **Independent blocks, no IV.** `FAES` encrypts each 16-byte block separately (ECB). Equal plaintext blocks produce equal cipher blocks, and blocks can be reordered, duplicated, or removed without the change being detected, as long as the final padding stays valid.
* **Deterministic output.** The same data and key always give the same string, so observers can tell when a value repeats.
* **Weak key stretching.** A single unsalted SHA-1 pass makes guessable passphrases cheap to brute-force.
* **Wrong keys can appear to succeed.** With the current format, a wrong key produces valid-looking padding roughly once in 255 attempts and returns garbage bytes. With the legacy format, a wrong key normally returns garbage and no warning.
* **Keys shipped in a client can be extracted.** Encryption with an embedded key does not protect data from the player who owns the machine.

### Behavior

* **Failures and empty results look alike.** `Decrypt` has no status output. An empty array means rejected input, empty input, or a payload that was empty after padding removal (for example a legacy payload made only of zeros).
* **No input trimming.** The marker must be the first characters of the string.
* **Memory and size.** Both directions hold several full copies of the payload. Base64 expansion means very large payloads hit `FString` and memory limits well before the `MAX_int32` padding check.

### Threading and Replication

The functions use no shared mutable state, so separate calls can run on worker threads. They are synchronous and block the calling thread for the whole payload. Nothing is replicated.

## Related

* [Quick Start: Binary Encryption](limen-online-quickstart-binary-encryption.md)
* [Module Overview](limen-online-module-overview.md)
