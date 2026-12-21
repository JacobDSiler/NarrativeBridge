// NarrativeDebugCommands.cpp
// Drop into NarrativeCore/Private/ and recompile.
//
// Console commands (open with ~ in PIE):
//   nb.state              — dump all facts (bools, ints, floats, strings) + tags
//   nb.quests             — dump all quest states
//   nb.all                — both of the above
//   nb.set b HasRing true — set a bool at runtime
//   nb.set i Score 5      — set an int
//   nb.set s Name Bob     — set a string
//   nb.quest start FindRing
//   nb.quest complete FindRing
//   nb.quest fail FindRing
//   nb.quest abandon FindRing

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "HAL/IConsoleManager.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeQuestSubsystem.h"

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

static UWorld* NB_GetWorld()
{
    if (!GEngine) return nullptr;
    for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
    {
        if (Ctx.WorldType == EWorldType::PIE || Ctx.WorldType == EWorldType::Game)
            if (Ctx.World()) return Ctx.World();
    }
    return nullptr;
}

static UNarrativeStateSubsystem* NB_State()
{
    UWorld* W = NB_GetWorld();
    if (!W || !W->GetGameInstance()) return nullptr;
    return W->GetGameInstance()->GetSubsystem<UNarrativeStateSubsystem>();
}

static UNarrativeQuestSubsystem* NB_Quests()
{
    UWorld* W = NB_GetWorld();
    if (!W || !W->GetGameInstance()) return nullptr;
    return W->GetGameInstance()->GetSubsystem<UNarrativeQuestSubsystem>();
}

static void Print(const FString& Msg, FColor Color = FColor::Cyan)
{
    UE_LOG(LogTemp, Log, TEXT("%s"), *Msg);
    if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 8.f, Color, Msg);
}

static FString QuestStateStr(EQuestStageState S)
{
    switch (S)
    {
    case EQuestStageState::None:      return TEXT("None");
    case EQuestStageState::Started:   return TEXT("Started");
    case EQuestStageState::Completed: return TEXT("Completed");
    case EQuestStageState::Failed:    return TEXT("Failed");
    case EQuestStageState::Abandoned: return TEXT("Abandoned");
    default:                          return TEXT("Unknown");
    }
}

// ---------------------------------------------------------------------------
// nb.state
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_State(
    TEXT("nb.state"),
    TEXT("Dump all NarrativeBridge facts (bools/ints/floats/strings) and gameplay tags."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        UNarrativeStateSubsystem* S = NB_State();
        if (!S) { Print(TEXT("[NB] Not running — start PIE first."), FColor::Red); return; }

        Print(TEXT("══ NarrativeBridge State ══"), FColor::Yellow);

        if (S->Facts.Bools.Num())
        {
            Print(TEXT("  Bools:"), FColor::White);
            for (const auto& KV : S->Facts.Bools)
                Print(FString::Printf(TEXT("    %s = %s"), *KV.Key.ToString(),
                    KV.Value ? TEXT("true") : TEXT("false")), FColor::Green);
        }
        else Print(TEXT("  Bools: (none)"), FColor::White);

        if (S->Facts.Ints.Num())
        {
            Print(TEXT("  Ints:"), FColor::White);
            for (const auto& KV : S->Facts.Ints)
                Print(FString::Printf(TEXT("    %s = %d"), *KV.Key.ToString(), KV.Value), FColor::Cyan);
        }

        if (S->Facts.Floats.Num())
        {
            Print(TEXT("  Floats:"), FColor::White);
            for (const auto& KV : S->Facts.Floats)
                Print(FString::Printf(TEXT("    %s = %.3f"), *KV.Key.ToString(), KV.Value), FColor::Cyan);
        }

        if (S->Facts.Strings.Num())
        {
            Print(TEXT("  Strings:"), FColor::White);
            for (const auto& KV : S->Facts.Strings)
                Print(FString::Printf(TEXT("    %s = \"%s\""), *KV.Key.ToString(), *KV.Value), FColor::Cyan);
        }

        TArray<FGameplayTag> TagArr;
        S->Tags.GetGameplayTagArray(TagArr);
        if (TagArr.Num())
        {
            Print(TEXT("  Tags:"), FColor::White);
            for (const FGameplayTag& T : TagArr)
                Print(FString::Printf(TEXT("    %s"), *T.ToString()), FColor::Orange);
        }
        else Print(TEXT("  Tags: (none)"), FColor::White);

        Print(TEXT("══════════════════════════"), FColor::Yellow);
    })
);

