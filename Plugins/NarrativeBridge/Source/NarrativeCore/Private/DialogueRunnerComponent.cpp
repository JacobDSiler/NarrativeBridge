// Copyright Jacob Siler. All rights reserved.

#include "DialogueRunnerComponent.h"
#include "NarrativeActions.h"
#include "NarrativeVariableRegistry.h"
#include "DialogueStyle.h"
#include "NarrativeBridgeSettings.h"

#include "BarkComponent.h"
#include "DialoguePlayerController.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeEventSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "SDialogueMenu.h"
#include "Components/AudioComponent.h"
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

// ===========================================================================
// Localization helper — resolves a string table key to localised FText.
// Uses the "NarrativeBridge" string table. If no table or key found,
// falls back to the original authored text.
// ===========================================================================
static FText NB_ResolveLocalizedText(const FText& OriginalText, const FString& LocalizationKey)
{
	if (LocalizationKey.IsEmpty())
		return OriginalText;

	FText Result = FText::FromStringTable(FName("NarrativeBridge"), LocalizationKey);
	// FromStringTable returns a live reference. If it resolves to a non-empty
	// string for the current culture, use it; otherwise keep the authored text.
	if (!Result.IsEmpty() && !Result.ToString().IsEmpty())
		return Result;

	return OriginalText;
}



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
		if (APlayerController* PC = Cast<APlayerController>(Pawn->GetController()))
			return PC;

	// Case 3: NPC-owned runner — find the first local player controller
	if (UWorld* World = Component->GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			if (PC && PC->IsLocalController())
				return PC;
		}
	}

	// Case 4: absolute fallback
	return UGameplayStatics::GetPlayerController(Component, 0);
}

/**
 * Get the UGameViewportClient that belongs to a specific PlayerController.
 * In split-screen / multi-window PIE each LocalPlayer has its own viewport.
 * Using GEngine->GameViewport always returns the first/server viewport.
 */
static UGameViewportClient* NB_GetViewport(const APlayerController* PC)
{
	// Try the PC's own local player viewport first (correct for split-screen)
	if (PC)
	{
		if (const ULocalPlayer* LP = PC->GetLocalPlayer())
			return LP->ViewportClient;
	}

	// Fallback: global game viewport (single-player, NPC-owned runners, or no PC yet)
	return GEngine ? GEngine->GameViewport : nullptr;
}


// ===========================================================================
// UConversationAsset
// ===========================================================================
void UConversationAsset::PreviewConversation()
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
		UConversationAsset* Temp = NewObject<UConversationAsset>(this);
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
		// Per-runner override first, then the project setting. This used to be
		// hardcoded to nullptr, which meant UDialogueStyle assets were unreachable
		// and every style branch in the widget took its fallback.
		UDialogueStyle* ResolvedStyle = DialogueStyleOverride;
		if (!ResolvedStyle)
		{
			if (const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get())
			{
				ResolvedStyle = Settings->GetDialogueStyle();
			}
		}

		TWeakObjectPtr<UDialogueStyle> StylePtr = ResolvedStyle;
		SAssignNew(ActiveDialogueMenu, SDialogueMenu).Style(StylePtr);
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
void UDialogueRunnerComponent::StartConversationWithAsset(UConversationAsset* NewConversation, FName PageId)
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

	if (Conversation->Pages.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] Conversation '%s' has no pages — ending immediately."),
			*Conversation->GetName());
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

	// Stop any bark audio playing on this actor — dialogue always takes priority
	if (AActor* Owner = GetOwner())
	{
		TArray<UBarkComponent*> Barks;
		Owner->GetComponents<UBarkComponent>(Barks);
		for (UBarkComponent* B : Barks)
		{
			if (B) B->StopActiveBarkAudio();
		}
	}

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

	// Fire cinematic directive for this page (camera switch, visibility, shake)
	if (Current->Cinematic.HasAnyCinematic())
	{
		OnCinematic.Broadcast(Current->Cinematic);
		OnCinematicNative.Broadcast(Current->Cinematic);
	}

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
		// Keyboard/gamepad-driven games (most 2D RPGs) do not want a cursor thrown
		// on screen mid-conversation. The dialogue widget takes keyboard focus and
		// handles advance and choice navigation itself, so UI-only input mode is
		// only needed when the player is expected to click.
		const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
		const bool bWantCursor = !Settings || Settings->bShowMouseCursorDuringDialogue;

		// Both input modes must be told WHICH widget to focus. Left unset, they
		// focus the viewport widget instead, and because the dialogue box is a
		// descendant of the viewport, Slate bubbles key events upward and never
		// routes them into it -- so OnKeyDown would never fire and the box would
		// stay mouse-only no matter what.
		if (bWantCursor)
		{
			FInputModeUIOnly Mode;
			if (ActiveDialogueMenu.IsValid())
			{
				Mode.SetWidgetToFocus(ActiveDialogueMenu);
			}
			PC->bShowMouseCursor = true;
			PC->SetInputMode(Mode);
		}
		else
		{
			// GameAndUI keeps the widget receiving key events while leaving the
			// cursor hidden and gameplay input routing intact.
			FInputModeGameAndUI Mode;
			if (ActiveDialogueMenu.IsValid())
			{
				Mode.SetWidgetToFocus(ActiveDialogueMenu);
			}
			Mode.SetHideCursorDuringCapture(true);
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
			PC->bShowMouseCursor = false;
			PC->SetInputMode(Mode);
		}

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

	// Stop any voice line still playing
	if (ActiveDialogueAudio && ActiveDialogueAudio->IsPlaying())
	{
		ActiveDialogueAudio->Stop();
	}
	ActiveDialogueAudio = nullptr;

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
// Hold / release — lets `do` stage directions finish before the dialogue moves on
// ===========================================================================
void UDialogueRunnerComponent::HoldAdvance()
{
	++HoldCount;
}

