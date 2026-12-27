# ULimenSocialLinkSettings

| |
:--- | :--- |
**Module** | `LimenSocialLinkIntegration` |
**Header** | `#include "Developer/LimenSocialLinkSettings.h"` |
**Inherits** | `UDeveloperSettings` |
**Reflection** | `UCLASS(Config="Limen", DefaultConfig)` |

## Purpose & Role

`ULimenSocialLinkSettings` is the project settings container for the game's social links. Its `SocialLinks` array is configurable in the editor and stored in the `Limen` config category. The settings UI appears under **Project Settings > Game > Limen - Social Link Integration**.

The class exposes static accessors backed by the class default object (CDO), so callers do not create or own a settings instance. It supplies link data only: it does not display links, load their optional images, or open their destinations.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SocialLinks` | `TArray<FSocialLink>` | No explicit initializer; values come from the settings default object and project configuration | `EditAnywhere, Config` | Configurable collection of social links. `GetSocialLink()` searches this array and `GetSocialLinks()` exposes it for read-only enumeration. |

## Functions

### `GetSocialLink`

```cpp
static bool GetSocialLink(const FName& Id, FSocialLink& OutLink);
```

* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:**
  * `Id` — Identifier to match against each entry's `FSocialLink::Id`.
  * `OutLink` — Output value assigned only when a matching entry is found.
* **Returns:** `true` when an entry is found; otherwise `false`.
* **Behavior:** Reads the settings CDO's `SocialLinks` array and finds the first entry whose `Id` equals the requested name. On success it copies that entry to `OutLink`. On failure it returns `false` without changing `OutLink`. The implementation checks that the CDO pointer is non-null with `check` rather than returning a fallback result.

### `GetSocialLinks`

```cpp
static const TArray<FSocialLink>& GetSocialLinks();
```

* **Specifiers:** `UFUNCTION(BlueprintCallable)`.
* **Parameters:** None.
* **Returns:** A const reference to the `SocialLinks` array on the settings CDO.
* **Behavior:** Retrieves the CDO, checks that it is non-null with `check`, then returns its array by const reference; it does not make a copy. Entries retain their identity in that array, so callers should treat the returned array and its elements as read-only.

### `GetContainerName`

```cpp
virtual FName GetContainerName() const override;
```

* **Specifiers:** C++ only; overrides `UDeveloperSettings::GetContainerName()`.
* **Parameters:** None.
* **Returns:** `FName("Project")`.
* **Behavior:** Places the settings section in the Project Settings container.

### `GetCategoryName`

```cpp
virtual FName GetCategoryName() const override;
```

* **Specifiers:** C++ only; overrides `UDeveloperSettings::GetCategoryName()`.
* **Parameters:** None.
* **Returns:** `FName("Game")`.
* **Behavior:** Places the settings section in the Game category.

### `GetSectionName`

```cpp
virtual FName GetSectionName() const override;
```

* **Specifiers:** C++ only; overrides `UDeveloperSettings::GetSectionName()`.
* **Parameters:** None.
* **Returns:** `FName("Limen - Social Link Integration")`.
* **Behavior:** Supplies the section name used by the Project Settings UI and by `GetSectionText()` in editor builds.

### `GetSectionText`

```cpp
virtual FText GetSectionText() const override;
```

* **Specifiers:** C++ only; available only when `WITH_EDITOR` is defined.
* **Parameters:** None.
* **Returns:** `FText::FromName(GetSectionName())`.
* **Behavior:** Converts the section name to the localized editor label.

### `GetSectionDescription`

```cpp
virtual FText GetSectionDescription() const override;
```

* **Specifiers:** C++ only; available only when `WITH_EDITOR` is defined.
* **Parameters:** None.
* **Returns:** The text `Easily setup and access social links to display in-game.`
* **Behavior:** Provides the description shown for this settings section in the editor.

## Lifecycle & Usage Notes

The static accessors always query the settings class default object, not a transient instance. `GetSocialLinks()` returns a const reference into that object, not a snapshot. `GetSocialLink()` requires a caller-provided output struct; because `FSocialLink`'s constructor is not exported for cross-module construction in modular builds, consumer C++ code can instead enumerate `GetSocialLinks()` and use a `const FSocialLink&` (see the [`FSocialLink` API Reference](limen-social-link-integration-api-f-social-link.md)).

For example, read an entry without constructing an output struct:

```cpp
for (const FSocialLink& Link : ULimenSocialLinkSettings::GetSocialLinks())
{
    if (Link.Id == FName(TEXT("Discord")))
    {
        UE_LOG(LogTemp, Log, TEXT("Social link: %s"), *Link.Hyperlink);
    }
}
```

## Related

* [Social Links system](limen-social-link-integration-system-social-links.md)
* [Social Links Quick Start](limen-social-link-integration-quickstart-social-links.md)
* [`FSocialLink` API Reference](limen-social-link-integration-api-f-social-link.md)
* [Module Overview](limen-social-link-integration-overview.md)