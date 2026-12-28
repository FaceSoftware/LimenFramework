// Copyright © 2024 FaceSoftware. All rights reserved.


#include "Utils/LimenOnlineUtils.h"

#include "Misc/AES.h"
#include "Misc/Base64.h"
#include "Misc/SecureHash.h"

namespace
{
    constexpr TCHAR BinaryFormatPrefix[] = TEXT("LimenAES1:");
}

/** @brief Encrypts binary data into the versioned Base64 ciphertext format. */
FString FLimenOnlineUtils::Encrypt(const TArray<uint8>& Data, const FString& Key)
{	
    if (Key.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("Encryption key is empty!"));
        return FString();
    }

    if (Data.IsEmpty())
    {
        return FString();
    }

    // Generate a zero-extended 32-byte AES key using SHA1 over the UTF-8 bytes
    FTCHARToUTF8 UTF8Key(*Key);
    TArray<uint8> AESKey;
    AESKey.SetNumZeroed(32); // AES requires 32 bytes for the key
    FSHA1::HashBuffer(UTF8Key.Get(), UTF8Key.Length(), AESKey.GetData());

    // PKCS#7 always adds padding, including a full block for aligned input.
    const int32 PaddingSize = FAES::AESBlockSize - Data.Num() % FAES::AESBlockSize;
    if (Data.Num() > MAX_int32 - PaddingSize)
    {
        UE_LOG(LogTemp, Warning, TEXT("Plaintext is too large to pad!"));
        return FString();
    }
    TArray<uint8> PaddedData = Data;
    for (int32 Index = 0; Index < PaddingSize; ++Index)
    {
        PaddedData.Add(static_cast<uint8>(PaddingSize));
    }

    // Encrypt the data
    TArray<uint8> EncryptedBytes = PaddedData;
    FAES::EncryptData(EncryptedBytes.GetData(), EncryptedBytes.Num(), AESKey.GetData(), AESKey.Num());

    // The marker distinguishes PKCS#7 from the legacy zero-padded format.
    return FString(BinaryFormatPrefix) + FBase64::Encode(EncryptedBytes);
}

/** @brief Decrypts versioned or legacy ciphertext into its original bytes. */
TArray<uint8> FLimenOnlineUtils::Decrypt(const FString& Data, const FString& Key)
{
    if (Key.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("Decryption key is empty!"));
        return TArray<uint8>();
    }

    const bool bBinaryFormat = Data.StartsWith(BinaryFormatPrefix, ESearchCase::CaseSensitive);
    if (!bBinaryFormat && Data.StartsWith(TEXT("LimenAES"), ESearchCase::CaseSensitive) && Data.Contains(TEXT(":")))
    {
        UE_LOG(LogTemp, Warning, TEXT("Unsupported encryption format!"));
        return TArray<uint8>();
    }

    // Unmarked ciphertext retains the historical zero-padding read behavior.
    TArray<uint8> EncryptedBytes;
    const FString EncodedBytes = bBinaryFormat ? Data.RightChop(UE_ARRAY_COUNT(BinaryFormatPrefix) - 1) : Data;
    if (!FBase64::Decode(EncodedBytes, EncryptedBytes))
    {
        UE_LOG(LogTemp, Warning, TEXT("Failed to decode Base64 data!"));
        return TArray<uint8>();
    }

    if (EncryptedBytes.IsEmpty())
    {
        if (bBinaryFormat)
        {
            UE_LOG(LogTemp, Warning, TEXT("Versioned ciphertext is empty!"));
        }
        return TArray<uint8>();
    }
    if (EncryptedBytes.Num() % FAES::AESBlockSize != 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Ciphertext size is not a multiple of the AES block size!"));
        return TArray<uint8>();
    }

    // Generate a zero-extended 32-byte AES key using SHA1 over the UTF-8 bytes
    FTCHARToUTF8 UTF8Key(*Key);
    TArray<uint8> AESKey;
    AESKey.SetNumZeroed(32); // AES requires 32 bytes for the key
    FSHA1::HashBuffer(UTF8Key.Get(), UTF8Key.Length(), AESKey.GetData());

    // Decrypt the data
    TArray<uint8> DecryptedBytes = EncryptedBytes;
    FAES::DecryptData(DecryptedBytes.GetData(), DecryptedBytes.Num(), AESKey.GetData(), AESKey.Num());

    if (bBinaryFormat)
    {
        const uint8 PaddingSize = DecryptedBytes.Last();
        if (PaddingSize == 0 || PaddingSize > FAES::AESBlockSize)
        {
            UE_LOG(LogTemp, Warning, TEXT("Invalid ciphertext padding!"));
            return TArray<uint8>();
        }
        for (int32 Index = DecryptedBytes.Num() - PaddingSize; Index < DecryptedBytes.Num(); ++Index)
        {
            if (DecryptedBytes[Index] != PaddingSize)
            {
                UE_LOG(LogTemp, Warning, TEXT("Invalid ciphertext padding!"));
                return TArray<uint8>();
            }
        }
        DecryptedBytes.SetNum(DecryptedBytes.Num() - PaddingSize);
    }
    else
    {
        while (DecryptedBytes.Num() > 0 && DecryptedBytes.Last() == 0)
        {
            DecryptedBytes.Pop();
        }
    }

    return DecryptedBytes;
}
