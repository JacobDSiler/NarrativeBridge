// Copyright ...

#include "NarrativeQuestSubsystem.h"

void UNarrativeQuestSubsystem::StartQuest(FName QuestID)
{
    if (!QuestID.IsNone())
    {
        FQuestRuntimeState& Q = QuestStates.FindOrAdd(QuestID);
        Q.State = EQuestStageState::Started;
        Q.CurrentStage = 0;
        UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] StartQuest -> %s"), *QuestID.ToString());
    }
}

void UNarrativeQuestSubsystem::CompleteQuest(FName QuestID)
{
    if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
    {
        Q->State = EQuestStageState::Completed;
        UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] CompleteQuest -> %s"), *QuestID.ToString());
    }
}

void UNarrativeQuestSubsystem::FailQuest(FName QuestID)
{
    if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
    {
        Q->State = EQuestStageState::Failed;
        UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] FailQuest -> %s"), *QuestID.ToString());
    }
}

void UNarrativeQuestSubsystem::AbandonQuest(FName QuestID)
{
    if (FQuestRuntimeState* Q = QuestStates.Find(QuestID))
    {
        Q->State = EQuestStageState::Abandoned;
        UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] AbandonQuest -> %s"), *QuestID.ToString());
    }
}

EQuestStageState UNarrativeQuestSubsystem::GetQuestState(FName QuestID) const
{
    if (const FQuestRuntimeState* Q = QuestStates.Find(QuestID))
    {
        return Q->State;
    }
    return EQuestStageState::None;
}

// in UQuestSubsystem
FString UNarrativeQuestSubsystem::GetQuestStateAsString(FName QuestID) const
{
    switch (GetQuestState(QuestID))
    {
    case EQuestStageState::Started:    return "Started";
    case EQuestStageState::Completed:  return "Completed";
    case EQuestStageState::Failed:     return "Failed";
    case EQuestStageState::Abandoned:  return "Abandoned";
    default:                           return "None";
    }
}

void UNarrativeQuestSubsystem::ResetAllQuests()
{
    QuestStates.Empty();
    UE_LOG(LogTemp, Log, TEXT("[QuestSubsystem] ResetAllQuests - all quests cleared"));
}


void UNarrativeQuestSubsystem::DebugPrintQuests()
{
    UE_LOG(LogTemp, Log, TEXT("---- Active Quests ----"));
    for (const auto& Pair : QuestStates)
    {
        UE_LOG(LogTemp, Log, TEXT("%s -> %d"), *Pair.Key.ToString(), (int32)Pair.Value.State);
    }
}
