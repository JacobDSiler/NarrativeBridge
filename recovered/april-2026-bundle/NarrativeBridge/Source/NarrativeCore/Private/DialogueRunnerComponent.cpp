#include "DialogueRunnerComponent.h"

#include "DialoguePlayerController.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "SDialogueMenu.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameInstance.h"
#include "Widgets/SWeakWidget.h"
#include "Framework/Application/SlateApplication.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#endif

// ---------------------------------------------------------------------------
// Static member definition — kept for PIE cleanup but no longer used as the
// active widget. Each runner now owns its own per-LocalPlayer widget.
// ---------------------------------------------------------------------------
TSharedPtr<SDialogueMenu> UDialogueRunnerComponent::SharedDialogueMenu = nullptr;


// ===========================================================================
// Helpers — subsystem accessors
// ===========================================================================
static UNarrativeStateSubsystem* NB_GetState(const UObject* Ctx)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(Ctx))
		return GI->GetSubsystem<UNarrativeStateSubsystem>();
	return nullptr;
}

static UNarrativeEventSubsystem* NB_GetBus(const UObject* Ctx)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(Ctx))
		return GI->GetSubsystem<UNarrativeEventSubsystem>();
	return nullptr;
}

static UNarrativeQuestSubsystem* NB_GetQuests(const UObject* Ctx)
{
	if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(Ctx))
		return GI->GetSubsystem<UNarrativeQuestSubsystem>();
	return nullptr;
}

/**
 * Find the APlayerController that owns this component.
 * Handles three topologies:
 *   1. Runner is on the PlayerController itself
 *   2. Runner is on a Pawn possessed by a PlayerController
 *   3. Runner is on any other actor — fall back to local player 0
 *      (single-player only; multiplayer actors should use topology 1 or 2)
 */
static APlayerController* NB_GetOwningPC(const UActorComponent* Component)
{
	if (!Component) return nullptr;

	AActor* Owner = Component->GetOwner();
	if (!Owner) return nullptr;

	// Case 1: owner IS a PlayerController
	if (APlayerController* PC = Cast<APlayerController>(Owner))
		return PC;

	// Case 2: owner is a Pawn — get its controller
	if (APawn* Pawn = Cast<APawn>(Owner))
		return Cast<APlayerController>(Pawn->GetController());

	// Case 3: fallback — only correct in single-player
	return UGameplayStatics::GetPlayerController(Component, 0);
}

/**
 * Get the UGameViewportClient that belongs to a specific PlayerController.
 * In split-screen / multi-window PIE each LocalPlayer has its own viewport.
 * Using GEngine->GameViewport always returns the first/server viewport.
 */
static UGameViewportClient* NB_GetViewport(const APlayerController* PC)
{
	if (!PC) return nullptr;

	if (const ULocalPlayer* LP = PC->GetLocalPlayer())
		return LP->ViewportClient;

	// Fallback for listen servers / dedicated servers (no local player)
	return GEngine ? GEngine->GameViewport : nullptr;
}


// ===========================================================================
// UConversationMock
// ===========================================================================
void UConversationMock::PreviewConversation()
{
#if WITH_EDITOR
	if (GEditor)
	{
		if (UAssetEditorSubsystem* Sub = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
			Sub->OpenEditorForAsset(this);
	}
#else
	UE_LOG(LogTemp, Warning, TEXT("PreviewConversation is editor-only."));
#endif
}


// ===========================================================================
// OnRegister
// ===========================================================================
void UDialogueRunnerComponent::OnRegister()
{
	Super::OnRegister();

	// Fallback conversation so StartConversation never crashes
	if (!Conversation)
	{
		UConversationMock* Temp = NewObject<UConversationMock>(this);
		FNB_DialoguePage P;
		P.PageId  = "Start";
		FNB_DialogueLine L;
		L.Speaker = "System";
		L.Text    = FText::FromString(TEXT("No conversation asset assigned."));
		P.Lines.Add(L);
		Temp->StartPageId = "Start";
		Temp->Pages.Add(P);
		Conversation = Temp;
	}

	// Optionally hook ADialoguePlayerController
	if (APlayerController* PC = NB_GetOwningPC(this))
	{
		if (ADialoguePlayerController* DPC = Cast<ADialoguePlayerController>(PC))
		{
			OnConversationStarted.AddDynamic(DPC,  &ADialoguePlayerController::HandleDialogueStarted);
			OnConversationFinished.AddDynamic(DPC, &ADialoguePlayerController::HandleDialogueFinished);
		}
	}

	OnConversationStarted.AddDynamic(this,  &UDialogueRunnerComponent::HandleConversationStarted);
	OnConversationFinished.AddDynamic(this, &UDialogueRunnerComponent::HandleConversationFinished);

	if (bAutoStartOnBeginPlay)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick([this]()
			{
				StartConversation(NAME_None);
			});
		}
	}
}


