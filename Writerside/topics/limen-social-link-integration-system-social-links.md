# Social Links

| |
:--- | :--- |
**Module** | `LimenSocialLinkIntegration` |
**Entry Point** | `ULimenSocialLinkSettings::GetSocialLink()` and `ULimenSocialLinkSettings::GetSocialLinks()` |
**Dependencies** | Public: `Core`, `DeveloperSettings`. Private: `CoreUObject`, `Engine`, `Slate`, `SlateCore` |

## Overview & Problem Solved

Menus often show buttons that lead to a community server, a website, or a store page. Those URLs, labels, and icons change independently of the menu that shows them. This system keeps them in the project's configuration, gives them an editing page in Project Settings, and returns them through two static functions.

Use it when the links are fixed project content: a flat, ordered list in which each entry has an identifier, an icon, a text, and a URL. It does not fit if the links must come from a server at runtime, differ by platform or region, or carry extra data, because `FSocialLink` has only those four members and the module does no filtering. It also does not display anything or open any URL.

## Architecture & Key Components

Type | Role |
:--- | :--- |
[`FSocialLink`](limen-social-link-integration-api-f-social-link.md) | Exported `BlueprintType` struct that describes one link. All members are `EditAnywhere, BlueprintReadWrite`. |
[`ULimenSocialLinkSettings`](limen-social-link-integration-api-ulimen-social-link-settings.md) | `UDeveloperSettings` subclass declared with `UCLASS(Config="Limen", DefaultConfig)`. Holds `SocialLinks` (`EditAnywhere, Config`) and provides the static, `BlueprintCallable` functions `GetSocialLink()` and `GetSocialLinks()`. |

Both types are declared in `Developer/LimenSocialLinkSettings.h` and carry `LIMENSOCIALLINKINTEGRATION_API`, so other modules can use them directly. The system has no subsystem, component, interface, data asset, or Gameplay Tag.

### FSocialLink members

Member | Type | Purpose |
:--- | :--- | :--- |
`Id` | `FName` | Identifier that `GetSocialLink()` matches against. |
`Image` | `TSoftObjectPtr<UTexture2D>` | Optional icon. A soft reference, so reading the link does not load the texture. |
`Text` | `FText` | Display text. |
`Hyperlink` | `FString` | Destination URL, stored as typed. |

The constructor is defaulted, so the defaults are the member types' own: `NAME_None`, an empty soft pointer, empty text, and an empty string.

### Project Settings and config file {id="project-settings-and-config-file"}

The settings page is placed by three overrides, plus a title and a description override in editor builds:

Function | Value |
:--- | :--- |
`GetContainerName()` | `Project` |
`GetCategoryName()` | `Game` |
`GetSectionName()` | `Limen - Social Link Integration` |
`GetSectionText()` (`WITH_EDITOR`) | The section name, built with `FText::FromName` |
`GetSectionDescription()` (`WITH_EDITOR`) | `Easily setup and access social links to display in-game.`, built with `FText::FromString` |

The header comments describe the title and description as localized, but neither `FText::FromName` nor `FText::FromString` produces localizable text.

The `Game` category only decides where the page appears in Project Settings. It does not decide the config file. The class uses the custom config name `Limen`, and because it is declared `DefaultConfig`, edits made on the Project Settings page are saved to `Config/DefaultLimen.ini`. Commit that file to share the links with your team. You can also edit it by hand.

## Lifecycle & Data Flow

### 1. Initialization

The module has no boot logic: `FLimenSocialLinkIntegrationModule::StartupModule()` is empty. The engine creates the class default object of `ULimenSocialLinkSettings` and loads the `Limen` config hierarchy into it. The project file in that hierarchy is `Config/DefaultLimen.ini`, under this section:

```ini
[/Script/LimenSocialLinkIntegration.LimenSocialLinkSettings]
```

The module's source sets no default entries, so `SocialLinks` is empty until configuration supplies them.

### 2. Runtime Execution

Both functions read the class default object, `GetDefault<ULimenSocialLinkSettings>()`, and assert with `check` that it is not null.

**Lookup by identifier:** `GetSocialLink(Id, OutLink)`

1. It searches `SocialLinks` in configured order with `FindByPredicate`, comparing each entry's `Id` with the requested one.
2. If no entry matches, it returns `false` and leaves `OutLink` unchanged.
3. Otherwise it copies the first matching entry into `OutLink` and returns `true`.

**Enumeration:** `GetSocialLinks()`

1. It returns a `const` reference to `SocialLinks` itself. C++ callers that bind it to a reference copy nothing. Blueprint receives a copy.
2. The order is the configured order, and duplicates are kept.

Nothing is cached, sorted, or validated, neither function loads the icon, and no delegate fires. Each call reflects the current content of the default object.

### 3. Teardown

The system owns no handles, delegates, timers, or spawned objects. `ShutdownModule()` is empty, and the default object is managed by the engine.

## Decoupling & Extension Points

* **Presentation is separate.** The module has no dependency on UMG and none on other Limen modules. Any widget, actor, or tool can read the data.
* **Opening links is separate.** Your code decides how to open `Hyperlink`, for example with `FPlatformProcess::LaunchURL` or the Blueprint **Launch URL** node.
* **Icon loading is separate.** Your code decides when and how to load `Image`, synchronously or asynchronously.
* **Runtime changes from C++.** `SocialLinks` is a public member, so C++ can change it through `GetMutableDefault<ULimenSocialLinkSettings>()`. Later calls see the change. It is in memory only unless your code also saves the config.
* **No extension hooks.** The class declares no virtual lookup methods, events, or delegates. Both functions always read the default object of `ULimenSocialLinkSettings`, so subclassing does not redirect the data.

## Limitations & Edge Cases

* **Identifiers are case-insensitive.** `FName` comparison ignores case, so `Discord` and `discord` match the same entry.
* **Duplicate identifiers.** The first entry in configured order wins. The others are reachable only through `GetSocialLinks()`.
* **`None` identifier.** `NAME_None` gets no special treatment. It matches nothing when every entry has an `Id`, but it returns the first entry whose `Id` was left unset.
* **No validation.** Empty identifiers, text, or URLs and malformed URLs are returned as configured. Check `Hyperlink` before you open it.
* **Reference and pointer lifetime.** The reference from `GetSocialLinks()` points at the live array. Pointers to its elements can become invalid if the array is changed, by code or by editing Project Settings. Copy the data if you need to keep it.
* **Local overrides.** A `SocialLinks` value in `Saved/Config/<Platform>/Limen.ini` takes precedence over the project file on that machine.
* **Icons and packaging.** The module does not register the icon textures with the cooker or the Asset Manager. Check that they appear in a packaged build.
  <!-- TODO: verify whether textures referenced only from DefaultLimen.ini are cooked automatically -->
* **Threading.** There is no synchronization. Access the data from the game thread, especially if your code changes it at runtime.
* **Replication.** Nothing is replicated. Each game instance reads its own configuration.

## Related

* [Quick Start: Social Links](limen-social-link-integration-quickstart-social-links.md)
* [Module Overview](limen-social-link-integration-overview.md)
