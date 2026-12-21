#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NarrativeGameContext.generated.h"

// ============================================================================
// Supporting structs
// ============================================================================

UENUM(BlueprintType)
enum class ENB_WorldTone : uint8
{
	Neutral      UMETA(DisplayName="Neutral"),
	DarkGritty   UMETA(DisplayName="Dark & Gritty"),
	Hopeful      UMETA(DisplayName="Hopeful"),
	Comedic      UMETA(DisplayName="Comedic"),
	Mystery      UMETA(DisplayName="Mystery"),
	Horror       UMETA(DisplayName="Horror"),
	Political    UMETA(DisplayName="Political"),
	Romantic     UMETA(DisplayName="Romantic"),
};

USTRUCT()
struct FNB_CharacterEntry
{
	GENERATED_BODY()

	/** Character name — appears in Speaker autocomplete in dialogue editor. */
	UPROPERTY(EditAnywhere, Category="Character")
	FName Name;

	/** Role in the story — e.g. "Protagonist", "Antagonist", "Office Manager". */
	UPROPERTY(EditAnywhere, Category="Character")
	FString Role;

	/** Personality description for AI dialogue generation. */
	UPROPERTY(EditAnywhere, Category="Character",
		meta=(MultiLine=true))
	FString Personality;

	/** How this character speaks — e.g. "Dry wit, formal, uses understatement". */
	UPROPERTY(EditAnywhere, Category="Character",
		meta=(MultiLine=true))
	FString SpeakingStyle;

	/** Relationships to other characters — e.g. "Reports to Director Kane". */
	UPROPERTY(EditAnywhere, Category="Character",
		meta=(MultiLine=true))
	FString Relationships;

	/**
	 * Phonetic pronunciation hint for TTS — e.g. "air skin" for "Earskin".
	 * When set, the character's name is replaced with this text before TTS.
	 * Works with all TTS providers.
	 */
	UPROPERTY(EditAnywhere, Category="Character")
	FString Pronunciation;

	/**
	 * IPA pronunciation for Google Cloud TTS — e.g. "ɛɹ.skɪn" for "Earskin".
	 * When set, the name is wrapped in SSML phoneme tags for precise control.
	 * OpenAI and ElevenLabs ignore this and use the Pronunciation field.
	 */
	UPROPERTY(EditAnywhere, Category="Character")
	FString IPAPronunciation;

	bool IsValid() const { return !Name.IsNone() && !Name.ToString().IsEmpty(); }
};

USTRUCT()
struct FNB_FactionEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Faction")
	FName Name;

	UPROPERTY(EditAnywhere, Category="Faction",
		meta=(MultiLine=true))
	FString Description;

	/** e.g. "Lawful", "Neutral", "Hostile", "Secret" */
	UPROPERTY(EditAnywhere, Category="Faction")
	FString Alignment;

	bool IsValid() const { return !Name.IsNone(); }
};

USTRUCT()
struct FNB_GlossaryEntry
{
	GENERATED_BODY()

	/** World-specific term — e.g. "Aetherveil", "Clockwork Syndicate" */
	UPROPERTY(EditAnywhere, Category="Glossary")
	FString Term;

	UPROPERTY(EditAnywhere, Category="Glossary",
		meta=(MultiLine=true))
	FString Definition;

	/**
	 * Phonetic pronunciation hint for TTS engines — e.g. "AY-ther-vail".
	 * When set, this replaces the Term in text sent to TTS so the voice speaks it
	 * correctly. The original text in dialogue assets is unchanged.
	 * Leave empty to let the TTS engine pronounce the term naturally.
	 */
	UPROPERTY(EditAnywhere, Category="Glossary")
	FString Pronunciation;

	/**
	 * Optional IPA (International Phonetic Alphabet) pronunciation.
	 * e.g. "ɛl.ɛ.kɹɑ" for "Elekra".
	 *
	 * When set AND the TTS provider is Google Cloud, the term is wrapped in an
	 * SSML <phoneme> tag for precise pronunciation control. OpenAI and ElevenLabs
	 * do not support SSML, so they fall back to the plain-text Pronunciation field above.
	 *
	 * Leave empty to use the plain-text pronunciation for all providers.
	 */
	UPROPERTY(EditAnywhere, Category="Glossary")
	FString IPAPronunciation;

	bool IsValid() const { return !Term.IsEmpty(); }
};

USTRUCT()
struct FNB_LocationEntry
{
	GENERATED_BODY()

	/** Location name — e.g. "The Rusty Compass", "Sky Bridge Level 3" */
	UPROPERTY(EditAnywhere, Category="Location")
	FString Name;

	/** Physical description, sensory details, atmosphere. */
	UPROPERTY(EditAnywhere, Category="Location", meta=(MultiLine=true))
	FString Description;

	/** Mood/atmosphere — e.g. "Tense", "Welcoming", "Eerie", "Bustling". */
	UPROPERTY(EditAnywhere, Category="Location")
	FString Mood;

	/** Notable props, objects, or features at this location. */
	UPROPERTY(EditAnywhere, Category="Location", meta=(MultiLine=true))
	FString KeyFeatures;

