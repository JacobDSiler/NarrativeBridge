// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NarrativeBridgeSettings.generated.h"

/**
 * Which AI provider to use for generation requests.
 */
UENUM()
enum class ENB_AIProvider : uint8
{
	/** Use the NarrativeBridge Cloudflare Worker (default, rate-limited). */
	Worker    UMETA(DisplayName="NarrativeBridge Worker (Default)"),

	/** Send requests directly to Google Gemini API using your own key. */
	Gemini    UMETA(DisplayName="Google Gemini (BYOK)"),

	/** Send requests directly to OpenAI API using your own key. */
	OpenAI    UMETA(DisplayName="OpenAI (BYOK)")
};

/**
 * How the plugin treats the game's camera when positioning world-space UI.
 */
UENUM()
enum class ENB_ProjectionMode : uint8
{
	/**
	 * Read the player camera's projection each conversation and adapt.
	 * Correct for almost every project and requires no setup.
	 */
	Auto     UMETA(DisplayName="Auto-detect (recommended)"),

	/** Always use perspective maths, whatever the camera reports. */
	Force3D  UMETA(DisplayName="Force 3D (perspective)"),

	/**
	 * Always use orthographic / fixed-camera maths.
	 * Pick this for a Paper2D or other 2D project whose camera setup auto-detect
	 * cannot see, for example when the view target is swapped at runtime.
	 */
	Force2D  UMETA(DisplayName="Force 2D (orthographic)")
};

/**
 * Project settings for NarrativeBridge.
 * Configure via Edit -> Project Settings -> Plugins -> Narrative Bridge.
 */
UCLASS(config=Game, defaultconfig, meta=(DisplayName="Narrative Bridge"))
class NARRATIVECORE_API UNarrativeBridgeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UNarrativeBridgeSettings()
		: AIProvider(ENB_AIProvider::Worker)
		, AIWorkerURL(TEXT("https://twilight-dew-e570.jacobdsiler.workers.dev/gemini"))
		, GeminiModel(TEXT("gemini-2.5-flash"))
		, OpenAIModel(TEXT("gpt-4o-mini"))
		, AITemperature(0.7f)
		, AIMaxOutputTokens(8192)
	{}

	// ============================================================
	// Provider Selection
	// ============================================================

	/** Which AI provider to route requests to. */
	UPROPERTY(config, EditAnywhere, Category="AI Provider",
		meta=(ToolTip="Select Worker for the built-in demo endpoint, or BYOK to use your own API key directly."))
	ENB_AIProvider AIProvider;

	// ============================================================
	// Worker Settings (used when AIProvider == Worker)
	// ============================================================

	/** URL of the AI dialogue generation endpoint. */
	UPROPERTY(config, EditAnywhere, Category="Worker",
		meta=(ToolTip="The URL of the AI worker endpoint for dialogue generation.",
			EditCondition="AIProvider==ENB_AIProvider::Worker", EditConditionHides))
	FString AIWorkerURL;

	// ------------------------------------------------------------
	// NOTE: AIWorkerKey and AIDirectKey used to live here as `config` properties.
	//
	// This class is `config=Game, defaultconfig`, so they serialised into
	// Config/DefaultGame.ini -- a file that is committed to source control and cooked
	// into packaged builds. Anyone following the BYOK instructions was shipping their
	// live Gemini or OpenAI key inside their released game.
	//
	// They now live on UNarrativeBridgeUserSettings (EditorPerProjectUserSettings),
	// which is per-user and never packaged. Do not reintroduce a `config` key property
	// on this class. Any values left behind in DefaultGame.ini by an older version are
	// migrated and erased by UNarrativeBridgeUserSettings::MigrateLegacyKeys(), which
	// reads them straight out of the ini rather than through reflection.
	// ------------------------------------------------------------

	/** Gemini model to use (e.g. gemini-2.5-flash, gemini-2.5-pro). */
	UPROPERTY(config, EditAnywhere, Category="BYOK (Bring Your Own Key)",
		meta=(ToolTip="Which Gemini model to call when using BYOK Gemini.",
			EditCondition="AIProvider==ENB_AIProvider::Gemini", EditConditionHides))
	FString GeminiModel;

	/** OpenAI model to use (e.g. gpt-4o-mini, gpt-4o). */
	UPROPERTY(config, EditAnywhere, Category="BYOK (Bring Your Own Key)",
		meta=(ToolTip="Which OpenAI model to call when using BYOK OpenAI.",
			EditCondition="AIProvider==ENB_AIProvider::OpenAI", EditConditionHides))
	FString OpenAIModel;

	// ============================================================
	// Generation Parameters
	// ============================================================

	/** Temperature for AI generation (0.0 = deterministic, 1.0 = creative). */
	UPROPERTY(config, EditAnywhere, Category="Generation",
		meta=(ClampMin="0.0", ClampMax="2.0", ToolTip="Controls randomness of AI output."))
	float AITemperature;

	/** Maximum output tokens for AI generation. */
	UPROPERTY(config, EditAnywhere, Category="Generation",
		meta=(ClampMin="256", ClampMax="32768", ToolTip="Maximum tokens the AI can generate per request."))
	int32 AIMaxOutputTokens;

	// ============================================================
	// Presentation
	// ============================================================

	/**
	 * Style asset for the built-in dialogue box.
	 *
	 * Leave unset for the plain default box. A per-runner override on the Dialogue
	 * Runner component wins over this.
	 */
	UPROPERTY(config, EditAnywhere, Category="Presentation",
		meta=(AllowedClasses="/Script/NarrativeCore.DialogueStyle",
			ToolTip="Style asset for the built-in dialogue box. Controls frame, fonts, portrait placement and typewriter. Leave unset for the plain default."))
	FSoftObjectPath DialogueStyle;

	/**
	 * Whether world-space UI (bark bubbles) should use perspective or orthographic
	 * maths.
	 *
	 * Auto covers virtually every project. The explicit options exist so a 3D
	 * project can guarantee nothing changes, and a 2D project whose camera setup
	 * auto-detect cannot see can pin the behaviour.
	 */
	UPROPERTY(config, EditAnywhere, Category="Presentation",
		meta=(ToolTip="Perspective vs orthographic handling for world-space UI. Auto reads the player camera and is correct for almost every project."))
	ENB_ProjectionMode ProjectionMode = ENB_ProjectionMode::Auto;

	/**
	 * Take mouse control when a conversation starts.
	 *
	 * On by default, matching previous behaviour. 2D RPGs driven by keyboard or
	 * gamepad usually want this off -- the dialogue box takes keyboard focus and
	 * handles advance and choice navigation on its own.
	 */
	UPROPERTY(config, EditAnywhere, Category="Presentation",
		meta=(ToolTip="Show the mouse cursor and switch to UI-only input during dialogue. Turn off for keyboard/gamepad-driven games."))
	bool bShowMouseCursorDuringDialogue = true;

	// ============================================================
	// Helpers
	// ============================================================

	/** Resolved dialogue style asset, or null when none is configured. */
	class UDialogueStyle* GetDialogueStyle() const;

	/** True when world-space UI should use orthographic maths for this world. */
	bool ShouldUse2DProjection(const class UWorld* World) const;

	/** Returns true if the user has configured BYOK with a valid key. */
	bool IsBYOK() const;

	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

	static const UNarrativeBridgeSettings* Get()
	{
		return GetDefault<UNarrativeBridgeSettings>();
	}
};


