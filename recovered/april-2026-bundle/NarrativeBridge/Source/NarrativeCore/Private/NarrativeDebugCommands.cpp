// NarrativeDebugCommands.cpp
// Drop into NarrativeCore/Private/
// Adds console commands you can run in the UE output log or ~ console:
//
//   nb.state        — dumps all facts (bools, ints, floats, strings) + gameplay tags
//   nb.quests       — dumps all quest states
//   nb.all          — both of the above
//   nb.set b HasRing true   — set a bool at runtime for testing
//   nb.set i Score 5        — set an int
//   nb.set s Name Bob       — set a string
//   nb.quest start FindRing — manually start a quest
//   nb.quest complete FindRing
//   nb.quest fail FindRing
//   nb.quest reset FindRing

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "HAL/IConsoleManager.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
static UNarrativeStateSubsystem* GetState()
{
    if (UGameInstance* GI = GEngine ? GEngine->GetWorldContexts()[0].World()->GetGameInstance() : nullptr)
        return GI->GetSubsystem<UNarrativeStateSubsystem>();
    return nullptr;
}

static UNarrativeQuestSubsystem* GetQuests()
{
    if (UGameInstance* GI = GEngine ? GEngine->GetWorldContexts()[0].World()->GetGameInstance() : nullptr)
        return GI->GetSubsystem<UNarrativeQuestSubsystem>();
    return nullptr;
}

static void PrintToScreenAndLog(const FString& Msg, FColor Color = FColor::Cyan, float Duration = 8.f)
{
    UE_LOG(LogTemp, Log, TEXT("%s"), *Msg);
    if (GEngine)
        GEngine->AddOnScreenDebugMessage(-1, Duration, Color, Msg);
}

static FString QuestStateToString(EQuestStageState State)
{
    switch (State)
    {
    case EQuestStageState::None:      return TEXT("None");
    case EQuestStageState::Started:   return TEXT("Started");
    case EQuestStageState::Completed: return TEXT("Completed");
    case EQuestStageState::Failed:    return TEXT("Failed");
    case EQuestStageState::Abandoned: return TEXT("Abandoned");
    }
    return TEXT("Unknown");
}

// ---------------------------------------------------------------------------
// nb.state — dump all facts and tags
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_State(
    TEXT("nb.state"),
    TEXT("Dump all NarrativeBridge state: facts (bools/ints/floats/strings) and gameplay tags."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        UNarrativeStateSubsystem* State = GetState();
        if (!State)
        {
            PrintToScreenAndLog(TEXT("[NB] NarrativeStateSubsystem not found. Is the game running?"), FColor::Red);
            return;
        }

        PrintToScreenAndLog(TEXT("════ NarrativeBridge State ════"), FColor::Yellow);

        // Bools
        if (State->Facts.Bools.Num() > 0)
        {
            PrintToScreenAndLog(TEXT("  ── Bools ──"), FColor::White);
            for (const auto& KV : State->Facts.Bools)
                PrintToScreenAndLog(FString::Printf(TEXT("    %s = %s"),
                    *KV.Key.ToString(), KV.Value ? TEXT("true") : TEXT("false")), FColor::Green);
        }
        else
        {
            PrintToScreenAndLog(TEXT("  Bools: (empty)"), FColor::White);
        }

        // Ints
        if (State->Facts.Ints.Num() > 0)
        {
            PrintToScreenAndLog(TEXT("  ── Ints ──"), FColor::White);
            for (const auto& KV : State->Facts.Ints)
                PrintToScreenAndLog(FString::Printf(TEXT("    %s = %d"),
                    *KV.Key.ToString(), KV.Value), FColor::Cyan);
        }

        // Floats
        if (State->Facts.Floats.Num() > 0)
        {
            PrintToScreenAndLog(TEXT("  ── Floats ──"), FColor::White);
            for (const auto& KV : State->Facts.Floats)
                PrintToScreenAndLog(FString::Printf(TEXT("    %s = %.3f"),
                    *KV.Key.ToString(), KV.Value), FColor::Cyan);
        }

        // Strings
        if (State->Facts.Strings.Num() > 0)
        {
            PrintToScreenAndLog(TEXT("  ── Strings ──"), FColor::White);
            for (const auto& KV : State->Facts.Strings)
                PrintToScreenAndLog(FString::Printf(TEXT("    %s = \"%s\""),
                    *KV.Key.ToString(), *KV.Value), FColor::Cyan);
        }

        // Gameplay Tags
        TArray<FGameplayTag> TagArray;
        State->Tags.GetGameplayTagArray(TagArray);
        if (TagArray.Num() > 0)
        {
            PrintToScreenAndLog(TEXT("  ── Gameplay Tags ──"), FColor::White);
            for (const FGameplayTag& Tag : TagArray)
                PrintToScreenAndLog(FString::Printf(TEXT("    %s"), *Tag.ToString()), FColor::Orange);
        }
        else
        {
            PrintToScreenAndLog(TEXT("  Tags: (none)"), FColor::White);
        }

        PrintToScreenAndLog(TEXT("══════════════════════════════"), FColor::Yellow);
    })
);

