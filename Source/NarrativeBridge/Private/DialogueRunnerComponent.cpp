#include "DialogueRunnerComponent.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "Kismet/GameplayStatics.h"

// Helper accessors
static UNarrativeStateSubsystem* NB_GetState(const UObject* WorldCtx)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldCtx))
		return GI->GetSubsystem<UNarrativeStateSubsystem>();
	return nullptr;
}
static UNarrativeEventSubsystem* NB_GetBus(const UObject* WorldCtx)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldCtx))
		return GI->GetSubsystem<UNarrativeEventSubsystem>();
	return nullptr;
}

// -----------------------------------------------------------------------------
// StartConversation
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::StartConversation(FName PageId)
{
	if (!Conversation)
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueRunner: No Conversation set on %s"), *GetNameSafe(this));
		OnConversationFinished.Broadcast(this);
		return;
	}

	OnConversationStarted.Broadcast(this);

	const FName StartId = PageId.IsNone() ? Conversation->StartPageId : PageId;
	Current = Conversation->FindPage(StartId);
	LineCursor = 0;

	if (!Current)
	{
		UE_LOG(LogTemp, Warning, TEXT("DialogueRunner: Could not find start page '%s' in %s"),
			   *StartId.ToString(), *GetNameSafe(Conversation));
		OnConversationFinished.Broadcast(this);
		return;
	}

	ApplyTags(Current->Tags);
	Advance();
}

// -----------------------------------------------------------------------------
// Advance
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::Advance()
{
	if (!Current)
	{
		OnConversationFinished.Broadcast(this);
		return;
	}

	if (LineCursor < Current->Lines.Num())
	{
		const FNB_DialogueLine& Line = Current->Lines[LineCursor++];
		OnLine.Broadcast(Line);        // Blueprint
		OnLineNative.Broadcast(Line);  // Slate/native
		return;
	}

	if (Current->Choices.Num() > 0)
	{
		OnChoices.Broadcast(Current->Choices);
		OnChoicesNative.Broadcast(Current->Choices);
	}
	else
	{
		Current = nullptr;
		OnConversationFinished.Broadcast(this);
	}
}

// -----------------------------------------------------------------------------
// Choose
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::Choose(int32 Index)
{
	if (!Current || Current->Choices.Num() == 0)
		return;

	if (!Current->Choices.IsValidIndex(Index))
		return;

	const FNB_DialogueChoice& Choice = Current->Choices[Index];
	ApplySetOrEvent(Choice.Tags);

	if (const FString* Goto = Choice.Tags.Find("goto"))
	{
		Current = Conversation->FindPage(FName(**Goto));
		LineCursor = 0;
		if (Current)
		{
			ApplyTags(Current->Tags);
			Advance();
		}
	}
	else
	{
		Current = nullptr;
		OnConversationFinished.Broadcast(this);
	}
}

// -----------------------------------------------------------------------------
// Eval helpers
// -----------------------------------------------------------------------------
bool UDialogueRunnerComponent::PassesRequire(const TMap<FName,FString>& Tags) const
{
	if (const FString* Req = Tags.Find("require"))
		if (const auto* S = NB_GetState(this))
			return S->EvaluateSimple(*Req);
	return true;
}

void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName,FString>& Tags) const
{
	if (auto* S = NB_GetState(this))
	{
		if (const FString* Set = Tags.Find("set"))
		{
			FString LHS, RHS;
			if (Set->Split(TEXT("="), &LHS, &RHS))
			{
				LHS.TrimStartAndEndInline(); RHS.TrimStartAndEndInline();
				if (LHS.Contains(TEXT("+=")))
				{
					FString Key = LHS.Replace(TEXT("+="), TEXT(""));
					const int32 Cur = S->GetInt(*Key);
					S->SetInt(*Key, Cur + FCString::Atoi(*RHS));
				}
				else if (RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase) ||
						 RHS.Equals(TEXT("false"), ESearchCase::IgnoreCase))
				{
					S->SetBool(*LHS, RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase));
				}
				else if (RHS.IsNumeric())
				{
					S->SetInt(*LHS, FCString::Atoi(*RHS));
				}
				else
				{
					S->SetStr(*LHS, RHS);
				}
			}
		}
	}

	if (const FString* Ev = Tags.Find("event"))
	{
		if (auto* Bus = NB_GetBus(this))
		{
			FNB_EventPayload Payload;
			Bus->BroadcastEvent(FName(**Ev), Payload);
		}
	}

	for (const auto& KVP : Tags)
	{
		OnTag.Broadcast(KVP.Key, KVP.Value);
		OnTagNative.Broadcast(KVP.Key, KVP.Value);
	}
}

void UDialogueRunnerComponent::ApplyTags(const TMap<FName,FString>& Tags)
{
	ApplySetOrEvent(Tags);
}