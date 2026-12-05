// Copyright © 2024 FaceSoftware. All rights reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * 
 */
class LIMENONLINE_API FLimenOnlineUtils
{
public:
	// Writes LimenAES1: + Base64 AES with PKCS#7 padding. Empty input stays empty.
	// Legacy readers cannot read this format; this cipher does not authenticate data.
	[[nodiscard]] static FString Encrypt(const TArray<uint8>& Data, const FString& Key);
	// Also reads unmarked legacy ciphertext; its original trailing zeros are unrecoverable.
	[[nodiscard]] static TArray<uint8> Decrypt(const FString& Data, const FString& Key);
};