void UDialogueRunnerComponent::ReleaseAdvance()
{
	HoldCount = FMath::Max(0, HoldCount - 1);
	if (HoldCount == 0 && bAdvanceDeferred)
	{
		bAdvanceDeferred = false;
		Advance();
	}
}

void UDialogueRunnerComponent::RunActionScript(const FString& Script)
{
	HoldAdvance();
	TWeakObjectPtr<UDialogueRunnerComponent> Weak(this);
	UNarrativeActionSubsystem::RunScript(this, Script, [Weak]()
	{
		if (Weak.IsValid()) Weak->ReleaseAdvance();
	});
}

// ===========================================================================
// Advance — emit next line, skipping failed requires; filter choices
// ===========================================================================
void UDialogueRunnerComponent::Advance()
{
	if (HoldCount > 0)
	{
		bAdvanceDeferred = true;
		return;
	}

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
		const FNB_DialogueLine& SourceLine = Current->Lines[LineCursor++];

		if (!PassesRequire(SourceLine.Tags))
			continue;

		ApplySetOrEvent(SourceLine.Tags);

		// Resolve localized text if a key is set
		FNB_DialogueLine Line = SourceLine;
		Line.Text = NB_ResolveLocalizedText(Line.Text, Line.LocalizationKey);

		// Play voice audio if assigned — stop previous line first
		if (ActiveDialogueAudio && ActiveDialogueAudio->IsPlaying())
		{
			ActiveDialogueAudio->Stop();
		}
		if (Line.Sound)
		{
			ActiveDialogueAudio = UGameplayStatics::SpawnSound2D(this, Line.Sound);
		}
		else
		{
			ActiveDialogueAudio = nullptr;
			UE_LOG(LogTemp, Verbose, TEXT("[DialogueRunner] No Sound on line '%s: %s'"),
				*Line.Speaker.ToString(), *Line.Text.ToString().Left(50));
		}

		if (LineCursor == NumLines && Current->Choices.Num() > 0)
		{
			TArray<FNB_DialogueChoice> ValidChoices;
			for (const FNB_DialogueChoice& C : Current->Choices)
			{
				if (!PassesRequire(C.Tags)) continue;
				FNB_DialogueChoice Resolved = C;
				Resolved.Text = NB_ResolveLocalizedText(Resolved.Text, Resolved.LocalizationKey);
				ValidChoices.Add(Resolved);
			}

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
		{
			if (!PassesRequire(C.Tags)) continue;
			FNB_DialogueChoice Resolved = C;
			Resolved.Text = NB_ResolveLocalizedText(Resolved.Text, Resolved.LocalizationKey);
			ValidChoices.Add(Resolved);
		}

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

			// Fire cinematic directive for the new page
			if (Current->Cinematic.HasAnyCinematic())
			{
				OnCinematic.Broadcast(Current->Cinematic);
				OnCinematicNative.Broadcast(Current->Cinematic);
			}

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

	// Warn once per session if subsystems are missing
	static bool bWarnedState = false, bWarnedBus = false, bWarnedQuests = false;
	if (!State && !bWarnedState)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] NarrativeStateSubsystem not found — "
			"'set', 'require' tags will be ignored. Is the subsystem registered?"));
		bWarnedState = true;
	}
	if (!Bus && !bWarnedBus)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] NarrativeEventSubsystem not found — "
			"'event' tags will be ignored."));
		bWarnedBus = true;
	}
	if (!Quests && !bWarnedQuests)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DialogueRunner] NarrativeQuestSubsystem not found — "
			"quest tags will be ignored."));
		bWarnedQuests = true;
	}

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

		if (Key == "do")
		{
			// Stage directions: "moveto player Guard; face player Guard; anim player /Game/..." (see NarrativeActions.h).
			// The dialogue holds until they finish.
			if (!Value.IsEmpty()) { const_cast<UDialogueRunnerComponent*>(this)->RunActionScript(Value); }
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
	OnCinematicNative.Clear();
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

	Current    = nullptr;
	LineCursor = 0;
	bConversationActive = false;
	OnConversationFinished.Clear();
}

// ===========================================================================
// ResolvePortraitForLine
//
// Static so Blueprint UMG dialogue widgets can call it without a runner instance.
// Resolution order: the line's expression variant, then the speaker's default
// portrait, then none. A speaker with no portrait is a normal case, not an error.
// ===========================================================================
UTexture2D* UDialogueRunnerComponent::ResolvePortraitForLine(const FNB_DialogueLine& Line)
{
	return FNarrativeSpeakerLibrary::ResolvePortrait(Line.Speaker, Line.Expression);
}
