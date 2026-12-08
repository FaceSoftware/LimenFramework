// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenModalTestTypes.h"
#include "Engine/World.h"
#include "Subsystems/LimenModalsSubsystem.h"
#include "Misc/AutomationTest.h"

/** @brief Verifies modal parameters and accepted/rejected response delivery. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenModalResponseTest, "Limen.Modals.NativeParamsAndResults",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Checks parameter updates and delivery of accepted and rejected modal responses. */
bool FLimenModalResponseTest::RunTest(const FString& Parameters)
{
	ULimenTestNativeModal* Modal = NewObject<ULimenTestNativeModal>();
	int32 Responses = 0;
	bool bLastAccepted = false;
	const FDelegateHandle Handle = Modal->OnModalResponseReceived.AddLambda([&](ULimenGenericModalWidget* Sender, bool bAccepted)
	{
		TestTrue(TEXT("Response identifies originating modal"), Sender == Modal);
		++Responses;
		bLastAccepted = bAccepted;
	});
	Modal->SetParams(FModalParams(FString(TEXT("Confirm")), FString(TEXT("First request"))));
	TestEqual(TEXT("Parameters delivered before response"), Modal->ParamUpdates, 1);
	TestEqual(TEXT("Native view receives title"), Modal->LastParams.Title.ToString(), FString(TEXT("Confirm")));
	Modal->Respond(true);
	TestTrue(TEXT("Acceptance is preserved"), bLastAccepted);
	Modal->SetParams(FModalParams(FText::FromString(TEXT("Consent")), FText::FromString(TEXT("Replacement request"))));
	Modal->Respond(false);
	TestFalse(TEXT("Rejection is preserved"), bLastAccepted);
	TestEqual(TEXT("Both requests respond"), Responses, 2);
	TestEqual(TEXT("Replacement parameters are delivered"), Modal->ParamUpdates, 2);
	TestEqual(TEXT("Old request content is replaced"), Modal->LastParams.Content.ToString(), FString(TEXT("Replacement request")));
	Modal->OnModalResponseReceived.Remove(Handle);
	Modal->Respond(true);
	TestEqual(TEXT("Detached subscriber is not called"), Responses, 2);
	return true;
}

/** @brief Verifies async modal actions safely finish when their world context is invalid or lacks a game instance. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenModalInvalidContextTest, "Limen.Modals.AsyncInvalidContext",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Checks async modal actions terminate safely for invalid world contexts. */
bool FLimenModalInvalidContextTest::RunTest(const FString& Parameters)
{
	ULimenTestNativeModal* Listener = NewObject<ULimenTestNativeModal>();
	UConfirmationModalAsyncAction* Confirmation = UConfirmationModalAsyncAction::DisplayConfirmationModal(nullptr, FModalParams());
	UConsentModalAsyncAction* Consent = UConsentModalAsyncAction::DisplayConsentModal(Listener, FModalParams());
	if (!TestNotNull(TEXT("Invalid confirmation context still returns a safely activatable action"), Confirmation)
		|| !TestNotNull(TEXT("Invalid consent context still returns a safely activatable action"), Consent))
	{
		return false;
	}
	Confirmation->OnModalDismissed.AddDynamic(Listener, &ULimenTestNativeModal::ConfirmationReceived);
	Consent->OnModalDismissed.AddDynamic(Listener, &ULimenTestNativeModal::ConsentReceived);
	Confirmation->Activate();
	Consent->Activate();
	Confirmation->Activate();
	Consent->Activate();
	TestEqual(TEXT("Failed actions never invent successful responses"), Listener->AsyncResponses, 0);
	TestFalse(TEXT("Failed confirmation releases subscribers"), Confirmation->OnModalDismissed.IsBound());
	TestFalse(TEXT("Failed consent releases subscribers"), Consent->OnModalDismissed.IsBound());
	TestFalse(TEXT("Failed confirmation releases async lifetime"), Confirmation->HasAnyFlags(RF_StrongRefOnFrame));
	TestFalse(TEXT("Failed consent releases async lifetime"), Consent->HasAnyFlags(RF_StrongRefOnFrame));
	const UWorld::InitializationValues Values = UWorld::InitializationValues()
		.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
		.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
	UConfirmationModalAsyncAction* NoGameInstance = UConfirmationModalAsyncAction::DisplayConfirmationModal(World, FModalParams());
	NoGameInstance->OnModalDismissed.AddDynamic(Listener, &ULimenTestNativeModal::ConfirmationReceived);
	NoGameInstance->Activate();
	TestEqual(TEXT("World without game instance does not invent a result"), Listener->AsyncResponses, 0);
	TestFalse(TEXT("World without game instance releases subscribers"), NoGameInstance->OnModalDismissed.IsBound());
	TestFalse(TEXT("World without game instance releases async lifetime"), NoGameInstance->HasAnyFlags(RF_StrongRefOnFrame));
	World->DestroyWorld(false);
	return true;
}

#endif