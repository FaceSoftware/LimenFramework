// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"

/** @brief Utility functions for encrypting and decrypting byte data. */
class LIMENONLINE_API FLimenOnlineUtils
{
public:
	/** @brief Encrypts bytes into the current marked Base64 AES format.
	 * @param Data Plain data to encrypt.
	 * @param Key Encryption key.
	 * @return Encoded ciphertext; empty input remains empty. This format is not authenticated.
	 */
	[[nodiscard]] static FString Encrypt(const TArray<uint8>& Data, const FString& Key);
	/** @brief Decrypts current-format data and supported unmarked legacy ciphertext.
	 * @param Data Encoded ciphertext.
	 * @param Key Encryption key.
	 * @return Decrypted bytes; legacy trailing zero bytes cannot be recovered.
	 */
	[[nodiscard]] static TArray<uint8> Decrypt(const FString& Data, const FString& Key);
};
