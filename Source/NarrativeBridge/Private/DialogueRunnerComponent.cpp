#include "DialogueRunnerComponent.h"
#include "ConversationMock.h"
#include "DialogueDebugHelpers.h"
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


// --- global static definition ----------------------------------------------
TSharedPtr<SDialogueMenu> UDialogueRunnerComponent::SharedDialogueMenu = nullptr;
// ---------------------------------------------------------------------------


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
	//OnConversationFinished.Clear();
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
    // ------------------------------------------------------------------
    // 0. Validate current page / state
    // ------------------------------------------------------------------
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
    // 1️⃣  Display next eligible line
    // ------------------------------------------------------------------
	while (LineCursor < NumLines)
	{
		const FNB_DialogueLine& Line = Current->Lines[LineCursor++];

		if (!PassesRequire(Line.Tags))
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[DialogueRunner] Skipping line %d (require failed)."),
				LineCursor - 1);
			continue;
		}

		// 1️⃣ Apply tags (quest start / set vars)
		ApplySetOrEvent(Line.Tags);

		// 2️⃣ Debug line itself
		UDialogueDebugHelpers::PrintDialogueLine(Line, /*Speaker*/true, /*Text*/true, /*Tags*/true);

		// 3️⃣ Debug current store + quest state (optional but super nice)
		UDialogueDebugHelpers::PrintNarrativeStore(this, /*bPrintAll*/true, /*bPrintKey*/false, NAME_None);
		UDialogueDebugHelpers::PrintQuestDebug(this, /*bPrintAll*/true, /*bPrintQuest*/false, NAME_None);

		// 4️⃣ Broadcast the line
		OnLine.Broadcast(Line);
		OnLineNative.Broadcast(Line);
		

        // If it's the last line and we have choices → show them immediately
        const bool bIsLastLine = (LineCursor >= NumLines);
        if (bIsLastLine && Current->Choices.Num() > 0)
        {
            TArray<FNB_DialogueChoice> VisibleChoices;

            for (const FNB_DialogueChoice& Choice : Current->Choices)
            {
                if (PassesRequire(Choice.Tags))
                {
                    VisibleChoices.Add(Choice);
                }
                else
                {
                    UE_LOG(LogTemp, Warning,
                        TEXT("[DialogueRunner] Skipping choice (require failed)."));
                }
            }

            if (VisibleChoices.Num() > 0)
            {
                OnChoices.Broadcast(VisibleChoices);
                OnChoicesNative.Broadcast(VisibleChoices);
            }
            else
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("[DialogueRunner] No visible choices: finishing page."));
                Current = nullptr;
                bConversationActive = false;
                OnConversationFinished.Broadcast(this);
                OnConversationFinishedNative.Broadcast(this);
            }
            return;
        }

        // Stop here and wait for user clicking "Next"
        return;
    }

    // ------------------------------------------------------------------
    // 2️⃣  After all lines shown, handle choices  (second pass)
    // ------------------------------------------------------------------
    if (Current->Choices.Num() > 0)
    {
        TArray<FNB_DialogueChoice> VisibleChoices;

        for (const FNB_DialogueChoice& Choice : Current->Choices)
        {
            if (PassesRequire(Choice.Tags))
                VisibleChoices.Add(Choice);
            else
                UE_LOG(LogTemp, Warning,
                    TEXT("[DialogueRunner] Skipping choice (require failed)."));
        }

        if (VisibleChoices.Num() > 0)
        {
            OnChoices.Broadcast(VisibleChoices);
            OnChoicesNative.Broadcast(VisibleChoices);
            return;
        }
        else
        {
            UE_LOG(LogTemp, Verbose,
                TEXT("[DialogueRunner] No visible choices on page: finishing conversation."));
            Current = nullptr;
            bConversationActive = false;
            OnConversationFinished.Broadcast(this);
            OnConversationFinishedNative.Broadcast(this);
            return;
        }
    }

    // ------------------------------------------------------------------
    // 3️⃣  No lines or choices remain – finish conversation
    // ------------------------------------------------------------------
    UE_LOG(LogTemp, Warning,
        TEXT("[DialogueRunner] Page complete – ending conversation."));

    Current = nullptr;
    bConversationActive = false;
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
// ApplySetOrEvent  —  applies "set"/"quest"/"goto"/custom tag events
// -----------------------------------------------------------------------------
void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName,FString>& Tags) const
{
	UNarrativeStateStore* Store = UNarrativeStateStore::Get(GetWorld());
	if (!Store)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ApplySetOrEvent] No NarrativeStateStore."));
		return;
	}

	// --- 1️⃣ "set" assignments: set HasRing=true/false, simple ints/strings ----------
	if (const FString* Set = Tags.Find("set"))
	{
		FString LHS, RHS;
		if (Set->Split(TEXT("="), &LHS, &RHS))
		{
			LHS.TrimStartAndEndInline();
			RHS.TrimStartAndEndInline();

			if      (RHS.Equals("true",  ESearchCase::IgnoreCase))
			{
				Store->SetBool(*LHS, true);
				UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] SetBool %s=true"), *LHS);
			}
			else if (RHS.Equals("false", ESearchCase::IgnoreCase))
			{
				Store->SetBool(*LHS, false);
				UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] SetBool %s=false"), *LHS);
			}
			else if (RHS.IsNumeric())
			{
				Store->SetInt(*LHS, FCString::Atoi(*RHS));
				UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] SetInt %s=%s"), *LHS, *RHS);
			}
			else
			{
				Store->SetStr(*LHS, RHS);
				UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] SetStr %s=\"%s\""), *LHS, *RHS);
			}
		}
	}

	// --- 2️⃣ Quest subsystem integration -----------------------------------
	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
		{
			for (const auto& KVP : Tags)
			{
				const FName& Key = KVP.Key;
				const FString& Value = KVP.Value;
				const FName QuestID(*Value);

				// Helper to mirror quest state into the store as "QuestState_<QuestID>"
				auto SetQuestStateVar = [&](const FString& StateString)
				{
					const FString VarName = FString::Printf(TEXT("QuestState_%s"), *QuestID.ToString());
					Store->SetStr(*VarName, StateString);
					UE_LOG(LogTemp, Log,
						TEXT("[ApplySetOrEvent] SetStr %s=\"%s\""), *VarName, *StateString);
				};

				if (Key == "QuestStart")
				{
					Quests->StartQuest(QuestID);
					SetQuestStateVar(TEXT("Started"));
					UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] QuestStart -> %s"), *QuestID.ToString());
				}
				else if (Key == "QuestComplete")
				{
					Quests->CompleteQuest(QuestID);
					SetQuestStateVar(TEXT("Completed"));
					UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] QuestComplete -> %s"), *QuestID.ToString());
				}
				else if (Key == "QuestFail")
				{
					Quests->FailQuest(QuestID);
					SetQuestStateVar(TEXT("Failed"));
					UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] QuestFail -> %s"), *QuestID.ToString());
				}
				else if (Key == "QuestAbandon")
				{
					Quests->AbandonQuest(QuestID);
					SetQuestStateVar(TEXT("Abandoned"));
					UE_LOG(LogTemp, Log, TEXT("[ApplySetOrEvent] QuestAbandon -> %s"), *QuestID.ToString());
				}
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[ApplySetOrEvent] No NarrativeQuestSubsystem on GameInstance."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ApplySetOrEvent] No GameInstance for quest tags."));
	}

	// --- 3️⃣ Forward all tags as events for UI/gameplay (if you want) -------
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

