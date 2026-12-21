// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
// Complete type required: ResolvePortrait() is inline and its LoadSynchronous()
// expands to a Cast<UTexture2D>, which a forward declaration cannot satisfy.
#include "Engine/Texture2D.h"
#include "UObject/ObjectSaveContext.h"
#include "NarrativeVariableRegistry.generated.h"

// ============================================================================
// Variable type enum
// ============================================================================
UENUM(BlueprintType)
enum class ENB_VarType : uint8
{
    Bool    UMETA(DisplayName = "Bool"),
    Int     UMETA(DisplayName = "Int"),
    Float   UMETA(DisplayName = "Float"),
    String  UMETA(DisplayName = "String"),
};

// ============================================================================
// A single variable entry in the registry
// ============================================================================
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_VariableEntry
{
    GENERATED_BODY()

    /** The variable name as used in require/set tags and Blueprint nodes. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable")
    FName Name;

    /** Data type of this variable. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable")
    ENB_VarType Type = ENB_VarType::Bool;

    /** Human-readable description shown in the Dialogue Crafter tooltip. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable",
        meta=(MultiLine=true))
    FString Description;

    /**
     * Optional grouping label (e.g. "Player", "World", "Act1").
     * Variables with the same category are grouped together in the crafter UI.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Variable")
    FString Category;

    /**
     * Whether this variable should be seeded into NarrativeStateSubsystem
     * at game start if it hasn't been set yet.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Default")
    bool bHasDefault = false;

    /**
     * The default value as a string — parsed according to Type at seed time.
     * Bool: "true"/"false". Int: "0". Float: "0.0". String: any value.
     * Only meaningful when bHasDefault is true.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Default",
        meta=(EditCondition="bHasDefault"))
    FString DefaultValue = TEXT("false");

    // Convenience helpers
    bool IsValid() const { return !Name.IsNone() && !Name.ToString().IsEmpty(); }
};

// ============================================================================
// A single quest entry in the registry
// ============================================================================
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_QuestEntry
{
    GENERATED_BODY()

    /** The quest ID as used in QuestStart/QuestComplete tags. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
    FName QuestId;

    /** Friendly name shown in the UI (e.g. "Find the Wedding Ring"). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
    FString DisplayName;

    /** Designer notes — what this quest is about, triggers, rewards etc. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest",
        meta=(MultiLine=true))
    FString Description;

    /** Category/chapter grouping (e.g. "Act 1", "Side Quests"). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
    FString Category;

    bool IsValid() const { return !QuestId.IsNone() && !QuestId.ToString().IsEmpty(); }
};


// ============================================================================
// TTS Provider
// ============================================================================
UENUM(BlueprintType)
enum class ENB_TTSProvider : uint8
{
    None         UMETA(DisplayName="None (Text Only)"),
    GoogleTTS    UMETA(DisplayName="Google Cloud TTS (Free Tier)"),
    OpenAITTS    UMETA(DisplayName="OpenAI TTS"),
    ElevenLabs   UMETA(DisplayName="ElevenLabs"),
};

// ============================================================================
// A registered speaker entry
// ============================================================================
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_SpeakerEntry
{
    GENERATED_BODY()

    /** The speaker name as it appears in dialogue lines (e.g. "Villager", "Player"). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Speaker")
    FName Name;

    /** Optional description — role, location, notes for writers. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Speaker",
        meta=(MultiLine=true))
    FString Description;

    /** TTS provider for editor-time voice generation. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    ENB_TTSProvider TTSProvider = ENB_TTSProvider::None;

    /**
     * Provider-specific voice identifier.
     * Google: e.g. "en-US-Neural2-D"
     * OpenAI: e.g. "onyx", "nova", "shimmer"
     * ElevenLabs: voice ID from your account
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice")
    FString VoiceId;

    /** Language code for Google TTS. e.g. "en-US", "en-GB" */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Voice",
        meta=(EditCondition="TTSProvider==ENB_TTSProvider::GoogleTTS"))
    FString LanguageCode = TEXT("en-US");

    // ------------------------------------------------------------------------
    // Portraits
    //
    // Typed as UTexture2D rather than UPaperSprite on purpose: the dialogue box is
    // Slate, which draws brushes from textures, and a texture works identically for
    // Paper2D projects, 3D projects, and rendered-to-texture portraits. Typing this
    // as a Paper2D type would force every 3D customer to enable the Paper2D plugin.
    //
    // Soft pointers so a registry listing fifty speakers does not drag fifty
    // portrait textures into memory the moment the registry loads. They are
    // resolved on demand when a line is shown.
    // ------------------------------------------------------------------------

    /** Portrait shown when a line from this speaker has no expression override. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
        meta=(DisplayName="Default Portrait",
            ToolTip="Portrait shown for this speaker's lines. Leave empty for a speaker with no portrait -- the dialogue box simply renders without one."))
    TSoftObjectPtr<UTexture2D> DefaultPortrait;

    /**
     * Named expression variants, e.g. "Angry", "Happy", "Hurt".
     *
     * A dialogue line sets FNB_DialogueLine::Expression to pick one. An unknown or
     * empty expression falls back to DefaultPortrait, so a missing variant is never
     * an error -- worst case the speaker keeps their neutral face.
     */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Portrait",
        meta=(ToolTip="Named expression variants (Angry, Happy, Hurt...). A line picks one by name; anything unrecognised falls back to the default portrait."))
    TMap<FName, TSoftObjectPtr<UTexture2D>> Expressions;

    /**
     * Resolve the portrait for a given expression.
     * Returns the expression variant if it exists, otherwise the default, otherwise null.
     * Synchronously loads the soft reference, so call it when the line is shown.
     */
    UTexture2D* ResolvePortrait(const FName Expression) const
    {
        if (!Expression.IsNone())
        {
            if (const TSoftObjectPtr<UTexture2D>* Found = Expressions.Find(Expression))
            {
                if (!Found->IsNull())
                {
                    return Found->LoadSynchronous();
                }
            }
        }

        return DefaultPortrait.IsNull() ? nullptr : DefaultPortrait.LoadSynchronous();
    }

    bool IsValid() const { return !Name.IsNone() && !Name.ToString().IsEmpty(); }
};

