#if WITH_DEV_AUTOMATION_TESTS

#include "BackendBridges/LimenJsonBackendBridge.h"

#include "Misc/AutomationTest.h"

/** @brief Verifies backend URL construction and default headers. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendConfigTest,
	"Limen.Online.Backend.ConfigUrlAndDefaults",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenBackendConfigTest::RunTest(const FString& Parameters)
{
	FBackendConfig Config;
	TestEqual(TEXT("Default local URL"), Config.GetURL(), FString(TEXT("http://127.0.0.1")));
	TestEqual(TEXT("JSON content type"), Config.GlobalHeaders.FindRef(TEXT("Content-Type")), FString(TEXT("application/json")));
	TestEqual(TEXT("JSON accept type"), Config.GlobalHeaders.FindRef(TEXT("Accept")), FString(TEXT("application/json")));
	Config.TargetAddress = TEXT("example.invalid");
	Config.TargetPort = 8080;
	TestEqual(TEXT("Custom HTTP port"), Config.GetURL(), FString(TEXT("http://example.invalid:8080")));
	Config.bUseSecureConnection = true;
	Config.TargetPort = 443;
	TestEqual(TEXT("Default HTTPS port is omitted"), Config.GetURL(), FString(TEXT("https://example.invalid")));
	Config.TargetPort = 80;
	TestEqual(TEXT("HTTP port remains explicit on HTTPS"), Config.GetURL(), FString(TEXT("https://example.invalid:80")));
	Config.bUseSecureConnection = false;
	Config.TargetPort = 443;
	TestEqual(TEXT("HTTPS port remains explicit on HTTP"), Config.GetURL(), FString(TEXT("http://example.invalid:443")));
	return true;
}

/** @brief Verifies offline configuration updates and capacity rejection. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenBackendOfflineConfigurationTest,
	"Limen.Online.Backend.ConfigurationAndDisabledCapacity",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FLimenBackendOfflineConfigurationTest::RunTest(const FString& Parameters)
{
	ULimenJsonBackendBridge* Bridge = NewObject<ULimenJsonBackendBridge>();
	FBackendConfig Config;
	Config.TargetAddress = TEXT("example.invalid");
	Config.TargetPort = 8443;
	Config.EncryptionKey = TEXT("initial-key");
	Config.bUseSecureConnection = true;
	Config.MaxPendingRequestsAllowed = 0;
	Bridge->InitializeBackend(Config);
	TestEqual(TEXT("Initial address"), Bridge->GetTargetAddress(), Config.TargetAddress);
	TestEqual(TEXT("Initial port"), Bridge->GetTargetPort(), Config.TargetPort);
	TestEqual(TEXT("Initial key"), Bridge->GetEncryptionKey(), Config.EncryptionKey);
	TestTrue(TEXT("Initial secure flag"), Bridge->IsUsingSecureConnection());
	Bridge->SetTargetAddress(TEXT("localhost"));
	Bridge->SetTargetPort(8080);
	Bridge->SetEncryptionKey(TEXT("replacement-key"));
	Bridge->SetUseSecureConnection(false);
	TestEqual(TEXT("Updated address"), Bridge->GetTargetAddress(), FString(TEXT("localhost")));
	TestEqual(TEXT("Updated port"), Bridge->GetTargetPort(), 8080);
	TestEqual(TEXT("Updated key"), Bridge->GetEncryptionKey(), FString(TEXT("replacement-key")));
	TestFalse(TEXT("Updated secure flag"), Bridge->IsUsingSecureConnection());
	bool bCallbackCalled = false;
	ILimenBackendInterface::FOnBackendResponse Callback;
	Callback.BindLambda([&bCallbackCalled](int32, const FString&) { bCallbackCalled = true; });
	TestFalse(TEXT("Zero capacity rejects without starting HTTP"),
		Bridge->SendRequest(ILimenBackendInterface::EHttpVerb::GET, TEXT("/offline"), nullptr, Callback));
	TestFalse(TEXT("Rejected request does not invoke callback"), bCallbackCalled);
	return true;
}

#endif