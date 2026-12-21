// Copyright Jacob Siler. All rights reserved.

#include "NarrativeBridgeSettings.h"

#include "DialogueStyle.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY_STATIC(LogNarrativeBridgeSettings, Log, All);

bool UNarrativeBridgeSettings::IsBYOK() const
{
	if (AIProvider == ENB_AIProvider::Worker)
	{
		return false;
	}

	const UNarrativeBridgeUserSettings* UserSettings = UNarrativeBridgeUserSettings::Get();
	return UserSettings && !UserSettings->AIDirectKey.IsEmpty();
}

UDialogueStyle* UNarrativeBridgeSettings::GetDialogueStyle() const
{
	if (DialogueStyle.IsNull())
	{
		return nullptr;
	}
	return Cast<UDialogueStyle>(DialogueStyle.TryLoad());
}

bool UNarrativeBridgeSettings::ShouldUse2DProjection(const UWorld* World) const
{
	switch (ProjectionMode)
	{
	case ENB_ProjectionMode::Force2D:
		return true;

	case ENB_ProjectionMode::Force3D:
		return false;

	case ENB_ProjectionMode::Auto:
	default:
		break;
	}

	// Auto: ask the player camera what it actually is. Falling back to false keeps
	// existing 3D projects on exactly the code path they have always used, which is
	// the right answer whenever we cannot tell.
	if (!World)
	{
		return false;
	}

	if (const APlayerController* PC = World->GetFirstPlayerController())
	{
		if (const APlayerCameraManager* CamManager = PC->PlayerCameraManager)
		{
			return CamManager->GetCameraCacheView().ProjectionMode
				== ECameraProjectionMode::Orthographic;
		}
	}

	return false;
}

FString UNarrativeBridgeUserSettings::GetEffectiveWorkerKey()
{
	if (const UNarrativeBridgeUserSettings* UserSettings = UNarrativeBridgeUserSettings::Get())
	{
		if (!UserSettings->AIWorkerKey.IsEmpty())
		{
			return UserSettings->AIWorkerKey;
		}
	}

	// ------------------------------------------------------------------------
	// TODO (pre-launch, blocking): replace with a per-customer trial token.
	//
	// This shared key is the same string for every install, and Fab distributes
	// plugin source, so it is recoverable with grep rather than reverse engineering.
	// One shared key means: no way to meter usage per customer, no way to ban a
	// single abuser without cutting off everyone, and no upper bound on cost as
	// sales grow.
	//
	// Replacement: customer redeems their Fab order ID for a token, stored in
	// UNarrativeBridgeUserSettings::AIWorkerKey and validated worker-side against
	// a per-token allowance. Everything else already flows through this function.
	// ------------------------------------------------------------------------
	return TEXT("NB_SHARED_KEY_REDACTED");
}

void UNarrativeBridgeUserSettings::MigrateLegacyKeys()
{
#if WITH_EDITOR
	UNarrativeBridgeUserSettings* UserSettings = UNarrativeBridgeUserSettings::GetMutable();
	const UNarrativeBridgeSettings* ProjectSettings = UNarrativeBridgeSettings::Get();

	if (!UserSettings || !ProjectSettings || !GConfig)
	{
		return;
	}

	// Read the legacy values straight out of the ini rather than through a reflected
	// property. The properties no longer exist, and going through GConfig also means we
	// can remove the keys from the file: UObject::SaveConfig() on a `defaultconfig`
	// class writes Saved/Config/.../Game.ini, NOT Config/DefaultGame.ini, so it would
	// have left the committed, cooked copy of the secret exactly where it was.
	const FString Section  = TEXT("/Script/NarrativeCore.NarrativeBridgeSettings");
	const FString ConfigFile = ProjectSettings->GetDefaultConfigFilename();

	FString LegacyWorkerKey;
	FString LegacyDirectKey;
	GConfig->GetString(*Section, TEXT("AIWorkerKey"), LegacyWorkerKey, ConfigFile);
	GConfig->GetString(*Section, TEXT("AIDirectKey"), LegacyDirectKey, ConfigFile);

	if (LegacyWorkerKey.IsEmpty() && LegacyDirectKey.IsEmpty())
	{
		return;
	}

	// Only adopt a legacy value if the per-user slot is still empty, so a key the user
	// has already set here is never clobbered by a stale one from DefaultGame.ini.
	bool bAdoptedAny = false;

	if (!LegacyWorkerKey.IsEmpty() && UserSettings->AIWorkerKey.IsEmpty())
	{
		UserSettings->AIWorkerKey = LegacyWorkerKey;
		bAdoptedAny = true;
	}

	if (!LegacyDirectKey.IsEmpty() && UserSettings->AIDirectKey.IsEmpty())
	{
		UserSettings->AIDirectKey = LegacyDirectKey;
		bAdoptedAny = true;
	}

	if (bAdoptedAny)
	{
		UserSettings->SaveConfig();
	}

	// Remove the old entries regardless of whether they were adopted. Leaving a secret
	// in DefaultGame.ini is the bug being fixed; if it was not adopted, that is because
	// a newer key already exists, so the old one is dead weight either way.
	GConfig->RemoveKey(*Section, TEXT("AIWorkerKey"), ConfigFile);
	GConfig->RemoveKey(*Section, TEXT("AIDirectKey"), ConfigFile);
	GConfig->Flush(false, ConfigFile);

	UE_LOG(LogNarrativeBridgeSettings, Warning,
		TEXT("[NarrativeBridge] Moved API key(s) out of Config/DefaultGame.ini and into your "
			 "per-user editor settings (Editor Preferences -> Plugins -> Narrative Bridge Keys). "
			 "DefaultGame.ini is committed to source control and is cooked into packaged builds, "
			 "so those keys were shipping inside released games. Commit the cleared file -- and "
			 "treat any key that was already pushed as compromised and rotate it."));
#endif // WITH_EDITOR
}
