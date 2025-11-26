#include "NarrativePreviewQuestStore.h"
#include "Logging/LogMacros.h"

void UNarrativePreviewQuestStore::StartQuest(FName QuestID)
{
	if (!QuestID.IsNone())
	{
		FQuestRuntimeState& Q = QuestStates.FindOrAdd(QuestID);
		Q.State = EQuestStageState::Started;
		Q.CurrentStage = 0;
		UE_LOG(LogTemp, Log, TEXT("[PreviewQuestStore] StartQuest -> %s"), *QuestID.ToString());
	}
}

void UNarrativePreviewQuestStore::CompleteQuest(FName QuestID)
{
	if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
	{
		Q->State = EQuestStageState::Completed;
		UE_LOG(LogTemp, Log, TEXT("[PreviewQuestStore] CompleteQuest -> %s"), *QuestID.ToString());
	}
}

void UNarrativePreviewQuestStore::FailQuest(FName QuestID)
{
	if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
	{
		Q->State = EQuestStageState::Failed;
		UE_LOG(LogTemp, Log, TEXT("[PreviewQuestStore] FailQuest -> %s"), *QuestID.ToString());
	}
}

void UNarrativePreviewQuestStore::AbandonQuest(FName QuestID)
{
	if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
	{
		Q->State = EQuestStageState::Abandoned;
		UE_LOG(LogTemp, Log, TEXT("[PreviewQuestStore] AbandonQuest -> %s"), *QuestID.ToString());
	}
}

EQuestStageState UNarrativePreviewQuestStore::GetQuestState(FName QuestID) const
{
	if (const FQuestRuntimeState* Q = QuestStates.Find(QuestID))
	{
		return Q->State;
	}
	return EQuestStageState::None;
}

void UNarrativePreviewQuestStore::DebugPrintQuests() const
{
	UE_LOG(LogTemp, Log, TEXT("---- Preview Quests ----"));
	for (const auto& Pair : QuestStates)
	{
		UE_LOG(LogTemp, Log, TEXT("%s -> %d"), *Pair.Key.ToString(), (int32)Pair.Value.State);
	}
}

void UNarrativePreviewQuestStore::Evaluate(const FString& CommandText)
{
	TArray<FString> Parts;
	CommandText.ParseIntoArray(Parts, TEXT(" "), true);

	if (Parts.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[PreviewQuestStore] Evaluate: empty command"));
		return;
	}

	const FString& Cmd = Parts[0];

	// --- StartQuest QuestID ---
	if (Cmd.Equals(TEXT("StartQuest"), ESearchCase::IgnoreCase))
	{
		if (Parts.Num() >= 2)
		{
			StartQuest(FName(*Parts[1]));
		}
		return;
	}

	// --- CompleteQuest QuestID ---
	if (Cmd.Equals(TEXT("CompleteQuest"), ESearchCase::IgnoreCase))
	{
		if (Parts.Num() >= 2)
		{
			CompleteQuest(FName(*Parts[1]));
		}
		return;
	}

	// --- FailQuest QuestID ---
	if (Cmd.Equals(TEXT("FailQuest"), ESearchCase::IgnoreCase))
	{
		if (Parts.Num() >= 2)
		{
			FailQuest(FName(*Parts[1]));
		}
		return;
	}

	// --- AbandonQuest QuestID ---
	if (Cmd.Equals(TEXT("AbandonQuest"), ESearchCase::IgnoreCase))
	{
		if (Parts.Num() >= 2)
		{
			AbandonQuest(FName(*Parts[1]));
		}
		return;
	}

	// --- AdvanceStage QuestID ---
	if (Cmd.Equals(TEXT("AdvanceStage"), ESearchCase::IgnoreCase))
	{
		if (Parts.Num() >= 2)
		{
			FName QuestId(*Parts[1]);
			if (FQuestRuntimeState* Q = QuestStates.Find(QuestId))
			{
				Q->CurrentStage++;
				UE_LOG(LogTemp, Log, TEXT("[PreviewQuestStore] AdvanceStage -> %s (%d)"),
					*QuestId.ToString(), Q->CurrentStage);
			}
		}
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[PreviewQuestStore] Unknown command: %s"), *CommandText);
}