// ---------------------------------------------------------------------------
// nb.quests — dump all quest states
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Quests(
    TEXT("nb.quests"),
    TEXT("Dump all NarrativeBridge quest states."),
    FConsoleCommandDelegate::CreateLambda([]()
    {
        UNarrativeQuestSubsystem* Quests = GetQuests();
        if (!Quests)
        {
            PrintToScreenAndLog(TEXT("[NB] NarrativeQuestSubsystem not found. Is the game running?"), FColor::Red);
            return;
        }

        PrintToScreenAndLog(TEXT("════ NarrativeBridge Quests ════"), FColor::Yellow);

        const auto& QuestStates = Quests->GetQuestStates();
        if (QuestStates.Num() == 0)
        {
            PrintToScreenAndLog(TEXT("  (no quests started)"), FColor::White);
        }
        else
        {
            for (const auto& KV : QuestStates)
            {
                const FColor StateColor = [&]() {
                    switch (KV.Value.State) {
                    case EQuestStageState::Started:   return FColor::Green;
                    case EQuestStageState::Completed: return FColor::Cyan;
                    case EQuestStageState::Failed:    return FColor::Red;
                    case EQuestStageState::Abandoned: return FColor::Orange;
                    default:                          return FColor::White;
                    }
                }();
                PrintToScreenAndLog(FString::Printf(TEXT("  %s  →  %s  (stage %d)"),
                    *KV.Key.ToString(),
                    *QuestStateToString(KV.Value.State),
                    KV.Value.CurrentStage), StateColor);
            }
        }

        PrintToScreenAndLog(TEXT("════════════════════════════════"), FColor::Yellow);
    })
);

// ---------------------------------------------------------------------------
// nb.all — both state and quests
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
// nb.set b/i/s Key Value — set facts at runtime for testing
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Set(
    TEXT("nb.set"),
    TEXT("Set a NarrativeBridge fact at runtime.\n"
         "  nb.set b HasRing true    (bool)\n"
         "  nb.set i Score 5         (int)\n"
         "  nb.set s PlayerName Bob  (string)"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() < 3)
        {
            PrintToScreenAndLog(TEXT("[NB] Usage: nb.set b/i/s Key Value"), FColor::Red);
            return;
        }

        UNarrativeStateSubsystem* State = GetState();
        if (!State)
        {
            PrintToScreenAndLog(TEXT("[NB] NarrativeStateSubsystem not found."), FColor::Red);
            return;
        }

        const FString& Type  = Args[0];
        const FName    Key   = FName(*Args[1]);
        const FString& Value = Args[2];

        if (Type == TEXT("b") || Type == TEXT("bool"))
        {
            const bool bVal = Value.Equals(TEXT("true"), ESearchCase::IgnoreCase) || Value == TEXT("1");
            State->SetBool(Key, bVal);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] set bool %s = %s"), *Key.ToString(),
                bVal ? TEXT("true") : TEXT("false")), FColor::Green);
        }
        else if (Type == TEXT("i") || Type == TEXT("int"))
        {
            State->SetInt(Key, FCString::Atoi(*Value));
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] set int %s = %d"), *Key.ToString(),
                FCString::Atoi(*Value)), FColor::Green);
        }
        else if (Type == TEXT("s") || Type == TEXT("str") || Type == TEXT("string"))
        {
            State->SetStr(Key, Value);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] set string %s = \"%s\""),
                *Key.ToString(), *Value), FColor::Green);
        }
        else
        {
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Unknown type '%s'. Use b, i, or s."), *Type), FColor::Red);
        }
    })
);

// ---------------------------------------------------------------------------
// nb.quest start/complete/fail/reset QuestID
// ---------------------------------------------------------------------------
static FAutoConsoleCommand CMD_Quest(
    TEXT("nb.quest"),
    TEXT("Manually drive quest state at runtime for testing.\n"
         "  nb.quest start FindRing\n"
         "  nb.quest complete FindRing\n"
         "  nb.quest fail FindRing\n"
         "  nb.quest abandon FindRing"),
    FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
    {
        if (Args.Num() < 2)
        {
            PrintToScreenAndLog(TEXT("[NB] Usage: nb.quest start/complete/fail/abandon QuestID"), FColor::Red);
            return;
        }

        UNarrativeQuestSubsystem* Quests = GetQuests();
        if (!Quests)
        {
            PrintToScreenAndLog(TEXT("[NB] NarrativeQuestSubsystem not found."), FColor::Red);
            return;
        }

        const FString& Cmd     = Args[0];
        const FName    QuestId = FName(*Args[1]);

        if (Cmd == TEXT("start"))
        {
            Quests->StartQuest(QuestId);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Quest '%s' started."), *QuestId.ToString()), FColor::Green);
        }
        else if (Cmd == TEXT("complete"))
        {
            Quests->CompleteQuest(QuestId);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Quest '%s' completed."), *QuestId.ToString()), FColor::Cyan);
        }
        else if (Cmd == TEXT("fail"))
        {
            Quests->FailQuest(QuestId);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Quest '%s' failed."), *QuestId.ToString()), FColor::Red);
        }
        else if (Cmd == TEXT("abandon"))
        {
            Quests->AbandonQuest(QuestId);
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Quest '%s' abandoned."), *QuestId.ToString()), FColor::Orange);
        }
        else
        {
            PrintToScreenAndLog(FString::Printf(TEXT("[NB] Unknown command '%s'."), *Cmd), FColor::Red);
        }
    })
);
