# Social Links

## Prerequisites

* **Plugin:** `LimenCore` enabled in your `.uproject` or `.uplugin`:
  ```json
  { "Name": "LimenCore", "Enabled": true }
  ```
* **Module Dependency:** Add `"LimenSocialLinkIntegration"` to your module's `.Build.cs`:
  ```csharp
  PublicDependencyModuleNames.AddRange(new string[] { "LimenSocialLinkIntegration", "Core", "CoreUObject", "Engine", "DeveloperSettings" });
  ```
* **Required Setup:** Add your links in **Project Settings > Game > Limen - Social Link Integration**. The values are saved to `Config/DefaultLimen.ini`. You can also write that file by hand, and create it if it does not exist:
  ```ini
  [/Script/LimenSocialLinkIntegration.LimenSocialLinkSettings]
  +SocialLinks=(Id="Discord",Image="/Game/UI/Icons/T_Discord.T_Discord",Text=NSLOCTEXT("SocialLinks", "Discord", "Join our Discord"),Hyperlink="https://discord.gg/your-invite")
  +SocialLinks=(Id="Website",Text=NSLOCTEXT("SocialLinks", "Website", "Official Website"),Hyperlink="https://example.com")
  ```
  Replace the URLs and the icon path with your own. `Image` is optional. Links are returned in the order listed.

## Minimal C++ Integration

The example is an actor that logs the configured links and opens one by identifier. Replace `MYGAME_API` with your module's export macro.

### 1. Include the Required Headers

```cpp
#include "Developer/LimenSocialLinkSettings.h"
```

### 2. Core Usage

`SocialLinksMenu.h`:

```cpp
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SocialLinksMenu.generated.h"

UCLASS()
class MYGAME_API ASocialLinksMenu : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	bool OpenSocialLink(FName Id) const;

protected:
	virtual void BeginPlay() override;
};
```

`SocialLinksMenu.cpp`:

```cpp
#include "SocialLinksMenu.h"

#include "Developer/LimenSocialLinkSettings.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformProcess.h"

DEFINE_LOG_CATEGORY_STATIC(LogSocialLinksMenu, Log, All);

void ASocialLinksMenu::BeginPlay()
{
	Super::BeginPlay();

	const TArray<FSocialLink>& Links = ULimenSocialLinkSettings::GetSocialLinks();

	UE_LOG(LogSocialLinksMenu, Log, TEXT("Social links: %d"), Links.Num());

	for (const FSocialLink& Link : Links)
	{
		// Synchronous loading keeps the example short. Returns nullptr if no icon is set or loading fails.
		const UTexture2D* Icon = Link.Image.LoadSynchronous();

		UE_LOG(LogSocialLinksMenu, Log, TEXT("%s | %s | %s | Icon: %s"),
			*Link.Id.ToString(),
			*Link.Text.ToString(),
			*Link.Hyperlink,
			*GetNameSafe(Icon));
	}
}

bool ASocialLinksMenu::OpenSocialLink(FName Id) const
{
	FSocialLink Link;

	if (!ULimenSocialLinkSettings::GetSocialLink(Id, Link) || Link.Hyperlink.IsEmpty())
	{
		UE_LOG(LogSocialLinksMenu, Warning, TEXT("No URL configured for social link '%s'"), *Id.ToString());
		return false;
	}

	FString Error;
	FPlatformProcess::LaunchURL(*Link.Hyperlink, nullptr, &Error);

	if (!Error.IsEmpty())
	{
		UE_LOG(LogSocialLinksMenu, Warning, TEXT("Could not open '%s': %s"), *Link.Hyperlink, *Error);
		return false;
	}

	return true;
}
```

Call `OpenSocialLink(TEXT("Discord"))` from your button's click handler. In a user interface, pass `Link.Text` straight to your text widget instead of converting it to `FString`.

### 3. Blueprint Alternative

To build one button per link:

1. Call **Get Social Links**, for example in your menu widget's **Construct** event.
2. Loop over the result with **For Each Loop**.
3. Break the `SocialLink` struct to get `Id`, `Image`, `Text`, and `Hyperlink`, then create a button for the entry. To show the icon, pass `Image` to **Set Brush from Soft Texture** on an Image widget.
4. When the button is clicked, pass its `Hyperlink` to **Launch URL**.

To open a single known link, call **Get Social Link** with its `Id`. Branch on the **Return Value**, and use `Out Link` only when it is `true`.

## Verification

Place `ASocialLinksMenu` in a level and press **Play**. With the configuration above, an existing `T_Discord` texture, and the source culture active, the Output Log shows:

```text
LogSocialLinksMenu: Social links: 2
LogSocialLinksMenu: Discord | Join our Discord | https://discord.gg/your-invite | Icon: T_Discord
LogSocialLinksMenu: Website | Official Website | https://example.com | Icon: None
```

Calling `OpenSocialLink` with `Website` opens the URL with the platform's URL handler.

To check the module itself, run the automation test `Limen.Core.SocialLinks.LookupMissingAndEnumeration`.

## Common Pitfalls

* **`Social links: 0`.** The module's source defines no default entries. Check that the file is named `DefaultLimen.ini`, not `DefaultGame.ini`, and that the section header and the property name `SocialLinks` match exactly.
* **Changes to `DefaultLimen.ini` do not appear.** A local `Saved/Config/<Platform>/Limen.ini` can override it. Check that file for an older `SocialLinks` value.
* **Ignoring the return value of `GetSocialLink()`.** A failed lookup leaves the output struct as it was. If you reuse a variable, it still holds the previous link.
* **Nothing appears or opens on its own.** The module only returns data. You must build the buttons, load the icons, and open the URLs.
* **Wrong link returned.** Identifiers are matched without regard to case, and the first duplicate wins.

## Next Steps

* [Architecture: Social Links](limen-social-link-integration-system-social-links.md)
* [`ULimenSocialLinkSettings` API Reference](limen-social-link-integration-api-ulimen-social-link-settings.md)
* [Module Overview](limen-social-link-integration-overview.md)