	/** Characters typically found here. */
	UPROPERTY(EditAnywhere, Category="Location")
	TArray<FName> ConnectedCharacters;

	bool IsValid() const { return !Name.IsEmpty(); }
};

USTRUCT()
struct FNB_EventEntry
{
	GENERATED_BODY()

	/** Short event title — e.g. "The Patrol Disappears", "Dex's Map Reveals the Pattern" */
	UPROPERTY(EditAnywhere, Category="Event")
	FString Title;

	/** What happens and why it matters. */
	UPROPERTY(EditAnywhere, Category="Event", meta=(MultiLine=true))
	FString Description;

	/** Where does this event occur? */
	UPROPERTY(EditAnywhere, Category="Event")
	FString Location;

	/** Characters involved in this event. */
	UPROPERTY(EditAnywhere, Category="Event")
	TArray<FName> Participants;

	/** What triggers or causes this event? */
	UPROPERTY(EditAnywhere, Category="Event", meta=(MultiLine=true))
	FString Trigger;

	/** What changes because of this event? Story consequences. */
	UPROPERTY(EditAnywhere, Category="Event", meta=(MultiLine=true))
	FString Consequences;

	/**
	 * Suggested sequence order (0-based). Multiple events can share the same
	 * number for concurrent events. Used for editorial ordering only.
	 */
	UPROPERTY(EditAnywhere, Category="Event")
	int32 SequenceOrder = 0;

	bool IsValid() const { return !Title.IsEmpty(); }
};

/**
 * A Scene is a self-contained dramatic unit with enough context to generate
 * a full game sequence — conversations, barks, quests, camera directives.
 * Think of it as a "recipe" the plugin can use to build playable content.
 */
USTRUCT()
struct FNB_SceneEntry
{
	GENERATED_BODY()

	/** Scene title — e.g. "Maren Warns the Traveller", "Dex Reveals the Map" */
	UPROPERTY(EditAnywhere, Category="Scene")
	FString Title;

	/** Where the scene takes place. */
	UPROPERTY(EditAnywhere, Category="Scene")
	FString Location;

	/** Characters who speak or act in this scene. */
	UPROPERTY(EditAnywhere, Category="Scene")
	TArray<FName> Participants;

	/** The dramatic setup — what's happening when this scene starts. */
	UPROPERTY(EditAnywhere, Category="Scene", meta=(MultiLine=true))
	FString Setup;

	/** The core conflict, tension, or question driving this scene. */
	UPROPERTY(EditAnywhere, Category="Scene", meta=(MultiLine=true))
	FString Conflict;

	/** How the scene can resolve — possible outcomes. */
	UPROPERTY(EditAnywhere, Category="Scene", meta=(MultiLine=true))
	FString Resolution;

	/** Emotional tone or atmosphere — e.g. "Suspicious warmth", "Rising dread". */
	UPROPERTY(EditAnywhere, Category="Scene")
	FString Tone;

	/** Key dialogue moments or lines that should appear in this scene. */
	UPROPERTY(EditAnywhere, Category="Scene", meta=(MultiLine=true))
	FString DialogueHooks;

	/** Connections to quests, variables, or other scenes. */
	UPROPERTY(EditAnywhere, Category="Scene", meta=(MultiLine=true))
	FString GameplayHooks;

	/** Suggested sequence order within the narrative. Scenes with the same order can happen in any order. */
	UPROPERTY(EditAnywhere, Category="Scene")
	int32 SequenceOrder = 0;

	bool IsValid() const { return !Title.IsEmpty(); }
};

// ============================================================================
// UNarrativeGameContext
// ============================================================================

/**
 * The creative bible for your game/story.
 * One global context is auto-detected. Multiple contexts are supported —
 * the AI dialogue generator will offer a smart picker.
 *
 * Create via: Right-click in Content Browser → Narrative → Game Context
 */
UCLASS(BlueprintType, meta=(DisplayName="Narrative Game Context"))
class NARRATIVECORE_API UNarrativeGameContext : public UDataAsset
{
	GENERATED_BODY()

public:

	// ── Identity ──────────────────────────────────────────────────────────────

	/** Name of your game or story. */
	UPROPERTY(EditAnywhere, Category="Overview")
	FString GameTitle;

	/** Genre — e.g. "Steampunk Spy Thriller", "High Fantasy", "Sci-Fi Western" */
	UPROPERTY(EditAnywhere, Category="Overview")
	FString Genre;

	/** Where and when the story takes place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Overview",
		meta=(MultiLine=true))
	FString Setting;

	/** Overall tone of the world and its dialogue. */
	UPROPERTY(EditAnywhere, Category="Overview")
	ENB_WorldTone WorldTone = ENB_WorldTone::Neutral;

	/** Mark as global — auto-used when no context is explicitly selected. */
	UPROPERTY(EditAnywhere, Category="Overview")
	bool bIsGlobal = false;

	// ── Lore ──────────────────────────────────────────────────────────────────

