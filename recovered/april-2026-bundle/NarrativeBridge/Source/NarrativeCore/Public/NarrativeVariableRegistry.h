#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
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

    bool IsValid() const { return !Name.IsNone() && !Name.ToString().IsEmpty(); }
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