// ---------------------------------------------------------------------------
// nb.quests
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Quests(
    TEXT("nb.quests"),
    TEXT("Dump all NarrativeBridge quest states."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        UNarrativeQuestSubsystem* Q = NB_Quests();
        if (!Q) { Print(TEXT("[NB] Not running — start PIE first."), FColor::Red); return; }

        Print(TEXT("══ NarrativeBridge Quests ══"), FColor::Yellow);
        const auto& States = Q->GetQuestStates();
        if (!States.Num())
            Print(TEXT("  (no quests started)"), FColor::White);
        else
        {
            for (const auto& KV : States)
            {
                FColor C = FColor::White;
                switch (KV.Value.State)
                {
                case EQuestStageState::Started:   C = FColor::Green;  break;
                case EQuestStageState::Completed: C = FColor::Cyan;   break;
                case EQuestStageState::Failed:    C = FColor::Red;    break;
                case EQuestStageState::Abandoned: C = FColor::Orange; break;
                default: break;
                }
                Print(FString::Printf(TEXT("  %-24s %s  (stage %d)"),
                    *KV.Key.ToString(), *QuestStateStr(KV.Value.State), KV.Value.CurrentStage), C);
            }
        }
        Print(TEXT("════════════════════════════"), FColor::Yellow);
    })
);

// ---------------------------------------------------------------------------
// nb.all
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_All(
    TEXT("nb.all"),
    TEXT("Dump all NarrativeBridge state and quests."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        IConsoleManager::Get().FindConsoleObject(TEXT("nb.state"))
            ->AsCommand()->Execute(TArray<FString>(), nullptr, *GLog);
        IConsoleManager::Get().FindConsoleObject(TEXT("nb.quests"))
            ->AsCommand()->Execute(TArray<FString>(), nullptr, *GLog);
    })
);

// ---------------------------------------------------------------------------
// nb.set b/i/s/f Key Value
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Set(
    TEXT("nb.set"),
    TEXT("Set a NarrativeBridge fact.\n  nb.set b HasRing true\n  nb.set i Score 5\n  nb.set f Speed 1.5\n  nb.set s Name Bob"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() < 3) { Print(TEXT("[NB] Usage: nb.set b/i/f/s Key Value"), FColor::Red); return; }
        UNarrativeStateSubsystem* S = NB_State();
        if (!S) { Print(TEXT("[NB] Not running."), FColor::Red); return; }

        const FString& Type  = Args[0];
        const FName    Key   = FName(*Args[1]);
        const FString& Value = Args[2];

        if (Type == TEXT("b") || Type == TEXT("bool"))
        {
            const bool V = Value.Equals(TEXT("true"), ESearchCase::IgnoreCase) || Value == TEXT("1");
            S->SetBool(Key, V);
            Print(FString::Printf(TEXT("[NB] bool %s = %s"), *Key.ToString(), V ? TEXT("true") : TEXT("false")), FColor::Green);
        }
        else if (Type == TEXT("i") || Type == TEXT("int"))
        {
            S->SetInt(Key, FCString::Atoi(*Value));
            Print(FString::Printf(TEXT("[NB] int %s = %d"), *Key.ToString(), FCString::Atoi(*Value)), FColor::Green);
        }
        else if (Type == TEXT("f") || Type == TEXT("float"))
        {
            S->SetFloat(Key, FCString::Atof(*Value));
            Print(FString::Printf(TEXT("[NB] float %s = %.3f"), *Key.ToString(), FCString::Atof(*Value)), FColor::Green);
        }
        else if (Type == TEXT("s") || Type == TEXT("str"))
        {
            S->SetStr(Key, Value);
            Print(FString::Printf(TEXT("[NB] string %s = \"%s\""), *Key.ToString(), *Value), FColor::Green);
        }
        else
            Print(FString::Printf(TEXT("[NB] Unknown type '%s'. Use b, i, f, or s."), *Type), FColor::Red);
    })
);

// ---------------------------------------------------------------------------
// nb.quest start/complete/fail/abandon QuestID
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Quest(
    TEXT("nb.quest"),
    TEXT("Drive a quest state.\n  nb.quest start FindRing\n  nb.quest complete FindRing\n  nb.quest fail FindRing\n  nb.quest abandon FindRing"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() < 2) { Print(TEXT("[NB] Usage: nb.quest start/complete/fail/abandon QuestID"), FColor::Red); return; }
        UNarrativeQuestSubsystem* Q = NB_Quests();
        if (!Q) { Print(TEXT("[NB] Not running."), FColor::Red); return; }

        const FString& Cmd = Args[0];
        const FName    Id  = FName(*Args[1]);

        if      (Cmd == TEXT("start"))    { Q->StartQuest(Id);    Print(FString::Printf(TEXT("[NB] Quest '%s' started."),    *Id.ToString()), FColor::Green); }
        else if (Cmd == TEXT("complete")) { Q->CompleteQuest(Id); Print(FString::Printf(TEXT("[NB] Quest '%s' completed."),  *Id.ToString()), FColor::Cyan); }
        else if (Cmd == TEXT("fail"))     { Q->FailQuest(Id);     Print(FString::Printf(TEXT("[NB] Quest '%s' failed."),     *Id.ToString()), FColor::Red); }
        else if (Cmd == TEXT("abandon"))  { Q->AbandonQuest(Id);  Print(FString::Printf(TEXT("[NB] Quest '%s' abandoned."),  *Id.ToString()), FColor::Orange); }
        else Print(FString::Printf(TEXT("[NB] Unknown command '%s'."), *Cmd), FColor::Red);
    })
);
