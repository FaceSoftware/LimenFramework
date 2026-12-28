#if WITH_DEV_AUTOMATION_TESTS

#include "Utils/LimenOnlineUtils.h"

#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/AES.h"
#include "Misc/AutomationTest.h"
#include "Misc/Base64.h"
#include "Misc/SecureHash.h"

/** @brief Verifies encryption round trips across block boundaries and empty inputs. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineEncryptionRoundTripTest,
	"Limen.Online.Utils.EncryptionRoundTrip",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineEncryptionRoundTripTest::RunTest(const FString& Parameters)
{
	const FString Key = TEXT("offline-test-key");
	for (const int32 Length : {1, 15, 16, 17, 31, 32, 33})
	{
		TArray<uint8> Data;
		for (int32 Index = 0; Index < Length; ++Index)
		{
			Data.Add(static_cast<uint8>(Index + 1));
		}
		Data[0] = 0;
		if (Length == 1)
		{
			Data[0] = 255;
		}
		const FString Encrypted = FLimenOnlineUtils::Encrypt(Data, Key);
		TArray<uint8> Ciphertext;
		TestTrue(TEXT("Ciphertext declares binary-safe format"), Encrypted.StartsWith(TEXT("LimenAES1:")));
		TestTrue(TEXT("Versioned ciphertext payload is Base64"), FBase64::Decode(Encrypted.RightChop(10), Ciphertext));
		TestEqual(TEXT("Ciphertext always includes PKCS#7 padding"), Ciphertext.Num(),
			(Length / FAES::AESBlockSize + 1) * FAES::AESBlockSize);
		TestTrue(FString::Printf(TEXT("Round trip preserves %d bytes, including embedded zeros"), Length),
			FLimenOnlineUtils::Decrypt(Encrypted, Key) == Data);
	}
	TestTrue(TEXT("Empty plaintext encrypts to empty text"), FLimenOnlineUtils::Encrypt({}, Key).IsEmpty());
	TestTrue(TEXT("Empty ciphertext decrypts to empty bytes"), FLimenOnlineUtils::Decrypt(TEXT(""), Key).IsEmpty());
	AddExpectedError(TEXT("Encryption key is empty!"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Empty encryption key is rejected"), FLimenOnlineUtils::Encrypt({1}, TEXT("")).IsEmpty());
	AddExpectedError(TEXT("Decryption key is empty!"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Empty decryption key is rejected"), FLimenOnlineUtils::Decrypt(TEXT("AA=="), TEXT("")).IsEmpty());
	return true;
}

/** @brief Verifies encryption keys use all UTF-8 bytes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineUnicodeKeyTest,
	"Limen.Online.Utils.UnicodeKeyUsesAllUtf8Bytes",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineUnicodeKeyTest::RunTest(const FString& Parameters)
{
	const FString KeyA = TEXT("\u00e9a");
	const FString KeyB = TEXT("\u00e9b");
	const TArray<uint8> Data = {1, 0, 127, 255};
	const FString EncryptedA = FLimenOnlineUtils::Encrypt(Data, KeyA);
	TestNotEqual(TEXT("Keys differing after a multibyte character must not collide"),
		EncryptedA, FLimenOnlineUtils::Encrypt(Data, KeyB));

	FTCHARToUTF8 Utf8Key(*KeyA);
	TArray<uint8> KeyBytes;
	KeyBytes.SetNumZeroed(32);
	FSHA1::HashBuffer(Utf8Key.Get(), Utf8Key.Length(), KeyBytes.GetData());
	TArray<uint8> ExpectedBytes = Data;
	while (ExpectedBytes.Num() < FAES::AESBlockSize) { ExpectedBytes.Add(12); }
	FAES::EncryptData(ExpectedBytes.GetData(), ExpectedBytes.Num(), KeyBytes.GetData(), KeyBytes.Num());
	const FString ExpectedCiphertext = TEXT("LimenAES1:") + FBase64::Encode(ExpectedBytes);
	TestEqual(TEXT("Encryption hashes the full UTF-8 key"), EncryptedA, ExpectedCiphertext);
	TestTrue(TEXT("Decryption also hashes the full UTF-8 key"),
		FLimenOnlineUtils::Decrypt(ExpectedCiphertext, KeyA) == Data);
	return true;
}

/** @brief Verifies malformed and unsupported ciphertext is rejected. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineMalformedCiphertextTest,
	"Limen.Online.Utils.RejectsMalformedCiphertext",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineMalformedCiphertextTest::RunTest(const FString& Parameters)
{
	const FString Key = TEXT("offline-test-key");
	AddExpectedError(TEXT("Failed to decode Base64 data!"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Invalid Base64 is rejected"), FLimenOnlineUtils::Decrypt(TEXT("%%%"), Key).IsEmpty());
	AddExpectedError(TEXT("Ciphertext size is not a multiple of the AES block size!"), EAutomationExpectedErrorFlags::Contains, 8);
	for (const int32 Length : {1, 15, 17, 31})
	{
		TArray<uint8> Bytes;
		Bytes.Init(1, Length);
		TestTrue(FString::Printf(TEXT("%d-byte ciphertext is rejected before AES"), Length),
			FLimenOnlineUtils::Decrypt(FBase64::Encode(Bytes), Key).IsEmpty());
		TestTrue(FString::Printf(TEXT("%d-byte versioned ciphertext is rejected before AES"), Length),
			FLimenOnlineUtils::Decrypt(TEXT("LimenAES1:") + FBase64::Encode(Bytes), Key).IsEmpty());
	}
	AddExpectedError(TEXT("Unsupported encryption format!"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Unknown versions do not fall back to legacy"),
		FLimenOnlineUtils::Decrypt(TEXT("LimenAES2:AAAAAAAAAAAAAAAAAAAAAA=="), Key).IsEmpty());
	AddExpectedError(TEXT("Versioned ciphertext is empty!"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("Missing versioned payload is rejected"), FLimenOnlineUtils::Decrypt(TEXT("LimenAES1:"), Key).IsEmpty());
	return true;
}

/** @brief Verifies binary plaintext preserves trailing zero bytes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineTrailingZeroBytesTest,
	"Limen.Online.Utils.TrailingZeroBytes",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineTrailingZeroBytesTest::RunTest(const FString& Parameters)
{
	const FString Key = TEXT("binary-round-trip-key");
	for (const int32 Length : {1, 2, 15, 16, 17, 31, 32, 33, 63, 64, 65, 255, 256, 257})
	{
		TArray<uint8> Data;
		Data.Init(0, Length);
		TestTrue(FString::Printf(TEXT("All %d zero bytes survive"), Length),
			FLimenOnlineUtils::Decrypt(FLimenOnlineUtils::Encrypt(Data, Key), Key) == Data);
		Data[0] = 0xff;
		if (Length > 2) { Data[Length / 2] = 0x41; }
		TestTrue(FString::Printf(TEXT("Binary payload of %d bytes retains its trailing zeros"), Length),
			FLimenOnlineUtils::Decrypt(FLimenOnlineUtils::Encrypt(Data, Key), Key) == Data);
	}
	return true;
}

/** @brief Verifies compatibility with legacy zero-padded ciphertext. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineLegacyEncryptionTest,
	"Limen.Online.Utils.LegacyCiphertextCompatibility",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineLegacyEncryptionTest::RunTest(const FString& Parameters)
{
	const FString Key = TEXT("legacy-\u00e9-key");
	FTCHARToUTF8 Utf8Key(*Key);
	TArray<uint8> KeyBytes;
	KeyBytes.SetNumZeroed(32);
	FSHA1::HashBuffer(Utf8Key.Get(), Utf8Key.Length(), KeyBytes.GetData());
	for (const int32 Length : {1, 15, 16, 17, 31, 32, 33})
	{
		TArray<uint8> Data;
		Data.Init(0x41, Length);
		Data[0] = 0;
		Data.Last() = 0xff;
		TArray<uint8> LegacyBytes = Data;
		LegacyBytes.SetNumZeroed(Align(Length, FAES::AESBlockSize));
		FAES::EncryptData(LegacyBytes.GetData(), LegacyBytes.Num(), KeyBytes.GetData(), KeyBytes.Num());
		const FString LegacyCiphertext = FBase64::Encode(LegacyBytes);
		const TArray<uint8> Loaded = FLimenOnlineUtils::Decrypt(LegacyCiphertext, Key);
		TestTrue(FString::Printf(TEXT("Reads %d bytes written by the old zero-padding writer"), Length), Loaded == Data);
		TestTrue(TEXT("Legacy data can be re-encrypted into the binary-safe format"),
			FLimenOnlineUtils::Decrypt(FLimenOnlineUtils::Encrypt(Loaded, Key), Key) == Data);
	}
	TArray<uint8> AmbiguousLegacyBlock;
	AmbiguousLegacyBlock.Init(0, FAES::AESBlockSize);
	AmbiguousLegacyBlock[0] = 0x41;
	FAES::EncryptData(AmbiguousLegacyBlock.GetData(), AmbiguousLegacyBlock.Num(), KeyBytes.GetData(), KeyBytes.Num());
	TestTrue(TEXT("Legacy reads retain historical trimming; original trailing length cannot be inferred"),
		FLimenOnlineUtils::Decrypt(FBase64::Encode(AmbiguousLegacyBlock), Key) == TArray<uint8>({0x41}));
	const FString LegacyPrefixCollision = TEXT("LimenAESAAAAAAAAAAAAAA==");
	TArray<uint8> ExpectedLegacyBytes;
	if (TestTrue(TEXT("Legacy Base64 can start with the marker name without a colon"),
		FBase64::Decode(LegacyPrefixCollision, ExpectedLegacyBytes)))
	{
		FAES::DecryptData(ExpectedLegacyBytes.GetData(), ExpectedLegacyBytes.Num(), KeyBytes.GetData(), KeyBytes.Num());
		while (!ExpectedLegacyBytes.IsEmpty() && ExpectedLegacyBytes.Last() == 0) { ExpectedLegacyBytes.Pop(); }
		TestTrue(TEXT("Only the full marker distinguishes versioned data from legacy Base64"),
			FLimenOnlineUtils::Decrypt(LegacyPrefixCollision, Key) == ExpectedLegacyBytes);
	}
	return true;
}

/** @brief Verifies validation of versioned ciphertext padding. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenOnlineEncryptionPaddingTest,
	"Limen.Online.Utils.VersionedPaddingValidation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenOnlineEncryptionPaddingTest::RunTest(const FString& Parameters)
{
	const FString Key = TEXT("padding-test-key");
	FTCHARToUTF8 Utf8Key(*Key);
	TArray<uint8> KeyBytes;
	KeyBytes.SetNumZeroed(32);
	FSHA1::HashBuffer(Utf8Key.Get(), Utf8Key.Length(), KeyBytes.GetData());
	AddExpectedError(TEXT("Invalid ciphertext padding!"), EAutomationExpectedErrorFlags::Contains, 4);
	for (const int32 Padding : {0, 17, 255, 2})
	{
		TArray<uint8> Block;
		Block.Init(0x41, FAES::AESBlockSize);
		Block.Last() = static_cast<uint8>(Padding);
		FAES::EncryptData(Block.GetData(), Block.Num(), KeyBytes.GetData(), KeyBytes.Num());
		TestTrue(TEXT("Invalid PKCS#7 padding is rejected without falling back to zero trimming"),
			FLimenOnlineUtils::Decrypt(TEXT("LimenAES1:") + FBase64::Encode(Block), Key).IsEmpty());
	}
	for (int32 Padding = 1; Padding <= FAES::AESBlockSize; ++Padding)
	{
		TArray<uint8> Payload;
		Payload.Init(0, FAES::AESBlockSize - Padding);
		TArray<uint8> Block = Payload;
		while (Block.Num() < FAES::AESBlockSize) { Block.Add(static_cast<uint8>(Padding)); }
		FAES::EncryptData(Block.GetData(), Block.Num(), KeyBytes.GetData(), KeyBytes.Num());
		TestTrue(FString::Printf(TEXT("Accepts independently constructed padding length %d"), Padding),
			FLimenOnlineUtils::Decrypt(TEXT("LimenAES1:") + FBase64::Encode(Block), Key) == Payload);
	}
	return true;
}

/** @brief Measures encryption and decryption scaling across payload sizes. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenEncryptionScalingTest, "LimenPerformance.Online.Encryption.PayloadScaling",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter)

bool FLimenEncryptionScalingTest::RunTest(const FString& Parameters)
{
	for (const int32 Size : {16, 1024, 65536, 1048576})
	{
		TArray<uint8> Data;
		Data.SetNumUninitialized(Size);
		FRandomStream Random(20261205);
		for (auto& Byte : Data) { Byte = static_cast<uint8>(Random.RandRange(0, 255)); }
		Data.Last() = 0;
		const FString Key = TEXT("assessment-key-not-a-service-credential");
		const int32 Iterations = FMath::Max(4, 1048576 / Size);
		FString Cipher;
		double EncryptSeconds = 0;
		double DecryptSeconds = 0;
		bool bExact = true;
		for (int32 Index = 0; Index < Iterations; ++Index)
		{
			const double Start = FPlatformTime::Seconds();
			Cipher = FLimenOnlineUtils::Encrypt(Data, Key);
			const double Encrypted = FPlatformTime::Seconds();
			const auto Decoded = FLimenOnlineUtils::Decrypt(Cipher, Key);
			const double End = FPlatformTime::Seconds();
			EncryptSeconds += Encrypted - Start;
			DecryptSeconds += End - Encrypted;
			bExact &= Decoded == Data;
		}
		TestTrue(TEXT("Every binary payload round trip is exact"), bExact);
		AddInfo(FString::Printf(TEXT("Encryption bytes=%d ciphertext_chars=%d iterations=%d encrypt_ms=%.3f decrypt_ms=%.3f encrypt_MiB_s=%.3f decrypt_MiB_s=%.3f"),
			Size, Cipher.Len(), Iterations, EncryptSeconds * 1000, DecryptSeconds * 1000,
			Size * static_cast<double>(Iterations) / FMath::Max(EncryptSeconds, 1.e-9) / 1048576,
			Size * static_cast<double>(Iterations) / FMath::Max(DecryptSeconds, 1.e-9) / 1048576));
	}
	return true;
}

#endif