/**
 * Project-wide speaker lookup.
 *
 * Speakers are authored in Variable Registry assets, but the dialogue UI only ever
 * sees a speaker's FName on a line. This resolves that name to the speaker's record
 * so the UI can show the right portrait.
 *
 * Results are cached: scanning the asset registry per dialogue line would be far too
 * expensive. Call Invalidate() after editing a registry at runtime -- the editor
 * module does this automatically when a registry is saved.
 */
class NARRATIVECORE_API FNarrativeSpeakerLibrary
{
public:
    /** Speaker record for this name, or nullptr if no registry declares it. */
    static const FNB_SpeakerEntry* FindSpeaker(FName SpeakerName);

    /**
     * Portrait for a speaker/expression pair, or nullptr when the speaker has no
     * portrait or is not registered at all. A speaker with no portrait is normal,
     * not an error -- the dialogue box just renders without one.
     */
    static class UTexture2D* ResolvePortrait(FName SpeakerName, FName Expression);

    /** Drop the cache so the next lookup rescans. */
    static void Invalidate();
};

// ============================================================================
// UNarrativeVariableRegistry
//
// A project-wide asset that lists all named variables and quest IDs used in
// dialogue and quest authoring. Create one Global registry and as many Local
// registries as needed (per-chapter, per-NPC, etc.).
//
// The Dialogue Crafter reads from assigned registries for autocomplete and
// validation. NarrativeStateSubsystem seeds defaults from all loaded
// registries at game start.
// ============================================================================
UCLASS(BlueprintType, meta=(DisplayName="Narrative Variable Registry"))
class NARRATIVECORE_API UNarrativeVariableRegistry : public UDataAsset
{
    GENERATED_BODY()

public:

#if WITH_EDITOR
    /**
     * Drop the cached speaker lookup whenever this asset is edited, so a portrait
     * or expression change shows up without restarting the editor.
     */
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override
    {
        Super::PostEditChangeProperty(PropertyChangedEvent);
        FNarrativeSpeakerLibrary::Invalidate();
    }