// ===========================================================================
// EnsureDialogueWidget
// Creates or reuses the per-runner Slate widget and attaches it to the
// correct local player's viewport — not the global GEngine->GameViewport.
// ===========================================================================
void UDialogueRunnerComponent::EnsureDialogueWidget()
{
	APlayerController* PC = NB_GetOwningPC(this);
	UGameViewportClient* Viewport = NB_GetViewport(PC);

	if (!Viewport)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] No viewport found for %s — cannot show dialogue UI."),
			*GetNameSafe(PC));
		return;
	}

	if (!ActiveDialogueMenu.IsValid())
	{
		TWeakObjectPtr<UDialogueStyle> DefaultStyle = nullptr;
		SAssignNew(ActiveDialogueMenu, SDialogueMenu).Style(DefaultStyle);
		Viewport->AddViewportWidgetContent(
			SNew(SWeakWidget).PossiblyNullContent(ActiveDialogueMenu.ToSharedRef()));
		ActiveDialogueMenu->SetMenuVisible(false);
		UE_LOG(LogTemp, Log, TEXT("[DialogueRunner] Created SDialogueMenu for %s."),
			*GetNameSafe(PC));
	}
	else if (!ActiveDialogueMenu->GetParentWidget().IsValid())
	{
		// Widget exists but was detached (e.g. after PIE restart)
		Viewport->AddViewportWidgetContent(
			SNew(SWeakWidget).PossiblyNullContent(ActiveDialogueMenu.ToSharedRef()));
	}
}


// ===========================================================================
// StartConversationWithAsset
// ===========================================================================
void UDialogueRunnerComponent::StartConversationWithAsset(UConversationMock* NewConversation, FName PageId)
{
	if (!NewConversation)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] StartConversationWithAsset: null asset."));
		return;
	}
	Conversation = NewConversation;
	StartConversation(PageId);
}


// ===========================================================================
// StartConversation — smart start picks most-specific passing page
// ===========================================================================
void UDialogueRunnerComponent::StartConversation(FName ExplicitPageId)
{
	OnConversationFinished.Clear();
	bConversationActive = false;
	Current    = nullptr;
	LineCursor = 0;

	if (!Conversation)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] No Conversation asset."));
		OnConversationFinished.Broadcast(this);
		OnConversationFinishedNative.Broadcast(this);
		return;
	}

	// Ensure the widget exists and is on the right viewport
	EnsureDialogueWidget();

	if (ActiveDialogueMenu.IsValid())
	{
		ActiveDialogueMenu->BindToRunner(this);
		ActiveDialogueMenu->SetMenuVisible(true);
	}

	bConversationActive = true;
	OnConversationStarted.Broadcast(this);
	OnConversationStartedNative.Broadcast(this);
	OnConversationFinished.AddDynamic(this, &UDialogueRunnerComponent::HandleConversationFinished);

	// Smart start — find most-specific passing page
	FName StartId = ExplicitPageId;
	// Treat NAME_None and empty string both as "no explicit page" — smart start.
	if (StartId.IsNone() || StartId.ToString().IsEmpty())
	{
		int32 BestScore = -1;
		StartId = Conversation->StartPageId;

		for (const FNB_DialoguePage& Page : Conversation->Pages)
		{
			if (!PassesRequire(Page.Tags)) continue;

			// Score by number of AND terms so compound conditions beat simple ones.
			// "QuestState_X==Started && HasRing==true" scores 2, beats "QuestState_X==None" at 1.
			// No require tag scores 0 and is always the fallback.
			int32 Score = 0;
			if (const FString* Req = Page.Tags.Find("require"))
			{
				TArray<FString> Terms;
				Req->ParseIntoArray(Terms, TEXT("&&"), true);
				Score = FMath::Max(1, Terms.Num());
			}

			if (Score > BestScore)
			{
				BestScore = Score;
				StartId   = Page.PageId;
			}
		}
		UE_LOG(LogTemp, Log, TEXT("[DialogueRunner] Smart start → %s (score %d)"),
			*StartId.ToString(), BestScore);
	}

	Current = Conversation->FindPage(StartId);
	if (!Current)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] Page '%s' not found."), *StartId.ToString());
		HandleConversationFinished(this);
		return;
	}

	ApplyTags(Current->Tags);
	if (!Current->Tags.Contains("AllowInput"))
		HandleConversationStarted(this);

	Advance();
}


// ===========================================================================
// HandleConversationStarted — locks the owning player's input
// ===========================================================================
void UDialogueRunnerComponent::HandleConversationStarted(UDialogueRunnerComponent* /*Runner*/)
{
	if (APlayerController* PC = NB_GetOwningPC(this))
	{
		PC->bShowMouseCursor = true;
		PC->SetInputMode(FInputModeUIOnly());
		if (APawn* Pawn = PC->GetPawn())
			Pawn->DisableInput(PC);
	}
}


