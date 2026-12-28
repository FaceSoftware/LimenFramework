// Copyright Face Software. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/EngineVersionComparison.h"
#include "Engine/Engine.h"
#include "Engine/DebugCameraController.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Settings/LimenKeyBind.h"
#include "Subsystems/LimenKeyBindSubsystem.h"

// EAutomationTestFlags_ApplicationContextMask only exists from UE 5.5.
#if UE_VERSION_OLDER_THAN(5, 5, 0)
#define LIMEN_KEYBIND_TEST_CONTEXT_MASK EAutomationTestFlags::ApplicationContextMask
#else
#define LIMEN_KEYBIND_TEST_CONTEXT_MASK EAutomationTestFlags_ApplicationContextMask
#endif

struct FLimenKeyBindTestAccess
{
	static void AddContext(ULimenKeyBindSubsystem* Subsystem, UInputMappingContext* Context)
	{
		Subsystem->MappingContexts.Emplace(Context);
	}
	static void AddPawn(ULimenKeyBindSubsystem* Subsystem, UClass* Class, UInputMappingContext* Context)
	{
		Subsystem->PawnMappingContexts.Add(TSoftClassPtr<APawn>(Class), Context);
	}
	static void AddController(ULimenKeyBindSubsystem* Subsystem, UClass* Class, UInputMappingContext* Context)
	{
		Subsystem->PlayerMappingContexts.Add(TSoftClassPtr<APlayerController>(Class), Context);
	}
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInputMappingLookupTest, "Limen.Input.Mappings.Lookup",
	LIMEN_KEYBIND_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenInputMappingLookupTest::RunTest(const FString& Parameters)
{
	auto* Subsystem = NewObject<ULimenKeyBindSubsystem>(NewObject<ULocalPlayer>(GEngine));
	auto* First = NewObject<UInputMappingContext>(Subsystem);
	auto* Second = NewObject<UInputMappingContext>(Subsystem);
	auto* Action = NewObject<UInputAction>(Subsystem);
	auto* Missing = NewObject<UInputAction>(Subsystem);
	FLimenKeyBindTestAccess::AddContext(Subsystem, First);
	FLimenKeyBindTestAccess::AddContext(Subsystem, Second);
	Second->MapKey(Action, EKeys::SpaceBar);
	TestEqual(TEXT("Lookup searches beyond the first context"), Subsystem->GetInputMappingByAction(Action), Second);
	TestNull(TEXT("Missing action returns no context"), Subsystem->GetInputMappingByAction(Missing));
	TestNull(TEXT("Null action returns no context"), Subsystem->GetInputMappingByAction(nullptr));
	TestEqual(TEXT("Mapping lookup returns the bound key"), Subsystem->GetActionKeyMappingByAction(Action).Key, EKeys::SpaceBar);
	First->MapKey(Action, EKeys::Enter);
	TestEqual(TEXT("Duplicate actions use the first registered context"), Subsystem->GetInputMappingByAction(Action), First);
	TestEqual(TEXT("Mapping accessor follows the same context order"), Subsystem->GetActionKeyMappingByAction(Action).Key, EKeys::Enter);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInputMappingReplacementTest, "Limen.Input.Mappings.Replacement",
	LIMEN_KEYBIND_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenInputMappingReplacementTest::RunTest(const FString& Parameters)
{
	auto* Subsystem = NewObject<ULimenKeyBindSubsystem>(NewObject<ULocalPlayer>(GEngine));
	auto* Context = NewObject<UInputMappingContext>(Subsystem);
	auto* Action = NewObject<UInputAction>(Subsystem);
	auto* Other = NewObject<UInputAction>(Subsystem);
	Context->MapKey(Action, EKeys::SpaceBar);
	Context->MapKey(Other, EKeys::Escape);
	FLimenKeyBindTestAccess::AddContext(Subsystem, Context);
	FEnhancedActionKeyMapping Replacement(Action, EKeys::Enter);
	TestTrue(TEXT("Matching action can be rebound"), Subsystem->SetActionKeyMappingByAction(Action, Replacement));
	TestEqual(TEXT("Rebinding changes the live mapping"), Context->GetMapping(0).Key, EKeys::Enter);
	TestEqual(TEXT("Unrelated mapping is unchanged"), Context->GetMapping(1).Key, EKeys::Escape);
	TestEqual(TEXT("Rebinding preserves mapping count"), Context->GetMappings().Num(), 2);
	TestFalse(TEXT("Unknown action cannot be rebound"), Subsystem->SetActionKeyMappingByAction(NewObject<UInputAction>(), Replacement));
	TestFalse(TEXT("Null target cannot be rebound"), Subsystem->SetActionKeyMappingByAction(nullptr, Replacement));
	TestFalse(TEXT("Replacement cannot change the action identity"), Subsystem->SetActionKeyMappingByAction(Action, FEnhancedActionKeyMapping(Other, EKeys::Tab)));
	TestFalse(TEXT("Replacement cannot clear the action identity"), Subsystem->SetActionKeyMappingByAction(Action, FEnhancedActionKeyMapping()));
	TestTrue(TEXT("Rejected replacement retains action"), Context->GetMapping(0).Action.Get() == Action);
	TestEqual(TEXT("Rejected replacement retains key"), Context->GetMapping(0).Key, EKeys::Enter);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInputMappingClassTest, "Limen.Input.Mappings.ClassSpecificity",
	LIMEN_KEYBIND_TEST_CONTEXT_MASK | EAutomationTestFlags::ProductFilter)

bool FLimenInputMappingClassTest::RunTest(const FString& Parameters)
{
	auto* Subsystem = NewObject<ULimenKeyBindSubsystem>(NewObject<ULocalPlayer>(GEngine));
	auto* Base = NewObject<UInputMappingContext>(Subsystem);
	auto* Specific = NewObject<UInputMappingContext>(Subsystem);
	FLimenKeyBindTestAccess::AddPawn(Subsystem, APawn::StaticClass(), Base);
	FLimenKeyBindTestAccess::AddPawn(Subsystem, ACharacter::StaticClass(), Specific);
	FLimenKeyBindTestAccess::AddController(Subsystem, APlayerController::StaticClass(), Base);
	FLimenKeyBindTestAccess::AddController(Subsystem, ADebugCameraController::StaticClass(), Specific);
	TestEqual(TEXT("Specific pawn mapping wins over earlier base mapping"), Subsystem->GetPawnInputMappingContext<ACharacter>(), Specific);
	TestEqual(TEXT("Base pawn still resolves its own mapping"), Subsystem->GetPawnInputMappingContext<APawn>(), Base);
	TestEqual(TEXT("Specific controller mapping wins over base mapping"), Subsystem->GetPlayerInputMappingContext<ADebugCameraController>(), Specific);
	TestEqual(TEXT("Base controller still resolves its own mapping"), Subsystem->GetPlayerInputMappingContext<APlayerController>(), Base);
	TestNull(TEXT("Null pawn is safe"), Subsystem->GetPawnInputMappingContext(static_cast<const APawn*>(nullptr)));
	TestNull(TEXT("Null controller is safe"), Subsystem->GetPlayerInputMappingContext(static_cast<const APlayerController*>(nullptr)));
	TestNull(TEXT("Null pawn class is safe"), Subsystem->GetPawnInputMappingContext(TSubclassOf<APawn>()));
	TestNull(TEXT("Null controller class is safe"), Subsystem->GetPlayerInputMappingContext(TSubclassOf<APlayerController>()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenInputMappingSerializationTest, "Limen.Input.Mappings.KeySerialization",
	LIMEN_KEYBIND_TEST_CONTEXT_MASK | EAutomationTestFlags::EngineFilter)

bool FLimenInputMappingSerializationTest::RunTest(const FString& Parameters)
{
	for (const FKey& Key : { EKeys::SpaceBar, EKeys::LeftMouseButton, EKeys::Gamepad_FaceButton_Bottom, EKeys::Invalid })
	{
		auto* Action = NewObject<UInputAction>();
		FSaveableEnhancedActionKeyMapping Source(FEnhancedActionKeyMapping(Action, Key));
		TArray<uint8> Bytes;
		FMemoryWriter Writer(Bytes);
		Source.Serialize(Writer);
		TestFalse(TEXT("Writing key succeeds"), Writer.IsError());
		FSaveableEnhancedActionKeyMapping Loaded(FEnhancedActionKeyMapping(Action, EKeys::Escape));
		FMemoryReader Reader(Bytes);
		Loaded.Serialize(Reader);
		TestFalse(TEXT("Reading key succeeds"), Reader.IsError());
		TestEqual(TEXT("Keyboard, mouse, gamepad and unbound keys round trip"), Loaded.Key, Key);
		TestTrue(TEXT("Loading key does not replace the configured action"), Loaded.Action.Get() == Action);
		TestEqual(TEXT("Reader consumes exactly the serialized key"), Reader.Tell(), static_cast<int64>(Bytes.Num()));
	}
	return true;
}

#undef LIMEN_KEYBIND_TEST_CONTEXT_MASK

#endif