# Credits Data

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`:
  ```json
  { "Name": "LimenCore", "Enabled": true }
  ```
* **Module Dependency:** Add `"LimenCredits"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenCredits", "Core", "CoreUObject", "Engine", "DeveloperSettings" });
  ```
* **Required Setup:** Add your credits to `Config/DefaultLimen.ini`. Create the file if it does not exist:
  ```ini
  [/Script/LimenCredits.LimenCreditsDeveloperSettings]
  +CreditsSections=(Section=NSLOCTEXT("Credits", "Programming", "Programming"),Credits=(INVTEXT("Jane Doe"),INVTEXT("John Smith")))
  +CreditsSections=(Section=NSLOCTEXT("Credits", "Art", "Art"),Credits=(INVTEXT("Alex Johnson")))
  ```
  Sections and entries are returned in the order listed. `NSLOCTEXT` gives a heading a stable localization key, and `INVTEXT` marks a name as culture-invariant.

  You can instead fill in **Project Settings > Game > Limen Credits**. The editor writes the values to `Config/DefaultLimen.ini`.

## Minimal C++ Integration

The example is an actor that writes the configured credits to the log. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "Developer/LimenCreditsDeveloperSettings.h"
```

### 2. Core Usage

`CreditsPrinter.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CreditsPrinter.generated.h"

UCLASS()
class MYGAME_API ACreditsPrinter : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
```

`CreditsPrinter.cpp`:

```cpp
#include "CreditsPrinter.h"

#include "Developer/LimenCreditsDeveloperSettings.h"

DEFINE_LOG_CATEGORY_STATIC(LogCreditsPrinter, Log, All);

void ACreditsPrinter::BeginPlay()
{
	Super::BeginPlay();

	const TArray<FCreditSection> Sections = ULimenCreditsDeveloperSettings::GetCredits();

	UE_LOG(LogCreditsPrinter, Log, TEXT("Credit sections: %d"), Sections.Num());

	for (const FCreditSection& Section : Sections)
	{
		UE_LOG(LogCreditsPrinter, Log, TEXT("%s"), *Section.Section.ToString());

		for (const FText& Credit : Section.Credits)
		{
			UE_LOG(LogCreditsPrinter, Log, TEXT("  %s"), *Credit.ToString());
		}
	}
}
```

In a user interface, pass the `FText` values straight to your text widgets instead of converting them to `FString`.

### Blueprint Alternative

1. Call **Get Credits**, for example in your credits widget's **Construct** event.
2. Loop over the result with **For Each Loop**.
3. Use **Break CreditSection** to get `Section` and `Credits`, add a heading widget, then loop over `Credits` to add one line per entry.

## Verification

Place `ACreditsPrinter` in a level and press **Play**. With the configuration above and the source culture active, the Output Log shows:

```text
LogCreditsPrinter: Credit sections: 2
LogCreditsPrinter: Programming
LogCreditsPrinter:   Jane Doe
LogCreditsPrinter:   John Smith
LogCreditsPrinter: Art
LogCreditsPrinter:   Alex Johnson
```

## Common Pitfalls

* **`Credit sections: 0`.** The module ships no default entries. Check that the file is named `DefaultLimen.ini`, not `DefaultGame.ini`, and that the section header and the property name `CreditsSections` match exactly.
* **Credits missing from another machine or build.** Project Settings edits are written to `Config/DefaultLimen.ini`. Make sure that file is committed. See [Editing and Persistence](limen-credits-system-credits-data.md#editing-and-persistence).
* **Changes to `DefaultLimen.ini` do not appear.** A local `Saved/Config/<Platform>/Limen.ini` can override it. Check that file for an older `CreditsSections` value.
* **No credits screen appears.** The module only returns data. You must build the widget that displays it.
* **Calling `GetCredits()` repeatedly.** Every call copies all sections and entries. Read them once when you build the UI.

## Next Steps

* [Architecture: Credits Data](limen-credits-system-credits-data.md)
* [`ULimenCreditsDeveloperSettings` API Reference](limen-credits-api-ulimen-credits-developer-settings.md)
* [Module Overview](limen-credits-overview.md)
