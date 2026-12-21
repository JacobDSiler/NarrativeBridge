// Copyright Jacob Siler. All rights reserved.

#include "BarkComponent.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "TimerManager.h"

namespace
{
	/** Same string table convention the dialogue runner uses. */
	FText NB_ResolveBarkText(const FText& OriginalText, const FString& LocalizationKey)
	{
		if (LocalizationKey.IsEmpty())
		{
			return OriginalText;
		}
		const FText Result = FText::FromStringTable(FName("NarrativeBridge"), LocalizationKey);
		const FString AsString = Result.ToString();
		if (AsString.IsEmpty() || AsString.Contains(TEXT("<MISSING STRING TABLE ENTRY>")))
		{
			return OriginalText;
		}
		return Result;
	}

	bool NB_AnyRunnerActive(const AActor* Actor)
	{
		if (!Actor)
		{
			return false;
		}
		TArray<UDialogueRunnerComponent*> Runners;
		Actor->GetComponents<UDialogueRunnerComponent>(Runners);
		for (const UDialogueRunnerComponent* Runner : Runners)
		{
			if (Runner && Runner->IsConversationActive())
			{
				return true;
			}
		}
		return false;
	}
}

UBarkComponent::UBarkComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBarkComponent::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UNarrativeEventSubsystem* Events = GI->GetSubsystem<UNarrativeEventSubsystem>())
		{
			Events->OnEvent.AddDynamic(this, &UBarkComponent::HandleNarrativeEvent);
		}
	}

	if (bUseProximityTrigger)
	{
		World->GetTimerManager().SetTimer(ProximityTimer, this, &UBarkComponent::CheckProximity,
			FMath::Max(0.05f, ProximityCheckInterval), true);
	}
}

void UBarkComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ProximityTimer);
		StopActiveBarkAudio();
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UNarrativeEventSubsystem* Events = GI->GetSubsystem<UNarrativeEventSubsystem>())
			{
				Events->OnEvent.RemoveDynamic(this, &UBarkComponent::HandleNarrativeEvent);
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}

bool UBarkComponent::IsSuppressed() const
{
	if (!bSuppressDuringDialogue)
	{
		return false;
	}
	if (NB_AnyRunnerActive(GetOwner()))
	{
		return true;
	}
	if (const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (NB_AnyRunnerActive(PC) || NB_AnyRunnerActive(PC->GetPawn()))
		{
			return true;
		}
	}
	return false;
}

void UBarkComponent::ResetAllBarks()
{
	for (const UBarkSet* Set : BarkSets)
	{
		if (Set)
		{
			Set->ResetRuntimeState();
		}
	}
	NextProximityBarkTime = 0.0;
}

bool UBarkComponent::TryPlayBark(FText& OutText)
{
	TArray<const UBarkSet*> Sets;
	for (const UBarkSet* Set : BarkSets)
	{
		// Event-keyed sets only fire from their event, never from a general request.
		if (Set && Set->TriggerEventKey.IsNone())
		{
			Sets.Add(Set);
		}
	}
	return PlayFromSets(Sets, OutText);
}

bool UBarkComponent::TryPlayBarkFromSet(const UBarkSet* Set, FText& OutText)
{
	if (!Set)
	{
		return false;
	}
	TArray<const UBarkSet*> Sets;
	Sets.Add(Set);
	return PlayFromSets(Sets, OutText);
}

