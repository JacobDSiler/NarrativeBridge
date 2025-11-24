#include "DialogueRunnerComponent.h"

#include "DialoguePlayerController.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeStateStore.h"
#include "NarrativeQuestSubsystem.h"
#include "SDialogueMenu.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SWeakWidget.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Toolkits/AssetEditorManager.h"
#endif


// --- global static definition ----------------------------------------------
TSharedPtr<SDialogueMenu> UDialogueRunnerComponent::SharedDialogueMenu = nullptr;
// ---------------------------------------------------------------------------

#if WITH_EDITOR
void UConversationMock::PreviewConversation()
{
    if (GEditor)
    {
        if (UAssetEditorSubsystem* AssetEditorSubsystem = 
            GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
        {
            AssetEditorSubsystem->OpenEditorForAsset(this);
            return;
        }
    }

    // Fallback
    FAssetEditorManager::Get().OpenEditorForAsset(this);
}
#endif



void UDialogueRunnerComponent::OnRegister()
{
        Super::OnRegister();

	// -------------------------------------------------------------------------
	// 1️⃣  Ensure we have some dialogue data so StartConversation never fails
	// -------------------------------------------------------------------------
	if (!Conversation)
	{
		UConversationMock* Temp = NewObject<UConversationMock>(this);
		FNB_DialoguePage P;
		P.PageId   = "Start";
		FNB_DialogueLine L;
		L.Speaker  = "System";
		L.Text     = FText::FromString(TEXT("No conversation asset assigned."));
		P.Lines.Add(L);
		Temp->StartPageId = "Start";
		Temp->Pages.Add(P);
		Conversation = Temp;
	}

	// -------------------------------------------------------------------------
	// 2️⃣  Spawn or re‑spawn the global Slate menu (PIE‑safe)
	// -------------------------------------------------------------------------
	if ((!SharedDialogueMenu.IsValid() ||
		 !GEngine || !GEngine->GameViewport ||
		 !SharedDialogueMenu->GetParentWidget().IsValid()) &&
		GEngine && GEngine->GameViewport)
	{
		TWeakObjectPtr<UDialogueStyle> DefaultStyle = nullptr;
		SAssignNew(SharedDialogueMenu, SDialogueMenu).Style(DefaultStyle);

		GEngine->GameViewport->AddViewportWidgetContent(
			SNew(SWeakWidget).PossiblyNullContent(SharedDialogueMenu.ToSharedRef()));

		SharedDialogueMenu->SetMenuVisible(false);
		UE_LOG(LogTemp, Log, TEXT("DialogueRunner: created / refreshed global SDialogueMenu"));
	}
	else if (SharedDialogueMenu.IsValid() && !SharedDialogueMenu->GetParentWidget().IsValid())
	{
		GEngine->GameViewport->AddViewportWidgetContent(
			SNew(SWeakWidget).PossiblyNullContent(SharedDialogueMenu.ToSharedRef()));
	}

	ActiveDialogueMenu = SharedDialogueMenu;

	// -------------------------------------------------------------------------
	// 3️⃣  Optionally hook player controller for UI manager notifications
	// -------------------------------------------------------------------------
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (ADialoguePlayerController* MPC = Cast<ADialoguePlayerController>(PC))
		{
			OnConversationStarted.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueStarted);
			OnConversationFinished.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueFinished);
		}
	}

	// -------------------------------------------------------------------------
	// 4️⃣  Bind our own native start / finish handlers (AddUObject, not AddDynamic)
	// -------------------------------------------------------------------------
	OnConversationStarted.AddDynamic(this, &UDialogueRunnerComponent::HandleConversationStarted);
	OnConversationFinished.AddDynamic(this, &UDialogueRunnerComponent::HandleConversationFinished);

	// -------------------------------------------------------------------------
	// 5️⃣  Auto‑start if requested
	// -------------------------------------------------------------------------
	if (bAutoStartOnBeginPlay)
	{
		GetWorld()->GetTimerManager().SetTimerForNextTick([this]()
		{
			StartConversation(NAME_None);
		});
	}
}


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
	OnConversationFinished.Clear();
	bConversationActive = false;
	Current = nullptr;
	LineCursor = 0;

	if (!Conversation)
	{
		OnConversationFinished.Broadcast(this);
		OnConversationFinishedNative.Broadcast(this);
		return;
	}

	if (SharedDialogueMenu.IsValid())
	{
		SharedDialogueMenu->BindToRunner(this);
		SharedDialogueMenu->SetMenuVisible(true);
	}

	bConversationActive = true;
	OnConversationStarted.Broadcast(this);
	OnConversationFinished.AddDynamic(this, &UDialogueRunnerComponent::HandleConversationFinished);

	const FName StartId = PageId.IsNone() ? Conversation->StartPageId : PageId;
	Current = Conversation->FindPage(StartId);
	if (!Current)
	{
		HandleConversationFinished(this);
		return;
	}

	ApplyTags(Current->Tags);
	
	bool bLockPlayerInput = !Current->Tags.Contains("AllowInput");
	if (bLockPlayerInput)
	{
		HandleConversationStarted(this);   // take control away
	}
	
	Advance();
}