// ===========================================================================
// HandleConversationFinished — restores the owning player's input
// ===========================================================================
void UDialogueRunnerComponent::HandleConversationFinished(UDialogueRunnerComponent* /*Runner*/)
{
	bConversationActive = false;
	Current    = nullptr;
	LineCursor = 0;

	if (ActiveDialogueMenu.IsValid())
		ActiveDialogueMenu->Clear();

	if (APlayerController* PC = NB_GetOwningPC(this))
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
		if (APawn* Pawn = PC->GetPawn())
			Pawn->EnableInput(PC);
	}

	UE_LOG(LogTemp, Log, TEXT("[DialogueRunner] Conversation finished."));
}


// ===========================================================================
// Advance — emit next line, skipping failed requires; filter choices
// ===========================================================================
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

	while (LineCursor < NumLines)
	{
		const FNB_DialogueLine& Line = Current->Lines[LineCursor++];

		if (!PassesRequire(Line.Tags))
			continue;

		ApplySetOrEvent(Line.Tags);

		if (LineCursor == NumLines && Current->Choices.Num() > 0)
		{
			TArray<FNB_DialogueChoice> ValidChoices;
			for (const FNB_DialogueChoice& C : Current->Choices)
				if (PassesRequire(C.Tags)) ValidChoices.Add(C);

			OnLine.Broadcast(Line);
			OnLineNative.Broadcast(Line);

			if (ValidChoices.Num() > 0)
			{
				OnChoices.Broadcast(ValidChoices);
				OnChoicesNative.Broadcast(ValidChoices);
			}
			else
			{
				Current = nullptr;
				OnConversationFinished.Broadcast(this);
				OnConversationFinishedNative.Broadcast(this);
			}
			return;
		}

		OnLine.Broadcast(Line);
		OnLineNative.Broadcast(Line);
		return;
	}

	if (Current->Choices.Num() > 0)
	{
		TArray<FNB_DialogueChoice> ValidChoices;
		for (const FNB_DialogueChoice& C : Current->Choices)
			if (PassesRequire(C.Tags)) ValidChoices.Add(C);

		if (ValidChoices.Num() > 0)
		{
			OnChoices.Broadcast(ValidChoices);
			OnChoicesNative.Broadcast(ValidChoices);
			return;
		}
	}

	Current = nullptr;
	OnConversationFinished.Broadcast(this);
	OnConversationFinishedNative.Broadcast(this);
}


// ===========================================================================
// Choose — maps index into filtered choice list
// ===========================================================================
void UDialogueRunnerComponent::Choose(int32 Index)
{
	if (!Current || Current->Choices.Num() == 0) return;

	TArray<const FNB_DialogueChoice*> ValidChoices;
	for (const FNB_DialogueChoice& C : Current->Choices)
		if (PassesRequire(C.Tags)) ValidChoices.Add(&C);

	if (!ValidChoices.IsValidIndex(Index))
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] Choose: index %d out of range (%d valid)."),
			Index, ValidChoices.Num());
		return;
	}

	const FNB_DialogueChoice& Choice = *ValidChoices[Index];
	ApplySetOrEvent(Choice.Tags);

	if (const FString* Goto = Choice.Tags.Find("goto"))
	{
		Current    = Conversation->FindPage(FName(**Goto));
		LineCursor = 0;
		if (Current)
		{
			ApplyTags(Current->Tags);
			Advance();
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] goto '%s' not found."), **Goto);
			OnConversationFinished.Broadcast(this);
			OnConversationFinishedNative.Broadcast(this);
		}
	}
	else
	{
		Current = nullptr;
		OnConversationFinished.Broadcast(this);
		OnConversationFinishedNative.Broadcast(this);
	}
}


// ===========================================================================
// PassesRequire — evaluates against NarrativeStateSubsystem
// ===========================================================================
bool UDialogueRunnerComponent::PassesRequire(const TMap<FName, FString>& Tags) const
{
	const FString* Req = Tags.Find("require");
	if (!Req || Req->IsEmpty()) return true;

	if (UNarrativeStateSubsystem* State = NB_GetState(this))
		return State->EvaluateSimple(*Req);

	UE_LOG(LogTemp, Warning,
		TEXT("[DialogueRunner] PassesRequire: subsystem unavailable — failing: %s"), **Req);
	return false;
}


