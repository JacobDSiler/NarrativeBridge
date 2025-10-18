#include "QuestSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeStateSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "GameplayTagContainer.h"   // for FGameplayTag

void UQuestSubsystem::Initialize(FSubsystemCollectionBase& Coll)
{
    Super::Initialize(Coll);

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UNarrativeEventSubsystem* Bus = GI->GetSubsystem<UNarrativeEventSubsystem>())
        {
            // NOTE: signature now (FName, const FNB_EventPayload&)
            Bus->OnEvent.AddDynamic(this, &UQuestSubsystem::OnEvent);
        }
        if (UNarrativeStateSubsystem* State = GI->GetSubsystem<UNarrativeStateSubsystem>())
        {
            State->OnChanged.AddDynamic(this, &UQuestSubsystem::OnStateChanged);
        }
    }
}

void UQuestSubsystem::StartQuest(UQuestAsset* Q)
{
    if (!Q) return;

    ActiveQuests.Add(Q);
    ObjectiveIndex.FindOrAdd(Q->QuestId) = 0;

    if (UNarrativeStateSubsystem* S = GetGameInstance()->GetSubsystem<UNarrativeStateSubsystem>())
    {
        const FString TagStr = FString::Printf(TEXT("quest.%s.started"), *Q->QuestId.ToString());
        S->AddTag(FGameplayTag::RequestGameplayTag(*TagStr));
    }

    CheckAll();
}

// Updated to match delegate: (FName, const FNB_EventPayload&)
void UQuestSubsystem::OnEvent(FName /*Name*/, const FNB_EventPayload& /*Payload*/)
{
    CheckAll();
}

void UQuestSubsystem::OnStateChanged(FName /*Key*/)
{
    CheckAll();
}

bool UQuestSubsystem::ConditionsPass(const FNB_QuestObjective& Obj) const
{
    UNarrativeStateSubsystem* S = GetGameInstance()->GetSubsystem<UNarrativeStateSubsystem>();
    if (!S) return false;

    if (const FString* Req = Obj.Conditions.Find(TEXT("require")))
    {
        if (!S->EvaluateSimple(*Req)) return false;
    }
    return true;
}

void UQuestSubsystem::ApplyActions(const TMap<FName, FString>& Actions) const
{
    if (UNarrativeStateSubsystem* S = GetGameInstance()->GetSubsystem<UNarrativeStateSubsystem>())
    {
        if (const FString* Set = Actions.Find(TEXT("set")))
        {
            FString LHS, RHS;
            if (Set->Split(TEXT("="), &LHS, &RHS))
            {
                LHS.TrimStartAndEndInline();
                RHS.TrimStartAndEndInline();

                if (RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase) || RHS.Equals(TEXT("false"), ESearchCase::IgnoreCase))
                {
                    S->SetBool(*LHS, RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase));
                }
                else
                {
                    // int or fallback string
                    if (RHS.IsNumeric()) S->SetInt(*LHS, FCString::Atoi(*RHS));
                    else                 S->SetStr(*LHS, RHS);
                }
            }
        }

        if (const FString* AddTag = Actions.Find(TEXT("addtag")))
        {
            S->AddTag(FGameplayTag::RequestGameplayTag(**AddTag));
        }
    }

    if (const FString* Ev = Actions.Find(TEXT("event")))
    {
        FNB_EventPayload Payload; // add key/values to Payload.Data if you need
        GetGameInstance()->GetSubsystem<UNarrativeEventSubsystem>()->BroadcastEvent(FName(**Ev), Payload);
    }
}

void UQuestSubsystem::CheckAll()
{
    for (UQuestAsset* Q : ActiveQuests)
    {
        if (!Q) continue;

        int32* Idx = ObjectiveIndex.Find(Q->QuestId);
        if (!Idx || *Idx < 0 || *Idx >= Q->Objectives.Num()) continue;

        FNB_QuestObjective& Obj = Q->Objectives[*Idx];

        if (ConditionsPass(Obj))
        {
            ApplyActions(Obj.OnComplete);
            (*Idx)++;

            if (*Idx >= Q->Objectives.Num())
            {
                if (UNarrativeStateSubsystem* S = GetGameInstance()->GetSubsystem<UNarrativeStateSubsystem>())
                {
                    const FString TagStr = FString::Printf(TEXT("quest.%s.completed"), *Q->QuestId.ToString());
                    S->AddTag(FGameplayTag::RequestGameplayTag(*TagStr));
                }
            }
        }
    }
}
