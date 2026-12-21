#include "NarrativePreviewQuestStore.h"
#include "Logging/LogMacros.h"



bool UNarrativePreviewQuestStore::CheckCondition(const FString& Condition)
{
    // 1. Handle Compound Conditions (AND)
    if (Condition.Contains(TEXT("&&")))
    {
        TArray<FString> SubConditions;
        Condition.ParseIntoArray(SubConditions, TEXT("&&"), true);

        for (const FString& Sub : SubConditions)
        {
            // If ANY part fails, the whole requirement fails
            if (!CheckSingleCondition(Sub.TrimStartAndEnd()))
            {
                return false; 
            }
        }
        return true; // All passed
    }

    // 2. Handle Single Condition
    return CheckSingleCondition(Condition);
}

bool UNarrativePreviewQuestStore::CheckSingleCondition(const FString& Condition)
{
    FString LHS, RHS;
    FString Op;

    // 1. Determine Operator (Greedy match: Check 2-char ops before 1-char ops)
    if (Condition.Contains(TEXT(">=")))      { Op = ">="; }
    else if (Condition.Contains(TEXT("<="))) { Op = "<="; }
    else if (Condition.Contains(TEXT("!="))) { Op = "!="; }
    else if (Condition.Contains(TEXT("=="))) { Op = "=="; }
    else if (Condition.Contains(TEXT(">")))  { Op = ">"; }
    else if (Condition.Contains(TEXT("<")))  { Op = "<"; }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Logic Parse Error: No valid operator found in [%s]"), *Condition);
        return false;
    }

    // Split
    Condition.Split(Op, &LHS, &RHS);
    LHS.TrimStartAndEndInline();
    RHS.TrimStartAndEndInline();

    // 2. Fetch Current Value
    // We try to guess the type based on the Variable Name or the RHS format.
    
	// --- QUEST CHECK ---
	if (LHS.StartsWith("QuestState_", ESearchCase::IgnoreCase))
	{
		// 1. Extract Name
		FString QuestNameStr = LHS.RightChop(11);
        
		// 2. AGGRESSIVE CLEANUP
		// Remove spaces that might have snuck in (e.g. "QuestState_ FindRing")
		QuestNameStr.TrimStartAndEndInline();
        
		// 3. Lookup
		FName QuestID(*QuestNameStr);
		EQuestStageState State = GetQuestState(QuestID);
        
		FString StateStr;
		switch (State) {
		case EQuestStageState::None:      StateStr="None"; break;
		case EQuestStageState::Started:   StateStr="Started"; break;
		case EQuestStageState::Completed: StateStr="Completed"; break;
		case EQuestStageState::Failed:    StateStr="Failed"; break;
		case EQuestStageState::Abandoned: StateStr="Abandoned"; break;
		}

		// 4. Debugging Output (Check Output Log to see mismatch)
		 UE_LOG(LogTemp, Log, TEXT("Quest Logic: ID='%s' | StoreState='%s' | Required='%s' | Operator='%s'"), 
		    *QuestNameStr, *StateStr, *RHS, *Op);

		if (Op == "==") return StateStr.Equals(RHS, ESearchCase::IgnoreCase);
		if (Op == "!=") return !StateStr.Equals(RHS, ESearchCase::IgnoreCase);
		return false;
	}

    // --- NUMERIC CHECK (Int/Float) ---
    // If the Required Value (RHS) is a number, treat as math
    if (RHS.IsNumeric())
    {
        int32 Current = GetInt(FName(*LHS)); // Defaults to 0 if missing
        int32 Req = FCString::Atoi(*RHS);

        if (Op == "==") return Current == Req;
        if (Op == "!=") return Current != Req;
        if (Op == ">=") return Current >= Req;
        if (Op == "<=") return Current <= Req;
        if (Op == ">")  return Current >  Req;
        if (Op == "<")  return Current <  Req;
    }

    // --- BOOLEAN CHECK ---
    if (RHS.Equals("true", ESearchCase::IgnoreCase) || RHS.Equals("false", ESearchCase::IgnoreCase))
    {
        bool bCurrent = GetBool(FName(*LHS));
        bool bReq = RHS.ToBool();
        
        if (Op == "==") return bCurrent == bReq;
        if (Op == "!=") return bCurrent != bReq;
        // >, < don't make sense for bools, usually return false
        return false;
    }

    // --- STRING CHECK ---
    // Fallback to string comparison
    FString CurrentStr = GetStr(FName(*LHS));
    if (Op == "==") return CurrentStr.Equals(RHS, ESearchCase::IgnoreCase);
    if (Op == "!=") return !CurrentStr.Equals(RHS, ESearchCase::IgnoreCase);

    return false;
}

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