void UDialogueRunnerComponent::DebugCurrentPage() const
{
    UE_LOG(LogTemp, Log, TEXT("===== Dialogue Debug: Current Page ====="));

    if (!Current)
    {
        UE_LOG(LogTemp, Log, TEXT("No current page (Current == nullptr)."));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("PageId: %s"), *Current->PageId.ToString());

    // --- Lines ---------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Lines:"));
    for (int32 i = 0; i < Current->Lines.Num(); ++i)
    {
        const FNB_DialogueLine& Line = Current->Lines[i];

        const FString* RequireExpr = Line.Tags.Find("require");
        bool bPasses = true;
        if (RequireExpr)
        {
            bPasses = PassesRequire(Line.Tags);
        }

        FString TagSummary;
        for (const auto& KVP : Line.Tags)
        {
            TagSummary += FString::Printf(TEXT("%s=%s "),
                *KVP.Key.ToString(), *KVP.Value);
        }

        UE_LOG(LogTemp, Log,
            TEXT("  [Line %d] Speaker=%s  Text=\"%s\"  Require=\"%s\"  -> %s  Tags={%s}"),
            i,
            *Line.Speaker.ToString(),
            *Line.Text.ToString(),
            RequireExpr ? **RequireExpr : TEXT("<none>"),
            bPasses ? TEXT("VISIBLE") : TEXT("HIDDEN"),
            *TagSummary);
    }

    // --- Choices -------------------------------------------------------
    UE_LOG(LogTemp, Log, TEXT("Choices:"));
    for (int32 i = 0; i < Current->Choices.Num(); ++i)
    {
        const FNB_DialogueChoice& Choice = Current->Choices[i];

        const FString* RequireExpr = Choice.Tags.Find("require");
        bool bPasses = true;
        if (RequireExpr)
        {
            bPasses = PassesRequire(Choice.Tags);
        }

        FString TagSummary;
        for (const auto& KVP : Choice.Tags)
        {
            TagSummary += FString::Printf(TEXT("%s=%s "),
                *KVP.Key.ToString(), *KVP.Value);
        }

        UE_LOG(LogTemp, Log,
            TEXT("  [Choice %d] Text=\"%s\"  Require=\"%s\"  -> %s  Tags={%s}"),
            i,
            *Choice.Text.ToString(),
            RequireExpr ? **RequireExpr : TEXT("<none>"),
            bPasses ? TEXT("VISIBLE") : TEXT("HIDDEN"),
            *TagSummary);
    }

    UE_LOG(LogTemp, Log, TEXT("===== End Dialogue Debug ====="));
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