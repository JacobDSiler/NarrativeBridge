// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "QuestAsset.generated.h"

UENUM(BlueprintType)
enum class ENB_QuestState : uint8
{
	NotStarted,
	Started,
	Completed,
	Failed
};

USTRUCT(BlueprintType)
struct FNB_QuestObjective
{
	GENERATED_BODY()

	/** Unique identifier for this objective (e.g. "TalkToStanton"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	FName Id;

	/** Display text shown in the quest journal (e.g. "Talk to Stanton about the ring"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	FText DisplayName;

	/** Designer description / notes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective", meta=(MultiLine=true))
	FText Description;

	/** If true, this objective is optional and won't block quest completion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	bool bOptional = false;

	/** For countable objectives (e.g. "Collect 5 herbs"). 0 = single completion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective", meta=(ClampMin="0"))
	int32 RequiredCount = 0;

	/**
	 * Conditions that must pass for this objective to be completable.
	 * Uses the standard tag map: "require" = condition expression.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	TMap<FName, FString> Conditions;

	/** Actions triggered when this objective completes. Standard tags: "set", "event", "addtag", etc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	TMap<FName, FString> OnComplete;
};

UCLASS(BlueprintType)
class NARRATIVECORE_API UQuestAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Unique quest identifier (matches QuestStart/QuestComplete tag values in dialogue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	FName QuestId;

	/** Human-readable quest name (e.g. "The Lost Ring"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	FText DisplayName;

	/** Quest journal description. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest", meta=(MultiLine=true))
	FText Description;

	/** The NPC who gives this quest (links to GameContext characters). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	FName QuestGiver;

	/** Ordered list of objectives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	TArray<FNB_QuestObjective> Objectives;

	const FNB_QuestObjective* FindObjective(FName ObjectiveId) const
	{
		return Objectives.FindByPredicate([ObjectiveId](const FNB_QuestObjective& O)
		{
			return O.Id == ObjectiveId;
		});
	}
};
