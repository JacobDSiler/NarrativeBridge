#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "NarrativeStateSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeChanged, FName, KeyOrTag);

USTRUCT(BlueprintType)
struct FNB_Facts
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="NarrativeBridge|State") TMap<FName, int32>   Ints;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="NarrativeBridge|State") TMap<FName, float>   Floats;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="NarrativeBridge|State") TMap<FName, bool>    Bools;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="NarrativeBridge|State") TMap<FName, FString> Strings;
};

/**
 * Game-instance subsystem that stores all narrative world state.
 * Access via Get Game Instance → Get Subsystem (NarrativeStateSubsystem).
 */
UCLASS(DisplayName="Narrative State Subsystem")
class NARRATIVECORE_API UNarrativeStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// ── Gameplay Tags ─────────────────────────────────────────────────────────

	UPROPERTY(BlueprintReadOnly, Category="NarrativeBridge|State|Tags")
	FGameplayTagContainer Tags;

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|Tags",
		meta=(ToolTip="Returns true if the narrative tag container has this tag."))
	bool HasTag(FGameplayTag Tag) const { return Tags.HasTag(Tag); }

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Tags",
		meta=(ToolTip="Add a gameplay tag to the narrative state."))
	void AddTag(FGameplayTag Tag) { Tags.AddTag(Tag); OnChanged.Broadcast(Tag.GetTagName()); }

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Tags",
		meta=(ToolTip="Remove a gameplay tag from the narrative state."))
	void RemoveTag(FGameplayTag Tag) { Tags.RemoveTag(Tag); OnChanged.Broadcast(Tag.GetTagName()); }

	// ── Booleans ──────────────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Bool",
		meta=(ToolTip="Set a named boolean in the narrative state store."))
	void SetBool(FName Key, bool Value) { Facts.Bools.FindOrAdd(Key) = Value; OnChanged.Broadcast(Key); }

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|Bool",
		meta=(ToolTip="Get a named boolean. Returns false if not set."))
	bool GetBool(FName Key) const { if (const bool* V = Facts.Bools.Find(Key)) return *V; return false; }

	// ── Integers ──────────────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Int",
		meta=(ToolTip="Set a named integer in the narrative state store."))
	void SetInt(FName Key, int32 Value) { Facts.Ints.FindOrAdd(Key) = Value; OnChanged.Broadcast(Key); }

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|Int",
		meta=(ToolTip="Get a named integer. Returns 0 if not set."))
	int32 GetInt(FName Key) const { if (const int32* V = Facts.Ints.Find(Key)) return *V; return 0; }

	// ── Floats ────────────────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Float",
		meta=(ToolTip="Set a named float in the narrative state store."))
	void SetFloat(FName Key, float Value) { Facts.Floats.FindOrAdd(Key) = Value; OnChanged.Broadcast(Key); }

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|Float",
		meta=(ToolTip="Get a named float. Returns 0.0 if not set."))
	float GetFloat(FName Key) const { if (const float* V = Facts.Floats.Find(Key)) return *V; return 0.f; }

	// ── Strings ───────────────────────────────────────────────────────────────

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|String",
		meta=(ToolTip="Set a named string in the narrative state store."))
	void SetStr(FName Key, const FString& Value) { Facts.Strings.FindOrAdd(Key) = Value; OnChanged.Broadcast(Key); }

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|String",
		meta=(ToolTip="Get a named string. Returns empty string if not set."))
	FString GetStr(FName Key) const { if (const FString* V = Facts.Strings.Find(Key)) return *V; return TEXT(""); }

	// ── Condition Evaluation ──────────────────────────────────────────────────

	/**
	 * Evaluate a condition expression against current state.
	 * Supports: Bool/Int/Float/String comparisons, QuestState_ checks,
	 * tag: prefix, && AND, || OR.
	 * Example: "QuestState_FindRing==Started && HasRing==true"
	 */
	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State",
		meta=(ToolTip="Evaluate a condition expression. Same syntax as dialogue require tags."))
	bool EvaluateSimple(const FString& Expr) const;

	// ── Registry Seeding ──────────────────────────────────────────────────────

	/**
	 * Seeds default variable values from all UNarrativeVariableRegistry assets
	 * found in the project. Called automatically on Initialize.
	 * Only writes variables that haven't been set yet.
	 */
	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State",
		meta=(ToolTip="Seed default values from all Variable Registry assets. Called automatically at game start."))
	void SeedFromRegistries();

	// ── Save / Load ───────────────────────────────────────────────────────────

	/**
	 * Writes facts, tags and quest states to a save slot.
	 * Quest states are included so one call captures the whole narrative layer.
	 */
	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Save",
		meta=(ToolTip="Save all narrative state to a named slot."))
	bool SaveState(const FString& SlotName = TEXT("NarrativeSave"), int32 UserIndex = 0);

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Save",
		meta=(ToolTip="Load narrative state from a named slot, replacing current state."))
	bool LoadState(const FString& SlotName = TEXT("NarrativeSave"), int32 UserIndex = 0);

	UFUNCTION(BlueprintPure, Category="NarrativeBridge|State|Save",
		meta=(ToolTip="Returns true if a narrative save exists in this slot."))
	bool DoesSaveExist(const FString& SlotName = TEXT("NarrativeSave"), int32 UserIndex = 0) const;

	UFUNCTION(BlueprintCallable, Category="NarrativeBridge|State|Save",
		meta=(ToolTip="Clear all runtime narrative state. Does not delete save files."))
	void ClearState();

	// ── Raw Facts ────────────────────────────────────────────────────────────

	UPROPERTY(BlueprintReadOnly, Category="NarrativeBridge|State")
	FNB_Facts Facts;

	// ── Events ────────────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category="NarrativeBridge|State")
	FOnNarrativeChanged OnChanged;
};
