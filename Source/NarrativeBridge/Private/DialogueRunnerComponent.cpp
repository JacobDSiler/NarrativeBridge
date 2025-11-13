#include "DialogueRunnerComponent.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeStateStore.h"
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

	const int32 NumLines = Current->Lines.Num();

	// ------------------------------------------------------------------
	// 1. Still have lines left to display
	// ------------------------------------------------------------------
	if (LineCursor < NumLines)
	{
		const FNB_DialogueLine& Line = Current->Lines[LineCursor++];

		// If this is the *last* line AND there are choices, display both line + choices together
		if (LineCursor == NumLines && Current->Choices.Num() > 0)
		{
			OnLine.Broadcast(Line);
			OnLineNative.Broadcast(Line);

			// Emit choices right after the line instead of waiting for another Advance()
			OnChoices.Broadcast(Current->Choices);
			OnChoicesNative.Broadcast(Current->Choices);
			return;
		}

		// Normal single line
		OnLine.Broadcast(Line);
		OnLineNative.Broadcast(Line);
		return;
	}

	// ------------------------------------------------------------------
	// 2. No more lines left – now handle choices or finish
	// ------------------------------------------------------------------
	if (Current->Choices.Num() > 0)
	{
		// Only emit choices if we haven't already
		OnChoices.Broadcast(Current->Choices);
		OnChoicesNative.Broadcast(Current->Choices);
		return;
	}

	// ------------------------------------------------------------------
	// 3. No lines, no choices -> end conversation
	// ------------------------------------------------------------------
	Current = nullptr;
	OnConversationFinished.Broadcast(this);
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
	{
		UNarrativeStateStore* Store = UNarrativeStateStore::Get(GetWorld());
		return Store ? Store->Evaluate(*Req) : true;
	}
	return true;
}

void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName,FString>& Tags) const
{
	UNarrativeStateStore* Store = UNarrativeStateStore::Get(GetWorld());
	if (!Store) return;

	if (const FString* Set = Tags.Find("set"))
	{
		FString LHS,RHS;
		if (Set->Split(TEXT("="),&LHS,&RHS))
		{
			LHS.TrimStartAndEndInline(); RHS.TrimStartAndEndInline();
			if      (RHS.Equals("true",ESearchCase::IgnoreCase))  Store->SetBool(*LHS,true);
			else if (RHS.Equals("false",ESearchCase::IgnoreCase)) Store->SetBool(*LHS,false);
			else if (RHS.IsNumeric())                             Store->SetInt(*LHS,FCString::Atoi(*RHS));
			else                                                  Store->SetStr(*LHS,RHS);
		}
	}

	// Forward other tags as before
	for (const auto& KVP : Tags)
		OnTagNative.Broadcast(KVP.Key, KVP.Value);
}

void UDialogueRunnerComponent::ApplyTags(const TMap<FName,FString>& Tags)
{
	ApplySetOrEvent(Tags);
}