// ===========================================================================
// ApplySetOrEvent — processes all action tags, broadcasts OnTag to both layers
// ===========================================================================
void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName, FString>& Tags) const
{
	UNarrativeStateSubsystem* State  = NB_GetState(this);
	UNarrativeEventSubsystem* Bus    = NB_GetBus(this);
	UNarrativeQuestSubsystem* Quests = NB_GetQuests(this);

	for (const auto& KVP : Tags)
	{
		const FName&   Key   = KVP.Key;
		const FString& Value = KVP.Value;

		if (Key == "require" || Key == "goto") continue;

		if (Key == "set" || Key == "setdefault")
		{
			if (State)
			{
				FString LHS, RHS;
				if (Value.Split(TEXT("="), &LHS, &RHS))
				{
					LHS.TrimStartAndEndInline(); RHS.TrimStartAndEndInline();
					const FName VarName(*LHS);

					// "setdefault" only writes if the variable has never been set.
					// "set" always overwrites. Both use the same write logic below.
					const bool bAlreadyExists =
						State->Facts.Bools.Contains(VarName)   ||
						State->Facts.Ints.Contains(VarName)    ||
						State->Facts.Floats.Contains(VarName)  ||
						State->Facts.Strings.Contains(VarName);

					if (Key == "set" || !bAlreadyExists)
					{
						if      (RHS.Equals("true",  ESearchCase::IgnoreCase)) State->SetBool(VarName, true);
						else if (RHS.Equals("false", ESearchCase::IgnoreCase)) State->SetBool(VarName, false);
						else if (RHS.IsNumeric())                              State->SetInt (VarName, FCString::Atoi(*RHS));
						else                                                   State->SetStr (VarName, RHS);
					}
					else
					{
						UE_LOG(LogTemp, Verbose,
							TEXT("[DialogueRunner] setdefault: '%s' already exists, skipping."), *LHS);
					}
				}
			}
			OnTag.Broadcast(Key, Value);
			OnTagNative.Broadcast(Key, Value);
			continue;
		}

		if (Key == "addtag")
		{
			if (State) { const FGameplayTag T = FGameplayTag::RequestGameplayTag(FName(*Value), false); if (T.IsValid()) State->AddTag(T); }
			OnTag.Broadcast(Key, Value); OnTagNative.Broadcast(Key, Value);
			continue;
		}

		if (Key == "removetag")
		{
			if (State) { const FGameplayTag T = FGameplayTag::RequestGameplayTag(FName(*Value), false); if (T.IsValid()) State->RemoveTag(T); }
			OnTag.Broadcast(Key, Value); OnTagNative.Broadcast(Key, Value);
			continue;
		}

		if (Key == "event")
		{
			if (!Value.IsEmpty() && Bus) { FNB_EventPayload P; Bus->BroadcastEvent(FName(*Value), P); }
			OnTag.Broadcast(Key, Value); OnTagNative.Broadcast(Key, Value);
			continue;
		}

		if (Key == "QuestStart" || Key == "QuestComplete" || Key == "QuestFail" || Key == "QuestAbandon")
		{
			if (Quests && !Value.IsEmpty())
			{
				const FName QId(*Value);
				if      (Key == "QuestStart")    Quests->StartQuest(QId);
				else if (Key == "QuestComplete") Quests->CompleteQuest(QId);
				else if (Key == "QuestFail")     Quests->FailQuest(QId);
				else if (Key == "QuestAbandon")  Quests->AbandonQuest(QId);
			}
			OnTag.Broadcast(Key, Value); OnTagNative.Broadcast(Key, Value);
			continue;
		}

		OnTag.Broadcast(Key, Value);
		OnTagNative.Broadcast(Key, Value);
	}
}

void UDialogueRunnerComponent::ApplyTags(const TMap<FName, FString>& Tags)
{
	ApplySetOrEvent(Tags);
}


// ===========================================================================
// Cleanup
// ===========================================================================
void UDialogueRunnerComponent::BeginDestroy()
{
	Super::BeginDestroy();
	OnLineNative.Clear();
	OnChoicesNative.Clear();
	OnTagNative.Clear();
	OnConversationStartedNative.Clear();
	OnConversationFinishedNative.Clear();
}

void UDialogueRunnerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// Remove this runner's widget from its specific viewport
	if (ActiveDialogueMenu.IsValid())
	{
		if (APlayerController* PC = NB_GetOwningPC(this))
		{
			if (UGameViewportClient* Viewport = NB_GetViewport(PC))
				Viewport->RemoveViewportWidgetContent(ActiveDialogueMenu.ToSharedRef());
		}
		ActiveDialogueMenu.Reset();
	}

	// Clean up the legacy static if it's still around
	if (SharedDialogueMenu.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
			GEngine->GameViewport->RemoveViewportWidgetContent(SharedDialogueMenu.ToSharedRef());
		SharedDialogueMenu.Reset();
	}

	Current    = nullptr;
	LineCursor = 0;
	bConversationActive = false;
	OnConversationFinished.Clear();
}
