// Copyright FaceSoftware. All Rights Reserved.

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/LimenUpgradeTestTypes.h"
#include "Components/LimenCreditsComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/AutomationTest.h"
#include "Subsystems/LimenGlobalRandomStreamSubsystem.h"

namespace
{
	/** Owns a minimal world and actor for upgrade automation tests. */
	struct FUpgradeTestWorld
	{
		UWorld* World;
		AActor* Owner;
		/** Creates a test world and its owning actor. */
		FUpgradeTestWorld()
		{
			const UWorld::InitializationValues Values = UWorld::InitializationValues()
				.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
				.CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).SetTransactional(false);
			World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true, ERHIFeatureLevel::Num, &Values);
			Owner = World->SpawnActor<AActor>();
		}

		/** Destroys the test world after the test completes. */
		~FUpgradeTestWorld() { World->DestroyWorld(false); }
	};

	/** Creates a float curve with keys at levels zero, one, and two. */
	UCurveFloat* MakeUpgradeCurve(float AtZero, float AtOne, float AtTwo)
	{
		UCurveFloat* Curve = NewObject<UCurveFloat>();
		Curve->FloatCurve.AddKey(0.f, AtZero);
		Curve->FloatCurve.AddKey(1.f, AtOne);
		Curve->FloatCurve.AddKey(2.f, AtTwo);
		return Curve;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenCreditsTransactionsTest, "Limen.Upgrades.Credits.Transactions",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies credit deposits, withdrawals, and balance formatting. */
bool FLimenCreditsTransactionsTest::RunTest(const FString& Parameters)
{
	FUpgradeTestWorld Context;
	ULimenUpgradeTestCredits* Credits = NewObject<ULimenUpgradeTestCredits>(Context.Owner);
	Credits->DepositCredits(100);
	Credits->SetCreditsMultiplier(1.5f);
	Credits->DepositCredits(3);
	TestEqual(TEXT("Deposit multiplier is floored"), Credits->GetCredits(), int64(104));
	TestFalse(TEXT("Insufficient balance rejects withdrawal"), Credits->WithdrawCredits(105));
	TestEqual(TEXT("Rejected withdrawal preserves balance"), Credits->GetCredits(), int64(104));
	TestTrue(TEXT("Exact balance can be withdrawn"), Credits->WithdrawCredits(104));
	TestEqual(TEXT("Exact withdrawal empties balance"), Credits->GetCredits(), int64(0));
	Credits->DepositCredits(-100);
	TestEqual(TEXT("Negative deposit leaves balance unchanged"), Credits->GetCredits(), int64(0));
	Credits->SetCreditsMultiplier(-1.f);
	Credits->DepositCredits(100);
	TestEqual(TEXT("Negative multiplier cannot remove credits"), Credits->GetCredits(), int64(0));
	Credits->AllowNegativeBalance();
	TestFalse(TEXT("Negative withdrawal cannot mint credits"), Credits->WithdrawCredits(-1));
	TestEqual(TEXT("Invalid withdrawal leaves balance unchanged"), Credits->GetCredits(), int64(0));
	TestEqual(TEXT("Balance string agrees with numeric balance"), Credits->GetCreditsString(), FString(TEXT("0")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenUpgradeMultiplierHistoryTest, "Limen.Upgrades.MultiplierHistory",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies multiplier changes preserve historical level calculations. */
bool FLimenUpgradeMultiplierHistoryTest::RunTest(const FString& Parameters)
{
	ULimenUpgradeTestUpgrade* Upgrade = NewObject<ULimenUpgradeTestUpgrade>();
	Upgrade->Configure(MakeUpgradeCurve(10.f, 20.f, 30.f), MakeUpgradeCurve(5.f, 10.f, 15.f));
	TestEqual(TEXT("Level zero uses current cost multiplier before any change"), Upgrade->GetCost(0), 10);
	TestEqual(TEXT("Level zero uses current value multiplier before any change"), Upgrade->GetUpgradeValue(0), 5.f);
	Upgrade->SetCostMultiplier(2.f);
	TestEqual(TEXT("Current level retains previous cost multiplier"), Upgrade->GetCost(0), 10);
	TestEqual(TEXT("Next level uses new cost multiplier"), Upgrade->GetCost(1), 40);
	Upgrade->SetValueMultiplier(3.f);
	TestEqual(TEXT("Current level retains previous value multiplier"), Upgrade->GetUpgradeValue(0), 5.f);
	TestEqual(TEXT("Next level uses new value multiplier"), Upgrade->GetUpgradeValue(1), 30.f);
	TestEqual(TEXT("Value multiplier does not overwrite cost history"), Upgrade->GetCost(0), 10);
	Upgrade->SetValueMultiplier(4.f);
	TestEqual(TEXT("Repeated value change preserves previous multiplier for current level"), Upgrade->GetUpgradeValue(0), 15.f);
	TestEqual(TEXT("Repeated value change updates next level"), Upgrade->GetUpgradeValue(1), 40.f);
	TestEqual(TEXT("Repeated value changes do not affect future costs"), Upgrade->GetCost(1), 40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenUpgradePurchaseTest, "Limen.Upgrades.PurchaseAndLimits",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies purchase validation, payment, level progression, and limits. */
bool FLimenUpgradePurchaseTest::RunTest(const FString& Parameters)
{
	FUpgradeTestWorld Context;
	APlayerController* Controller = Context.World->SpawnActor<APlayerController>();
	APawn* Pawn = Context.World->SpawnActor<APawn>();
	ULimenCreditsComponent* Credits = NewObject<ULimenCreditsComponent>(Context.Owner);
	ULimenUpgradeTestUpgrade* Upgrade = NewObject<ULimenUpgradeTestUpgrade>(Context.Owner);
	TestFalse(TEXT("Missing curves reject purchase"), Upgrade->CanApplyUpgrade(Controller, Pawn, Credits));
	Upgrade->Configure(MakeUpgradeCurve(0.f, 20.f, 40.f), MakeUpgradeCurve(0.f, 10.f, 25.f), 2);
	TestFalse(TEXT("Missing wallet rejects purchase"), Upgrade->CanApplyUpgrade(Controller, Pawn, nullptr));
	TestFalse(TEXT("Insufficient credits reject purchase"), Upgrade->CanApplyUpgrade(Controller, Pawn, Credits));
	Credits->DepositCredits(60);
	TestFalse(TEXT("Missing controller rejects purchase"), Upgrade->CanApplyUpgrade(nullptr, Pawn, Credits));
	TestFalse(TEXT("Missing pawn rejects purchase"), Upgrade->CanApplyUpgrade(Controller, nullptr, Credits));
	TestTrue(TEXT("Funded purchase is allowed"), Upgrade->CanApplyUpgrade(Controller, Pawn, Credits));
	Upgrade->ProcessUpgrade(Controller, Pawn, Credits);
	TestEqual(TEXT("Purchase advances level"), Upgrade->GetCurrentUpgradeLevel(), 1);
	TestEqual(TEXT("Purchase charges next-level cost once"), Credits->GetCredits(), int64(40));
	TestEqual(TEXT("Purchase applies next-level value"), Upgrade->AppliedValue, 10.f);
	Upgrade->ProcessUpgrade(Controller, Pawn, Credits);
	TestEqual(TEXT("Second purchase reaches maximum"), Upgrade->GetCurrentUpgradeLevel(), 2);
	TestEqual(TEXT("Second purchase charges remaining credits"), Credits->GetCredits(), int64(0));
	TestEqual(TEXT("Upgrade applied exactly once per purchase"), Upgrade->AppliedCount, 2);
	Credits->DepositCredits(1000);
	TestFalse(TEXT("Maximum level rejects even a funded purchase"), Upgrade->CanApplyUpgrade(Controller, Pawn, Credits));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenUpgradeShopGenerationTest, "Limen.Upgrades.Shop.Generation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies limited and unlimited shop offer generation. */
bool FLimenUpgradeShopGenerationTest::RunTest(const FString& Parameters)
{
	FUpgradeTestWorld Context;
	ULimenUpgradeTestShop* Shop = NewObject<ULimenUpgradeTestShop>(Context.Owner);
	const TArray<TSubclassOf<ULimenUpgrade>> Catalog = {ULimenUpgrade::StaticClass(), ULimenUpgradeTestUpgrade::StaticClass()};
	ULimenGlobalRandomStreamSubsystem* Random = ULimenGlobalRandomStreamSubsystem::Get();
	const FRandomStream SavedStream = Random->GetGlobalRandomStream().Get();
	Random->SetSeed(751);
	Shop->Configure(Catalog, true, 1);
	TestEqual(TEXT("Limited shop generates requested quantity"), Shop->GenerateAvailableUpgrades().Num(), 1);
	TestEqual(TEXT("Repeated generation replaces previous entries"), Shop->GenerateAvailableUpgrades().Num(), 1);
	Shop->Configure({}, true, 1);
	TestTrue(TEXT("Empty catalog clears cached offerings"), Shop->GenerateAvailableUpgrades().IsEmpty());
	Shop->Configure(Catalog, false, 1);
	TestTrue(TEXT("Unlimited shop exposes entire catalog"), Shop->GenerateAvailableUpgrades() == Catalog);
	Shop->Configure(Catalog, true, 20);
	const auto& Offerings = Shop->GenerateAvailableUpgrades();
	TestEqual(TEXT("Requested quantity clamps to catalog size"), Offerings.Num(), Catalog.Num());
	if (Offerings.Num() == 2)
	{
		TestTrue(TEXT("Limited offerings are unique"), Offerings[0] != Offerings[1]);
	}
	Shop->Configure(Catalog, true, 0);
	TestTrue(TEXT("Zero quantity yields no offerings"), Shop->GenerateAvailableUpgrades().IsEmpty());
	Random->GetGlobalRandomStream().Get() = SavedStream;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLimenUpgradeShopRerollTest, "Limen.Upgrades.Shop.RerollAffordability",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Verifies reroll affordability and charging behavior. */
bool FLimenUpgradeShopRerollTest::RunTest(const FString& Parameters)
{
	FUpgradeTestWorld Context;
	ULimenUpgradeTestShop* Shop = NewObject<ULimenUpgradeTestShop>(Context.Owner);
	ULimenCreditsComponent* Credits = NewObject<ULimenCreditsComponent>(Context.Owner);
	TestFalse(TEXT("Missing wallet cannot reroll"), Shop->CanRerollShop(nullptr));
	Credits->DepositCredits(Shop->GetRerollCost() - 1);
	TestFalse(TEXT("Below-cost balance cannot reroll"), Shop->CanRerollShop(Credits));
	Credits->DepositCredits(1);
	TestTrue(TEXT("Exact-cost balance can reroll"), Shop->CanRerollShop(Credits));
	Shop->RerollShop(Credits);
	TestEqual(TEXT("Reroll charges the cost once"), Credits->GetCredits(), int64(0));
	TestFalse(TEXT("Spent wallet cannot reroll again"), Shop->CanRerollShop(Credits));
	return true;
}

#endif