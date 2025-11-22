// Copyright ...

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "NarrativeQuestSubsystem.generated.h"

/** Basic quest lifecycle states */
UENUM(BlueprintType)
enum class EQuestStageState : uint8
{
	None,
	Started,
	Completed,
	Failed,
	Abandoned
};

/** Runtime record for a quest */
USTRUCT(BlueprintType)
struct FQuestRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quest")
	EQuestStageState State = EQuestStageState::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Quest")
	int32 CurrentStage = 0;
};

/**
 * Central quest manager for NarrativeBridge.
 * Tracks simple quest start / complete / fail / abandon lifecycle events.
 */
UCLASS(BlueprintType)
class NARRATIVEBRIDGE_API UNarrativeQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	/** Starts (or restarts) a quest by id */
	UFUNCTION(BlueprintCallable, Category="Quest")
	void StartQuest(FName QuestID);

	/** Marks the quest complete */
	UFUNCTION(BlueprintCallable, Category="Quest")
	void CompleteQuest(FName QuestID);

	/** Marks the quest failed */
	UFUNCTION(BlueprintCallable, Category="Quest")
	void FailQuest(FName QuestID);

	/** Abandons / cancels a quest */
	UFUNCTION(BlueprintCallable, Category="Quest")
	void AbandonQuest(FName QuestID);

	/** Retrieve current status */
	UFUNCTION(BlueprintPure, Category="Quest")
	EQuestStageState GetQuestState(FName QuestID) const;
	FString GetQuestStateAsString(FName QuestID) const;

	/** Helper To Reset All Quests. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Quest")
	void ResetAllQuests();

	/** Optional helper to log everything */
	UFUNCTION(Exec)
	void DebugPrintQuests();

private:

	/** Map of active quest states keyed by quest ID */
	UPROPERTY(VisibleAnywhere, Category="Quest")
	TMap<FName, FQuestRuntimeState> QuestStates;

public:
	[[nodiscard]] TMap<FName, FQuestRuntimeState> GetQuestStates() const
	{
		return QuestStates;
	}
};