/**
 * Per-user, per-project credentials for Narrative Bridge.
 * Configure via Edit -> Editor Preferences -> Plugins -> Narrative Bridge Keys.
 *
 * Deliberately separate from UNarrativeBridgeSettings and deliberately stored in
 * EditorPerProjectUserSettings rather than DefaultGame.ini:
 *
 *   - it is per-user, so keys are not shared through the team's source control;
 *   - it is not cooked, so keys cannot end up inside a shipped game;
 *   - it is editor-only, matching the fact that every AI feature is editor-only.
 *
 * Note: this class lives in the runtime module only because its sibling settings class
 * does. Every consumer is editor code, and the EditorPerProjectUserSettings hierarchy is
 * simply never populated in a packaged build -- which is exactly the safety property we
 * want. Moving it to NarrativeDialogueEditor would be tidier if you ever refactor.
 */
UCLASS(config=EditorPerProjectUserSettings, meta=(DisplayName="Narrative Bridge Keys"))
class NARRATIVECORE_API UNarrativeBridgeUserSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	/**
	 * API key sent as the X-NarrativeBridge-Key header.
	 * Leave empty to use the built-in trial allowance.
	 */
	UPROPERTY(config, EditAnywhere, Category="Worker",
		meta=(PasswordField=true,
			ToolTip="API key for the Narrative Bridge worker. Leave empty to use your trial allowance."))
	FString AIWorkerKey;

	/**
	 * Your own API key for the selected provider (Gemini or OpenAI).
	 * Stored per-user on this machine only. Never committed, never packaged.
	 */
	UPROPERTY(config, EditAnywhere, Category="BYOK (Bring Your Own Key)",
		meta=(PasswordField=true,
			ToolTip="Your API key for the selected provider. Stored on this machine only -- not committed to source control and not included in packaged builds."))
	FString AIDirectKey;

	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

	static UNarrativeBridgeUserSettings* GetMutable()
	{
		return GetMutableDefault<UNarrativeBridgeUserSettings>();
	}

	static const UNarrativeBridgeUserSettings* Get()
	{
		return GetDefault<UNarrativeBridgeUserSettings>();
	}

	/**
	 * The value to send as X-NarrativeBridge-Key: the user's own key if they have set
	 * one, otherwise the shared trial key.
	 *
	 * Single choke point on purpose. Every AI call site routes through here, so swapping
	 * the shared-key fallback for per-customer trial tokens is a change to this function
	 * alone rather than to five separate widgets.
	 */
	static FString GetEffectiveWorkerKey();

	/**
	 * Moves any keys left in DefaultGame.ini by an older version into this per-user
	 * object, then blanks and re-saves the old file so the secret stops being tracked.
	 *
	 * Safe to call repeatedly; does nothing once there is nothing left to migrate.
	 * Called once on editor module startup.
	 */
	static void MigrateLegacyKeys();
};
