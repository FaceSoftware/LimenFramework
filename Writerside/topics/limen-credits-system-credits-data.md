# Credits Data

| |
:--- | :--- |
**Module** | `LimenCredits` |
**Entry Point** | `ULimenCreditsDeveloperSettings::GetCredits()` |
**Dependencies** | Public: `Core`, `DeveloperSettings`. Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

## Overview & Problem Solved

A credits screen needs a list of headings and names that can change without editing code or widget layouts. This system keeps that list in the project's configuration, gives it an editing page in Project Settings, and returns it through one static function.

Use it when the credits are fixed project content: an ordered list of sections, each with a heading and text entries. It does not fit if you need per-entry images, roles stored separately from names, nested sections, or timing data, because `FCreditSection` has only a heading and a flat array of text. It also does not display anything.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`FCreditSection`](limen-credits-api-fcredit-section.md) | `BlueprintType` struct with a `Section` heading (`FText`) and a `Credits` list (`TArray<FText>`). Both members are `EditAnywhere, BlueprintReadOnly`. |
[`ULimenCreditsDeveloperSettings`](limen-credits-api-ulimen-credits-developer-settings.md) | `UDeveloperSettings` subclass declared with `UCLASS(Config=Limen, DefaultConfig)`. Holds `CreditsSections` (`EditAnywhere, Config`) and provides `GetCredits()` (`BlueprintCallable`, static). |

The settings page is placed by three overrides, plus a title override in editor builds:

Function | Value |
:--- | :--- |
`GetContainerName()` | `Project` |
`GetCategoryName()` | `Game` |
`GetSectionName()` | `Limen Credits` |
`GetSectionText()` (`WITH_EDITOR`) | `Limen Credits`, built with `FText::FromString`, so this title is not localized |

The `Game` category only decides where the page appears in Project Settings. It does not decide the config file: the class uses the custom config name `Limen`, not `Game`.

## Lifecycle & Data Flow

### Initialization

The module has no boot logic: [`FLimenCreditsModule::StartupModule()`](limen-credits-api-flimen-credits-module.md) is empty. The engine creates the class default object of `ULimenCreditsDeveloperSettings` and loads the `Limen` config hierarchy into it. The project file in that hierarchy is `Config/DefaultLimen.ini`, under this section:

```ini
[/Script/LimenCredits.LimenCreditsDeveloperSettings]
```

The module sets no default entries, so `CreditsSections` is empty until the project configures it.

### Runtime Execution

1. A caller invokes `ULimenCreditsDeveloperSettings::GetCredits()`.
2. The function reads `GetDefault<ULimenCreditsDeveloperSettings>()->CreditsSections`.
3. It returns the array **by value**, so the caller receives its own copy in configured order.

Nothing is cached, filtered, sorted, or validated, and no delegate fires. Each call reflects the current content of the default object.

### Teardown

The system owns no handles, delegates, timers, or spawned objects. `ShutdownModule()` is empty, and the default object is managed by the engine.

### Editing and Persistence

The class is declared with `Config=Limen` and `DefaultConfig`, so changes made on the **Project Settings > Game > Limen Credits** page are written to the project's `Config/DefaultLimen.ini`. You can also edit that file by hand.

<note>
<p>Commit <code>Config/DefaultLimen.ini</code> to source control so that other machines and builds receive the same credits.</p>
</note>

## Decoupling & Extension Points

* **Presentation is separate.** The module has no dependency on UMG and none on other Limen modules. Any widget, actor, or tool can read the data.
* **Runtime additions from C++.** `CreditsSections` is a public member, so C++ can append to it through `GetMutableDefault<ULimenCreditsDeveloperSettings>()`. Later `GetCredits()` calls include the addition. The change is in memory only unless your code also saves the config.
* **Blueprint access is read-only.** Blueprints call `GetCredits()` and break each `FCreditSection`. `CreditsSections` itself is not Blueprint-visible, and the struct members cannot be set from Blueprint.
* **Subclassing does not redirect the data.** The class declares no extension hooks, and `GetCredits()` always reads the default object of `ULimenCreditsDeveloperSettings`, not that of a subclass.

## Limitations & Edge Cases

* **Copy cost.** `GetCredits()` copies the outer array and every inner array. Call it once when building the UI, not every tick. C++ callers that only read can use `GetDefault<ULimenCreditsDeveloperSettings>()->CreditsSections` by reference.
* **Local overrides.** A value in `Saved/Config/<Platform>/Limen.ini` takes precedence over `Config/DefaultLimen.ini` on that machine. Project Settings does not write there for this class, but a leftover or manually saved value can make one machine show different credits.
* **No validation.** Empty headings, empty sections, and duplicate entries are returned as configured.
* **Threading.** There is no synchronization. Access the data from the game thread, especially if your code changes it at runtime.
* **Replication.** Nothing is replicated. Each game instance reads its own configuration.

## Related

* [Quick Start: Credits Data](limen-credits-quickstart-credits-data.md)
* [Module Overview](limen-credits-overview.md)
