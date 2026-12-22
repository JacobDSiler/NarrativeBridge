#include "NarrativeStateSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "NarrativeSaveGame.h"
#include "Engine/GameInstance.h"
#include "GameplayTagsManager.h"
#include "Kismet/GameplayStatics.h"

static FString TrimWS(FString S) { S.TrimStartAndEndInline(); return S; }

// ---------------------------------------------------------------------------
// EvaluateSimple — unified condition evaluator used by BOTH runtime and editor.
//
// Supported syntax:
//   tag:Namespace.Tag.Name          — gameplay tag present in subsystem
//   QuestState_QuestID==Started     — quest lifecycle state check
//   QuestState_QuestID!=Completed   — inequality also supported
//   BoolVar==true / BoolVar==false
//   IntVar==5 / IntVar>3 / IntVar<=10
//   StringVar==SomeValue
//   FloatVar>1.5
//   Expr1 && Expr2                  — AND
//   Expr1 || Expr2                  — OR (evaluated after AND groups)
// ---------------------------------------------------------------------------
bool UNarrativeStateSubsystem::EvaluateSimple(const FString& Expr) const
{
    if (Expr.IsEmpty())
        return true;

    // Split into OR blocks first, then AND within each block.
    TArray<FString> OrBlocks;
    Expr.ParseIntoArray(OrBlocks, TEXT("||"), true);
    if (OrBlocks.Num() == 0)
        OrBlocks.Add(Expr);

    for (FString OrBlock : OrBlocks)
    {
        bool bAndOk = true;

        TArray<FString> AndTerms;
        OrBlock.ParseIntoArray(AndTerms, TEXT("&&"), true);
        if (AndTerms.Num() == 0)
            AndTerms.Add(OrBlock);

        for (FString Term : AndTerms)
        {
            Term = TrimWS(Term);
            if (Term.IsEmpty())
                continue;

            // ----------------------------------------------------------------
            // tag:Namespace.Tag.Name
            // ----------------------------------------------------------------
            if (Term.StartsWith(TEXT("tag:")))
            {
                const FString TagStr = TrimWS(Term.Mid(4));
                const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(
                    FName(*TagStr), /*bErrorIfNotFound=*/false);
                if (!Tag.IsValid() || !Tags.HasTag(Tag))
                {
                    bAndOk = false; break;
                }
                continue;
            }

            // ----------------------------------------------------------------
            // Parse operator — must come before any prefix checks so we have
            // LHS and RHS for all remaining cases.
            // ----------------------------------------------------------------
            FString LHS, RHS, Op;
            // Order matters — check 2-char operators before 1-char ones.
            if      (Term.Split(TEXT("=="), &LHS, &RHS)) Op = TEXT("==");
            else if (Term.Split(TEXT("!="), &LHS, &RHS)) Op = TEXT("!=");
            else if (Term.Split(TEXT(">="), &LHS, &RHS)) Op = TEXT(">=");
            else if (Term.Split(TEXT("<="), &LHS, &RHS)) Op = TEXT("<=");
            else if (Term.Split(TEXT(">"),  &LHS, &RHS)) Op = TEXT(">");
            else if (Term.Split(TEXT("<"),  &LHS, &RHS)) Op = TEXT("<");
            else
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("[EvaluateSimple] No operator found in term: \"%s\""), *Term);
                bAndOk = false; break;
            }
            LHS = TrimWS(LHS);
            RHS = TrimWS(RHS);

            // ----------------------------------------------------------------
            // QuestState_QuestID == None/Started/Completed/Failed/Abandoned
            // Reads from NarrativeQuestSubsystem — the runtime source of truth.
            // ----------------------------------------------------------------
            if (LHS.StartsWith(TEXT("QuestState_"), ESearchCase::IgnoreCase))
            {
                const FString QuestIdStr = LHS.RightChop(11); // chop "QuestState_"
                const FName   QuestId(*QuestIdStr);

                // Resolve quest state as string
                FString StateStr = TEXT("None");
                if (const UGameInstance* GI = GetGameInstance())
                {
                    if (const UNarrativeQuestSubsystem* Quests =
                            GI->GetSubsystem<UNarrativeQuestSubsystem>())
                    {
                        switch (Quests->GetQuestState(QuestId))
                        {
                        case EQuestStageState::None:      StateStr = TEXT("None");      break;
                        case EQuestStageState::Started:   StateStr = TEXT("Started");   break;
                        case EQuestStageState::Completed: StateStr = TEXT("Completed"); break;
                        case EQuestStageState::Failed:    StateStr = TEXT("Failed");    break;
                        case EQuestStageState::Abandoned: StateStr = TEXT("Abandoned"); break;
                        }
                    }
                }

                UE_LOG(LogTemp, Verbose,
                    TEXT("[EvaluateSimple] Quest '%s' state='%s' op='%s' rhs='%s'"),
                    *QuestIdStr, *StateStr, *Op, *RHS);

                const bool bMatch = StateStr.Equals(RHS, ESearchCase::IgnoreCase);
                const bool bResult = (Op == TEXT("==")) ? bMatch : !bMatch;
                // Only == and != make sense for state strings
                if (!bResult) { bAndOk = false; break; }
                continue;
            }

            // ----------------------------------------------------------------
            // Bool facts
            // ----------------------------------------------------------------
            if (Facts.Bools.Contains(FName(*LHS)))
            {
                const bool LV = Facts.Bools[FName(*LHS)];
                const bool RV = RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase)
                             || RHS == TEXT("1");
                const bool bResult = (Op == TEXT("==")) ? (LV == RV) : (LV != RV);
                if (!bResult) { bAndOk = false; break; }
                continue;
            }

            // ----------------------------------------------------------------
            // Int facts
            // ----------------------------------------------------------------
            if (Facts.Ints.Contains(FName(*LHS)))
            {
                const int32 LV = Facts.Ints[FName(*LHS)];
                const int32 RV = FCString::Atoi(*RHS);
                bool bResult = false;
                if      (Op == TEXT("==")) bResult = (LV == RV);
                else if (Op == TEXT("!=")) bResult = (LV != RV);
                else if (Op == TEXT(">"))  bResult = (LV >  RV);
                else if (Op == TEXT("<"))  bResult = (LV <  RV);
                else if (Op == TEXT(">=")) bResult = (LV >= RV);
                else if (Op == TEXT("<=")) bResult = (LV <= RV);
                if (!bResult) { bAndOk = false; break; }
                continue;
            }

            // ----------------------------------------------------------------
            // Float facts
            // ----------------------------------------------------------------
            if (Facts.Floats.Contains(FName(*LHS)))
            {
                const float LV = Facts.Floats[FName(*LHS)];
                const float RV = FCString::Atof(*RHS);
                bool bResult = false;
                if      (Op == TEXT("==")) bResult = FMath::IsNearlyEqual(LV, RV);
                else if (Op == TEXT("!=")) bResult = !FMath::IsNearlyEqual(LV, RV);
                else if (Op == TEXT(">"))  bResult = (LV >  RV);
                else if (Op == TEXT("<"))  bResult = (LV <  RV);
                else if (Op == TEXT(">=")) bResult = (LV >= RV);
                else if (Op == TEXT("<=")) bResult = (LV <= RV);
                if (!bResult) { bAndOk = false; break; }
                continue;
            }

            // ----------------------------------------------------------------
            // String facts
            // ----------------------------------------------------------------
            if (Facts.Strings.Contains(FName(*LHS)))
            {
                const FString& LV = Facts.Strings[FName(*LHS)];
                const bool bMatch = LV.Equals(RHS, ESearchCase::IgnoreCase);
                const bool bResult = (Op == TEXT("==")) ? bMatch : !bMatch;
                if (!bResult) { bAndOk = false; break; }
                continue;
            }

            // ----------------------------------------------------------------
            // Variable not found in any store.
            // QuestState_ variables default to "None" when not in the subsystem,
            // so "QuestState_X==None" is already handled above.
            // For regular facts, an unknown variable means the condition cannot
            // be satisfied — fail closed so missing vars are visible in log.
            // ----------------------------------------------------------------
            UE_LOG(LogTemp, Warning,
                TEXT("[EvaluateSimple] Variable '%s' not found in any fact store. Condition fails."),
                *LHS);
            bAndOk = false;
            break;
        }

        if (bAndOk)
            return true; // This OR block passed — whole expression is true
    }

    return false;
}