bool UBarkComponent::PlayFromSets(const TArray<const UBarkSet*>& Sets, FText& OutText)
{
	if (Sets.Num() == 0 || IsSuppressed())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const double Now = World->GetTimeSeconds();
	UGameInstance* GI = World->GetGameInstance();
	const UNarrativeStateSubsystem* State = GI ? GI->GetSubsystem<UNarrativeStateSubsystem>() : nullptr;

	struct FCandidate
	{
		const FNB_BarkEntry* Entry = nullptr;
	};
	TArray<FCandidate> Candidates;
	int32 BestPriority = MIN_int32;

	for (const UBarkSet* Set : Sets)
	{
		if (!Set)
		{
			continue;
		}
		// Every context tag on the set must be present in the narrative state.
		if (!Set->ContextTags.IsEmpty())
		{
			if (!State || !State->Tags.HasAll(Set->ContextTags))
			{
				continue;
			}
		}
		for (const FNB_BarkEntry& E : Set->Entries)
		{
			if (Now < E.NextAllowedTime)
			{
				continue;
			}
			if (E.MaxPlays > 0 && E.PlayCount >= E.MaxPlays)
			{
				continue;
			}
			if (const FString* Req = E.Tags.Find(FName("require")))
			{
				if (!Req->IsEmpty() && State && !State->EvaluateSimple(*Req))
				{
					continue;
				}
			}
			if (E.Priority > BestPriority)
			{
				BestPriority = E.Priority;
				Candidates.Reset();
			}
			if (E.Priority == BestPriority)
			{
				FCandidate C;
				C.Entry = &E;
				Candidates.Add(C);
			}
		}
	}

	if (Candidates.Num() == 0)
	{
		return false;
	}

	// Weighted pick among the highest-priority candidates.
	int32 TotalWeight = 0;
	for (const FCandidate& C : Candidates)
	{
		TotalWeight += FMath::Max(1, C.Entry->Weight);
	}
	int32 Ticket = FMath::RandRange(1, TotalWeight);
	const FNB_BarkEntry* Chosen = Candidates[0].Entry;
	for (const FCandidate& C : Candidates)
	{
		Ticket -= FMath::Max(1, C.Entry->Weight);
		if (Ticket <= 0)
		{
			Chosen = C.Entry;
			break;
		}
	}

	Chosen->NextAllowedTime = Now + Chosen->CooldownSeconds;
	Chosen->PlayCount++;

	OutText = NB_ResolveBarkText(Chosen->Text, Chosen->LocalizationKey);

	FNB_BarkPlayedInfo Info;
	Info.Text = OutText;
	Info.Sound = Chosen->Sound;
	Info.AudioDuration = Chosen->Sound ? Chosen->Sound->GetDuration() : 0.f;
	Info.Priority = Chosen->Priority;
	Info.BarkSource = GetOwner();

	if (bAutoPlaySound && Chosen->Sound && GetOwner())
	{
		USoundAttenuation* Attenuation = BarkAttenuation;
		if (bOverrideAttenuation)
		{
			// SpawnSoundAtLocation takes an asset, so wrap the inline settings in a transient one.
			USoundAttenuation* Temp = NewObject<USoundAttenuation>(this);
			Temp->Attenuation = AttenuationOverrides;
			Attenuation = Temp;
		}
		StopActiveBarkAudio();
		ActiveBarkAudio = UGameplayStatics::SpawnSoundAtLocation(this, Chosen->Sound,
			GetOwner()->GetActorLocation(), FRotator::ZeroRotator, 1.f, 1.f, 0.f, Attenuation);
	}

	OnBarkPlayed.Broadcast(Info);
	return true;
}

void UBarkComponent::StopActiveBarkAudio()
{
	if (ActiveBarkAudio && ActiveBarkAudio->IsPlaying())
	{
		ActiveBarkAudio->Stop();
	}
	ActiveBarkAudio = nullptr;
}

void UBarkComponent::HandleNarrativeEvent(FName Name, const FNB_EventPayload& /*Payload*/)
{
	if (Name.IsNone())
	{
		return;
	}
	for (const UBarkSet* Set : BarkSets)
	{
		if (Set && Set->TriggerEventKey == Name)
		{
			FText Unused;
			if (TryPlayBarkFromSet(Set, Unused))
			{
				return;
			}
		}
	}
}

void UBarkComponent::CheckProximity()
{
	UWorld* World = GetWorld();
	const AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}
	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		bPlayerWasInRange = false;
		return;
	}

	const bool bInRange =
		FVector::DistSquared(PlayerPawn->GetActorLocation(), Owner->GetActorLocation())
		<= FMath::Square(ProximityRadius);

	const double Now = World->GetTimeSeconds();
	// Fire when the player arrives, and again after the cooldown if they linger.
	if (bInRange && (!bPlayerWasInRange || Now >= NextProximityBarkTime) && Now >= NextProximityBarkTime)
	{
		FText Unused;
		if (TryPlayBark(Unused))
		{
			NextProximityBarkTime = Now + ProximityCooldown;
		}
	}
	bPlayerWasInRange = bInRange;
}
