#include "NarrativeReplicator.h"

#include "NarrativeStateSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

ANarrativeReplicator::ANarrativeReplicator()
{
    bReplicates = true;
    SetReplicateMovement(false);
}

void ANarrativeReplicator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ANarrativeReplicator, ReplicatedTags);
    DOREPLIFETIME(ANarrativeReplicator, RepInts);
    DOREPLIFETIME(ANarrativeReplicator, RepBools);
}

UNarrativeStateSubsystem* ANarrativeReplicator::GetState() const
{
    if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
        return GI->GetSubsystem<UNarrativeStateSubsystem>();
    return nullptr;
}

void ANarrativeReplicator::PullFromSubsystem()
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        // Copy snapshots from authoritative subsystem to replicated members
        ReplicatedTags = S->Tags;

        RepInts.Reset();
        RepInts.Reserve(S->Facts.Ints.Num());
        for (const auto& KV : S->Facts.Ints)
        {
            FNB_NameIntPair P; P.Key = KV.Key; P.Value = KV.Value;
            RepInts.Add(P);
        }

        RepBools.Reset();
        RepBools.Reserve(S->Facts.Bools.Num());
        for (const auto& KV : S->Facts.Bools)
        {
            FNB_NameBoolPair P; P.Key = KV.Key; P.bValue = KV.Value;
            RepBools.Add(P);
        }
    }
}

void ANarrativeReplicator::PushToSubsystem()
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        // Mirror replicated state back into local subsystem (client convenience)
        S->Tags = ReplicatedTags;

        S->Facts.Ints.Empty();
        for (const FNB_NameIntPair& P : RepInts)
        {
            S->Facts.Ints.Add(P.Key, P.Value);
        }

        S->Facts.Bools.Empty();
        for (const FNB_NameBoolPair& P : RepBools)
        {
            S->Facts.Bools.Add(P.Key, P.bValue);
        }
    }
}

void ANarrativeReplicator::OnRep_State()
{
    PushToSubsystem();
}

void ANarrativeReplicator::ServerSetBool_Implementation(FName Key, bool Value)
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        S->SetBool(Key, Value);
        PullFromSubsystem(); // refresh replicated mirrors
    }
}

void ANarrativeReplicator::ServerSetInt_Implementation(FName Key, int32 Value)
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        S->SetInt(Key, Value);
        PullFromSubsystem();
    }
}

void ANarrativeReplicator::ServerAddTag_Implementation(FGameplayTag Tag)
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        S->AddTag(Tag);
        PullFromSubsystem();
    }
}

void ANarrativeReplicator::ServerRemoveTag_Implementation(FGameplayTag Tag)
{
    if (UNarrativeStateSubsystem* S = GetState())
    {
        S->RemoveTag(Tag);
        PullFromSubsystem();
    }
}