// ---------------------------------------------------------------------------
// Save / Load
// ---------------------------------------------------------------------------
bool UNarrativeStateSubsystem::SaveState(const FString& SlotName, int32 UserIndex)
{
    if (SlotName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[NarrativeState] SaveState called with an empty slot name."));
        return false;
    }

    UNarrativeSaveGame* Save = Cast<UNarrativeSaveGame>(
        UGameplayStatics::CreateSaveGameObject(UNarrativeSaveGame::StaticClass()));
    if (!Save)
    {
        return false;
    }

    Save->SavedFacts = Facts;
    Save->SavedTags = Tags;
    if (const UGameInstance* GI = GetGameInstance())
    {
        if (const UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
        {
            Save->QuestStates = Quests->GetQuestStates();
        }
    }

    const bool bOk = UGameplayStatics::SaveGameToSlot(Save, SlotName, UserIndex);
    UE_LOG(LogTemp, Log, TEXT("[NarrativeState] SaveState '%s' -> %s"),
        *SlotName, bOk ? TEXT("ok") : TEXT("FAILED"));
    return bOk;
}

bool UNarrativeStateSubsystem::LoadState(const FString& SlotName, int32 UserIndex)
{
    if (!UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex))
    {
        UE_LOG(LogTemp, Warning, TEXT("[NarrativeState] LoadState: no save in slot '%s'."), *SlotName);
        return false;
    }

    const UNarrativeSaveGame* Save = Cast<UNarrativeSaveGame>(
        UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));
    if (!Save)
    {
        UE_LOG(LogTemp, Warning, TEXT("[NarrativeState] LoadState: slot '%s' is not a narrative save."), *SlotName);
        return false;
    }

    Facts = Save->SavedFacts;
    Tags = Save->SavedTags;
    if (const UGameInstance* GI = GetGameInstance())
    {
        if (UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
        {
            Quests->SetQuestStates(Save->QuestStates);
        }
    }

    // Variables added to a registry after the save was written still get their defaults.
    SeedFromRegistries();

    OnChanged.Broadcast(NAME_None);
    UE_LOG(LogTemp, Log, TEXT("[NarrativeState] LoadState '%s' -> ok"), *SlotName);
    return true;
}

bool UNarrativeStateSubsystem::DoesSaveExist(const FString& SlotName, int32 UserIndex) const
{
    return UGameplayStatics::DoesSaveGameExist(SlotName, UserIndex);
}

void UNarrativeStateSubsystem::ClearState()
{
    Facts = FNB_Facts();
    Tags.Reset();
    if (const UGameInstance* GI = GetGameInstance())
    {
        if (UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
        {
            Quests->SetQuestStates(TMap<FName, FQuestRuntimeState>());
        }
    }
    OnChanged.Broadcast(NAME_None);
}