    virtual void PreSave(FObjectPreSaveContext SaveContext) override
    {
        Super::PreSave(SaveContext);

        // A registry being saved may have added or renamed speakers.
        FNarrativeSpeakerLibrary::Invalidate();

        // Warn about duplicate variable names at save time
        TMap<FName, int32> NameCount;
        for (const FNB_VariableEntry& E : Variables)
        {
            if (E.Name.IsNone()) continue;
            NameCount.FindOrAdd(E.Name)++;
        }
        for (const auto& KV : NameCount)
        {
            if (KV.Value > 1)
            {
                UE_LOG(LogTemp, Warning, TEXT("[NarrativeVariableRegistry '%s'] Duplicate variable name '%s' "
                    "(%d entries). Only the first will be found by lookup — rename or remove duplicates."),
                    *GetName(), *KV.Key.ToString(), KV.Value);
            }
        }

        // Warn about duplicate quest IDs
        TMap<FName, int32> QuestCount;
        for (const FNB_QuestEntry& Q : Quests)
        {
            if (Q.QuestId.IsNone()) continue;
            QuestCount.FindOrAdd(Q.QuestId)++;
        }
        for (const auto& KV : QuestCount)
        {
            if (KV.Value > 1)
            {
                UE_LOG(LogTemp, Warning, TEXT("[NarrativeVariableRegistry '%s'] Duplicate QuestId '%s' "
                    "(%d entries)."),
                    *GetName(), *KV.Key.ToString(), KV.Value);
            }
        }
    }
#endif


    // ── Identity ─────────────────────────────────────────────────────────────

    /**
     * Friendly name for this registry shown in the Dialogue Crafter picker.
     * Use descriptive names like "Global", "Act1", "VillagerQuests".
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Registry")
    FString RegistryName = TEXT("My Registry");

    /**
     * Mark this registry as the global fallback. Variables not found in a
     * locally-assigned registry are looked up here. Only one registry should
     * be marked global per project.
     */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Registry")
    bool bIsGlobal = false;

    // ── Variables ─────────────────────────────────────────────────────────────

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Variables")
    TArray<FNB_VariableEntry> Variables;

    // ── Speakers ─────────────────────────────────────────────────────────────

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Speakers")
    TArray<FNB_SpeakerEntry> Speakers;

    // ── Quests ────────────────────────────────────────────────────────────────

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quests")
    TArray<FNB_QuestEntry> Quests;

    // ── Lookup helpers (called by crafter and validator) ──────────────────────

    /** Find a variable entry by name. Returns nullptr if not found. */
    const FNB_VariableEntry* FindVariable(FName VarName) const
    {
        return Variables.FindByPredicate([&](const FNB_VariableEntry& E)
        {
            return E.Name == VarName;
        });
    }

    /** Find a speaker entry by name. Returns nullptr if not found. */
    const FNB_SpeakerEntry* FindSpeaker(FName SpeakerName) const
    {
        return Speakers.FindByPredicate([&](const FNB_SpeakerEntry& E)
        {
            return E.Name == SpeakerName;
        });
    }

    /** Returns all speaker names (for autocomplete dropdowns). */
    TArray<FName> GetAllSpeakerNames() const
    {
        TArray<FName> Names;
        for (const FNB_SpeakerEntry& E : Speakers)
            if (E.IsValid()) Names.Add(E.Name);
        return Names;
    }

    /** Find a quest entry by ID. Returns nullptr if not found. */
    const FNB_QuestEntry* FindQuest(FName QuestId) const
    {
        return Quests.FindByPredicate([&](const FNB_QuestEntry& E)
        {
            return E.QuestId == QuestId;
        });
    }

    /** Returns all variable names (for autocomplete). */
    TArray<FName> GetAllVariableNames() const
    {
        TArray<FName> Names;
        for (const FNB_VariableEntry& E : Variables)
            if (E.IsValid()) Names.Add(E.Name);
        return Names;
    }

    /** Returns all quest IDs (for autocomplete). */
    TArray<FName> GetAllQuestIds() const
    {
        TArray<FName> Ids;
        for (const FNB_QuestEntry& E : Quests)
            if (E.IsValid()) Ids.Add(E.QuestId);
        return Ids;
    }

    /** Returns all unique categories across all variables. */
    TArray<FString> GetVariableCategories() const
    {
        TArray<FString> Cats;
        for (const FNB_VariableEntry& E : Variables)
            Cats.AddUnique(E.Category.IsEmpty() ? TEXT("Uncategorized") : E.Category);
        return Cats;
    }
};