// -----------------------------------------------------------------------------
// Handle Conversation Finished
// -----------------------------------------------------------------------------

// --- When conversation starts ------------------------------------------------
void UDialogueRunnerComponent::HandleConversationStarted(UDialogueRunnerComponent* Runner)
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeUIOnly());

		if (APawn* Pawn = PC->GetPawn())
			Pawn->DisableInput(PC);
	}
}

// -----------------------------------------------------------------------------
// Handle Conversation Finished
// -----------------------------------------------------------------------------
// --- When conversation ends --------------------------------------------------
void UDialogueRunnerComponent::HandleConversationFinished(UDialogueRunnerComponent* /*Runner*/)
{
	bConversationActive = false;
	Current = nullptr;
	LineCursor = 0;

	if (SharedDialogueMenu.IsValid())
		SharedDialogueMenu->Clear();     // <—— hide & clear text

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
		if (APawn* Pawn = PC->GetPawn())
			Pawn->EnableInput(PC);
	}

	UE_LOG(LogTemp, Log, TEXT("DialogueRunner: conversation finished and UI cleared"));
}

// -----------------------------------------------------------------------------
// Advance
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::Advance()
{
	if (!Current)
	{
		if (bConversationActive)
		{
			bConversationActive = false;
			OnConversationFinished.Broadcast(this);
			OnConversationFinishedNative.Broadcast(this);
		}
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
	OnConversationFinishedNative.Broadcast(this);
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
		OnConversationFinishedNative.Broadcast(this);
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

// -----------------------------------------------------------------------------
// ApplySetOrEvent  —  applies "set"/"require"/"goto"/quest tags
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName, FString>& Tags) const
{
	// 1️⃣  Apply state variables via NarrativeStateStore as before
	UNarrativeStateStore* Store = UNarrativeStateStore::Get(GetWorld());
	if (!Store)
		return;

	if (const FString* Set = Tags.Find("set"))
	{
		FString LHS, RHS;
		if (Set->Split(TEXT("="), &LHS, &RHS))
		{
			LHS.TrimStartAndEndInline();
			RHS.TrimStartAndEndInline();

			if      (RHS.Equals("true",  ESearchCase::IgnoreCase))  Store->SetBool(*LHS, true);
			else if (RHS.Equals("false", ESearchCase::IgnoreCase))  Store->SetBool(*LHS, false);
			else if (RHS.IsNumeric())                               Store->SetInt (*LHS, FCString::Atoi(*RHS));
			else                                                    Store->SetStr (*LHS, RHS);
		}
	}

	// 2️⃣  Quest integration ----------------------------------------------------
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
		{
			for (const auto& KVP : Tags)
			{
				const FName& Key = KVP.Key;
				const FString& Value = KVP.Value;
				const FName QuestName(*Value);

				if (Key == "QuestStart")
					Quests->StartQuest(QuestName);
				else if (Key == "QuestComplete")
					Quests->CompleteQuest(QuestName);
				else if (Key == "QuestFail")
					Quests->FailQuest(QuestName);
				else if (Key == "QuestAbandon")
					Quests->AbandonQuest(QuestName);
			}
		}
	}

	// 3️⃣  Forward other tags to OnTag delegates as events for UI/gameplay
	for (const auto& KVP : Tags)
	{
		OnTagNative.Broadcast(KVP.Key, KVP.Value);
	}
}

void UDialogueRunnerComponent::ApplyTags(const TMap<FName,FString>& Tags)
{
	ApplySetOrEvent(Tags);
}

void UDialogueRunnerComponent::BeginDestroy()
{
	Super::BeginDestroy();
	OnLineNative.Clear();
	OnChoicesNative.Clear();
	OnTagNative.Clear();
}

void UDialogueRunnerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// Remove and reset the static Slate widget so it will respawn cleanly next PIE session
	if (SharedDialogueMenu.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(SharedDialogueMenu.ToSharedRef());
		}
		SharedDialogueMenu.Reset();
	}

	Current = nullptr;
	LineCursor = 0;
	bConversationActive = false;
	OnConversationFinished.Clear();
}