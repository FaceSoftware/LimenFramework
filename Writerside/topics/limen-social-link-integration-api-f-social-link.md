# FSocialLink

| |
:--- | :--- |
**Module** | `LimenSocialLinkIntegration` |
**Header** | `#include "Developer/LimenSocialLinkSettings.h"` |
**Inherits** | No base class |
**Reflection** | `USTRUCT(BlueprintType)` |

## Purpose & Role

`FSocialLink` is the reflected value type for one configured social destination. It groups a stable `FName` identifier, an optional soft texture reference, display text, and a destination URL. The settings class stores these values in its project-configured array and provides lookup and enumeration; this struct itself does not load the image, render a link, or open the URL.

Use the struct to inspect a configured link or to define a link in the settings UI/configuration. It is exposed to Blueprints by `BlueprintType`, and all four fields can be edited in the editor and read or written in Blueprints.

## Properties

| Name | Type | Default | Specifiers | Description |
| :--- | :--- | :--- | :--- | :--- |
| `Id` | `FName` | `NAME_None` | `EditAnywhere, BlueprintReadWrite` | Identifier compared by `ULimenSocialLinkSettings::GetSocialLink()`. |
| `Image` | `TSoftObjectPtr<UTexture2D>` | Empty soft object pointer | `EditAnywhere, BlueprintReadWrite` | Optional texture reference for the consumer to load and display. The module does not load it. |
| `Text` | `FText` | Empty text | `EditAnywhere, BlueprintReadWrite` | Display text associated with the destination. |
| `Hyperlink` | `FString` | Empty string | `EditAnywhere, BlueprintReadWrite` | Destination URL; consumers decide whether and how to open it. |

## Functions

### `FSocialLink`

```cpp
FSocialLink();
```

* **Specifiers:** C++ only.
* **Parameters:** None.
* **Returns:** Constructs an `FSocialLink` value.
* **Behavior:** The constructor is defaulted in the module implementation. The fields therefore begin with their respective type defaults unless configuration or the caller assigns other values.

## Lifecycle & Usage Notes

The settings object owns the configured values; lookups copy a found value into the caller's output parameter, while enumeration returns references to array entries. `Image` is a soft reference, so loading and lifetime management of the texture are the consumer's responsibility.

The struct declaration does not carry the module's API export macro, while its default constructor is defined out of line in the module. As a result, C++ code in another module cannot default-construct `FSocialLink` in modular builds. To read links without constructing one, enumerate the const array:

```cpp
for (const FSocialLink& Link : ULimenSocialLinkSettings::GetSocialLinks())
{
    if (Link.Id == FName(TEXT("Discord")))
    {
        UE_LOG(LogTemp, Log, TEXT("Social link: %s"), *Link.Hyperlink);
    }
}
```

<!-- BUG: The out-of-line default constructor is not exported with the struct, preventing consumer modules from default-constructing FSocialLink in modular builds. -->

## Related

* [Social Links system](limen-social-link-integration-system-social-links.md)
* [Social Links Quick Start](limen-social-link-integration-quickstart-social-links.md)
* [`ULimenSocialLinkSettings` API Reference](limen-social-link-integration-api-ulimen-social-link-settings.md)