	/**
	 * Key world rules the AI must respect — magic systems, tech levels,
	 * political structures, anything that affects how characters speak and act.
	 */
	UPROPERTY(EditAnywhere, Category="Lore",
		meta=(MultiLine=true))
	FString KeyLore;

	// ── Characters ────────────────────────────────────────────────────────────

	UPROPERTY(EditAnywhere, Category="Characters")
	TArray<FNB_CharacterEntry> Characters;

	// ── Factions ──────────────────────────────────────────────────────────────

	UPROPERTY(EditAnywhere, Category="Factions")
	TArray<FNB_FactionEntry> Factions;

	// ── Glossary ──────────────────────────────────────────────────────────────

	UPROPERTY(EditAnywhere, Category="Glossary")
	TArray<FNB_GlossaryEntry> Glossary;

	// ── Locations, events and scenes ──────────────────────────────────────────

	/** Places in the world, with the mood and features the AI should respect. */
	UPROPERTY(EditAnywhere, Category="Locations")
	TArray<FNB_LocationEntry> Locations;

	/** Story events, in rough order. */
	UPROPERTY(EditAnywhere, Category="Events")
	TArray<FNB_EventEntry> Events;

	/** Self-contained dramatic units the plugin can build playable content from. */
	UPROPERTY(EditAnywhere, Category="Scenes")
	TArray<FNB_SceneEntry> Scenes;

	// ── Helpers ───────────────────────────────────────────────────────────────

	/** Returns all character names for Speaker autocomplete. */
	TArray<FName> GetAllCharacterNames() const
	{
		TArray<FName> Names;
		for (const FNB_CharacterEntry& C : Characters)
			if (C.IsValid()) Names.Add(C.Name);
		return Names;
	}

	/** Find a character entry by name. */
	const FNB_CharacterEntry* FindCharacter(FName InName) const
	{
		return Characters.FindByPredicate([&](const FNB_CharacterEntry& C)
		{ return C.Name == InName; });
	}

	/**
	 * Serialise context to a compact string for AI prompts.
	 * Keeps token count low while giving the AI everything it needs.
	 */
	FString ToPromptSummary() const
	{
		FString Summary;

		// Opening — title and genre as a grounding statement
		if (!GameTitle.IsEmpty())
			Summary += FString::Printf(
				TEXT("You are writing dialogue for \"%-s\""), *GameTitle);
		if (!Genre.IsEmpty())
			Summary += FString::Printf(TEXT(", a %s story"), *Genre);
		Summary += TEXT(".\n\n");

		// World — the place as it feels, not as it is labelled
		if (!Setting.IsEmpty())
			Summary += FString::Printf(TEXT("THE WORLD:\n%s\n\n"), *Setting);

		// Lore — facts as inhabitants know them
		if (!KeyLore.IsEmpty())
			Summary += FString::Printf(TEXT("WHAT EVERYONE KNOWS:\n%s\n\n"), *KeyLore);

		// Tone instruction
		const UEnum* ToneEnum = StaticEnum<ENB_WorldTone>();
		if (ToneEnum)
		{
			const FString ToneName = ToneEnum->GetDisplayNameTextByValue(
				(int64)WorldTone).ToString();
			Summary += FString::Printf(
				TEXT("TONE: %s. Dialogue must feel like it belongs in this world — ")
				TEXT("use the world's vocabulary, not generic fantasy or sci-fi language.\n\n"),
				*ToneName);
		}

		// Characters — voice first, biography second
		if (Characters.Num() > 0)
		{
			Summary += TEXT("CHARACTERS IN THIS WORLD:\n");
			for (const FNB_CharacterEntry& C : Characters)
			{
				if (!C.IsValid()) continue;
				Summary += FString::Printf(TEXT("%s"), *C.Name.ToString());
				if (!C.Role.IsEmpty())
					Summary += FString::Printf(TEXT(" — %s"), *C.Role);
				Summary += TEXT("\n");
				if (!C.Personality.IsEmpty())
					Summary += FString::Printf(TEXT("  Character: %s\n"), *C.Personality);
				if (!C.SpeakingStyle.IsEmpty())
					Summary += FString::Printf(TEXT("  Voice: %s\n"), *C.SpeakingStyle);
				if (!C.Relationships.IsEmpty())
					Summary += FString::Printf(TEXT("  Relationships: %s\n"),
						*C.Relationships);
				Summary += TEXT("\n");
			}
		}

		// Factions
		if (Factions.Num() > 0)
		{
			Summary += TEXT("ORGANISATIONS:\n");
			for (const FNB_FactionEntry& F : Factions)
				if (F.IsValid())
					Summary += FString::Printf(TEXT("  %s: %s\n"),
						*F.Name.ToString(), *F.Description.Left(120));
			Summary += TEXT("\n");
		}

		// Glossary — in-world definitions only
		if (Glossary.Num() > 0)
		{
			Summary += TEXT("WORLD VOCABULARY (use these terms naturally in dialogue):\n");
			for (const FNB_GlossaryEntry& G : Glossary)
				if (G.IsValid())
					Summary += FString::Printf(TEXT("  %s: %s\n"),
						*G.Term, *G.Definition.Left(100));
		}

		return Summary;
	}
};
