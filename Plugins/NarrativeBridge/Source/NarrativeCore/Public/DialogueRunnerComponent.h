// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Camera/CameraShakeBase.h"
#include "DialogueRunnerComponent.generated.h"

class SDialogueMenu;
class UAudioComponent;
class UTexture2D;
class UDialogueStyle;


// -----------------------------------------------------------------------------
// Dialogue data structures
// -----------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialogueLine
{
	GENERATED_BODY()

	/** Who is speaking this line (e.g. "Villager", "Player"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="The character name who speaks this line."))
	FName Speaker;

	/** The dialogue text displayed to the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="The actual dialogue text shown in-game."))
	FText Text;

	/** Optional voice audio for this line. Auto-assigned by TTS generation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Voice audio for this line. Can be auto-generated via TTS or manually assigned."))
	USoundBase* Sound = nullptr;

	/**
	 * Optional localization key (e.g. "CONV_Merchant_003").
	 * When set, the runtime looks up this key in the "NarrativeBridge" string table.
	 * If a localised entry exists it overrides Text for the current culture.
	 * Leave empty to use the authored Text directly.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Localization",
		meta=(ToolTip="String table key for localized text. Leave empty to use Text directly."))
	FString LocalizationKey;

	/**
	 * Which of the speaker's expression portraits to show for this line.
	 *
	 * Matched against FNB_SpeakerEntry::Expressions in the Variable Registry. Leave
	 * empty for the speaker's default portrait. An expression the speaker does not
	 * have also falls back to the default, so this is always safe to set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Expression portrait for this line (Angry, Happy, Hurt...). Empty uses the speaker's default portrait."))
	FName Expression;

	/** Key-value tags that drive conditions, actions, and custom behaviour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Tags like 'require', 'set', 'event', 'goto', or custom keys."))
	TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialogueChoice
{
	GENERATED_BODY()

	/** The choice text shown to the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Text displayed for this dialogue choice."))
	FText Text;

	/** Optional localization key for this choice text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Localization",
		meta=(ToolTip="String table key for localized choice text. Leave empty to use Text directly."))
	FString LocalizationKey;

	/** Tags that control navigation (goto), conditions (require), and side effects (set, event). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Tags like 'goto', 'require', 'set', 'event', or custom keys."))
	TMap<FName, FString> Tags;
};

// -----------------------------------------------------------------------------
// Cinematic directive — per-page camera + visibility control
// -----------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_CinematicDirective
{
	GENERATED_BODY()

	/** Actor tag of the camera to switch to. Leave empty to keep current camera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Actor tag of the CameraActor to cut/blend to when this page starts."))
	FName CameraTag;

	/**
	 * Blend time in seconds. 0 = hard cut, >0 = smooth blend.
	 * Only used when CameraTag is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Blend duration in seconds. 0 = instant cut.", ClampMin="0.0"))
	float BlendTime = 0.f;

	/** Optional camera shake to play when this page starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Camera shake class to play on this page. Leave empty for none."))
	TSubclassOf<UCameraShakeBase> CameraShake;

	/** Scale multiplier for the camera shake intensity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Shake intensity multiplier.", ClampMin="0.0", UIMin="0.0", UIMax="5.0"))
	float CameraShakeScale = 1.f;

	/** Actor tags to make visible when this page starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Actors with these tags will be set visible when this page starts."))
	TArray<FName> ShowActorTags;

	/** Actor tags to hide when this page starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cinematic",
		meta=(ToolTip="Actors with these tags will be hidden when this page starts."))
	TArray<FName> HideActorTags;

	/** Returns true if any cinematic action is configured. */
	bool HasAnyCinematic() const
	{
		return !CameraTag.IsNone() || CameraShake != nullptr
			|| ShowActorTags.Num() > 0 || HideActorTags.Num() > 0;
	}
};

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialoguePage
{
	GENERATED_BODY()

	/** Unique identifier for this page. Referenced by 'goto' tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Unique page ID — referenced by goto tags in choices."))
	FName PageId;

	/** Ordered list of dialogue lines on this page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FNB_DialogueLine> Lines;

	/** Player choices shown after all lines have been delivered. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue")
	TArray<FNB_DialogueChoice> Choices;

	/**
	 * Optional audio that plays when this page begins — e.g. ambient sound,
	 * music cue, or a narration clip that covers the whole page.
	 * Individual lines can also have their own Sound for per-line voice audio.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Audio that plays when this page starts. Use for ambient, music, or page-level narration."))
	USoundBase* Sound = nullptr;

	/**
	 * Cinematic directive — camera switching, blending, shake, and actor
	 * visibility toggling. Processed automatically when this page starts
	 * if a NarrativeCinematicsComponent is present. Also broadcast via
	 * OnCinematic for custom handling.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue|Cinematic",
		meta=(ToolTip="Camera, blend, shake, and visibility settings for this page."))
	FNB_CinematicDirective Cinematic;

	/** Page-level tags (e.g. 'require' for smart-start gating). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Dialogue",
		meta=(ToolTip="Page-level tags. 'require' gates entry via smart-start scoring."))
	TMap<FName, FString> Tags;

	/** Position of this node in the graph editor canvas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Editor")
	FVector2D GraphPosition = FVector2D(0.f, 0.f);
};

// NOTE: The shared Slate widget is a private static member of UDialogueRunnerComponent.
//       There is no free-standing static here — that was a bug causing linker errors.

UCLASS(BlueprintType, meta=(DisplayName="Conversation Asset"))
class NARRATIVECORE_API UConversationAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	/** The page to begin from. Leave as NAME_None to use Smart Start (picks the best-matching page). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Conversation",
		meta=(ToolTip="Starting page ID. Leave empty for smart-start (automatic best-match)."))
	FName StartPageId;

	/** All pages in this conversation. Each page contains lines, choices, and tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Conversation")
	TArray<FNB_DialoguePage> Pages;

	const FNB_DialoguePage* FindPage(FName Id) const
	{
		for (const auto& P : Pages)
			if (P.PageId == Id)
				return &P;
		return nullptr;
	}

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override
	{
		Super::PostEditChangeProperty(PropertyChangedEvent);
		// Warn about duplicate PageIds
		TSet<FName> Seen;
		for (const FNB_DialoguePage& P : Pages)
		{
			if (P.PageId.IsNone()) continue;
			if (Seen.Contains(P.PageId))
			{
				UE_LOG(LogTemp, Warning, TEXT("[Conversation '%s'] Duplicate PageId '%s' — "
					"only the first will be reachable via goto."),
					*GetName(), *P.PageId.ToString());
			}
			Seen.Add(P.PageId);
		}
	}
#endif

	void PreviewConversation();
};

// -----------------------------------------------------------------------------
// Delegates
// -----------------------------------------------------------------------------
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationStarted,  UDialogueRunnerComponent*, Runner);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationFinished, UDialogueRunnerComponent*, Runner);

// Blueprint-dynamic delegates (bindable from BP Event Graphs)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FNB_OnLine,      const FNB_DialogueLine&,           Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FNB_OnChoices,   const TArray<FNB_DialogueChoice>&, Choices);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNB_OnTag,       FName, Key, const FString&,        Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FNB_OnCinematic, const FNB_CinematicDirective&,     Directive);

// Native delegates (C++ / Slate use)
DECLARE_MULTICAST_DELEGATE_OneParam (FNB_OnLineNative,      const FNB_DialogueLine&);
DECLARE_MULTICAST_DELEGATE_OneParam (FNB_OnChoicesNative,   const TArray<FNB_DialogueChoice>&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNB_OnTagNative,       FName, const FString&);
DECLARE_MULTICAST_DELEGATE_OneParam (FNB_OnCinematicNative, const FNB_CinematicDirective&);

// -----------------------------------------------------------------------------
// Dialogue runner
//
// Built-in tag keys processed by the runner:
//   require      — condition expression; line/choice/page skipped if false
//   set          — "VarName=Value"; always writes to NarrativeStateSubsystem
//   setdefault   — "VarName=Value"; writes only if variable not yet set
//   goto         — on choices: "PageId"; navigates to target page
//   event        — "EventName"; broadcasts via NarrativeEventSubsystem
//   addtag       — "GameplayTag"; adds a gameplay tag to state
//   removetag    — "GameplayTag"; removes a gameplay tag from state
//   QuestStart   — "QuestId"; starts a quest via NarrativeQuestSubsystem
//   QuestComplete, QuestFail, QuestAbandon — same pattern
//   AllowInput   — on page tags: prevents input lock when conversation starts
//                   (player retains movement/interaction while dialogue runs)
//
// Any other tag key is broadcast via OnTag for custom Blueprint handling.
// -----------------------------------------------------------------------------
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVECORE_API UDialogueRunnerComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	/** The conversation asset to run. Can also be set at runtime via StartConversationWithAsset(). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner",
		meta=(ToolTip="Assign a Conversation Asset to run. Can also be set at runtime via StartConversationWithAsset()."))
	UConversationAsset* Conversation = nullptr;

	/** If true, StartConversation is called automatically one tick after BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner",
		meta=(ToolTip="When enabled, the conversation starts automatically when the game begins."))
	bool bAutoStartOnBeginPlay = false;

	/**
	 * Style for the built-in dialogue box, overriding the project setting.
	 *
	 * Leave unset to use Project Settings -> Plugins -> Narrative Bridge. Useful when
	 * one conversation needs a different look, e.g. a dream sequence or a terminal.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner",
		meta=(ToolTip="Overrides the project-wide dialogue style for this runner only. Leave unset to use the project setting."))
	class UDialogueStyle* DialogueStyleOverride = nullptr;

	/**
	 * Portrait for a line: the speaker's expression variant if it has one, else the
	 * speaker's default, else null.
	 *
	 * Exposed for Blueprint so a custom UMG dialogue widget gets the same resolution
	 * the built-in Slate box uses, instead of reimplementing the lookup.
	 */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue",
		meta=(ToolTip="Portrait texture for this line: expression variant, then speaker default, then none."))
	static UTexture2D* ResolvePortraitForLine(const FNB_DialogueLine& Line);

	// ------------------------------------------------------------------
	// API
	// ------------------------------------------------------------------

	virtual void OnRegister() override;

	/** Start the assigned Conversation asset from its default start page, or a specific PageId. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void StartConversation(FName PageId = NAME_None);

	/**
	 * Swap to a new conversation asset and start it immediately.
	 * Preferred entry point for triggers and interaction components.
	 */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void StartConversationWithAsset(UConversationAsset* NewConversation, FName PageId = NAME_None);

	/** Advance to the next line. Ends the conversation if no lines and no choices remain. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void Advance();

	/**
	 * Pause progress (Advance/Choose-goto) until ReleaseAdvance is called the same number of times.
	 * Used by `do` tags: the dialogue waits for the scripted stage directions to finish.
	 */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void HoldAdvance();

	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void ReleaseAdvance();

	UFUNCTION(BlueprintPure, Category="Narrative|Dialogue")
	bool IsHeld() const { return HoldCount > 0; }

	/** Choose a branch by 0-based index when the runner is waiting at a choice prompt. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void Choose(int32 Index);

	/** Returns true while a conversation is actively running. */
	UFUNCTION(BlueprintPure, Category="Narrative|Dialogue")
	bool IsConversationActive() const { return bConversationActive; }

	// ------------------------------------------------------------------
	// Delegates — Blueprint-assignable
	// ------------------------------------------------------------------

	/** Fires for each dialogue line. Bind in Blueprint to drive your UI. */
	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnLine OnLine;

	/** Fires when the runner reaches a choice branch. */
	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnChoices OnChoices;

	/**
	 * Fires for every tag key/value pair on pages, lines, and choices.
	 * Use this in Blueprint to respond to custom tags (camera cuts, animations, audio, etc.).
	 * Tags with key "event" are also automatically forwarded to NarrativeEventSubsystem.
	 */
	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnTag OnTag;

	/**
	 * Fires when a new page starts and has cinematic data (camera, visibility, shake).
	 * NarrativeCinematicsComponent binds to this automatically. You can also bind
	 * from Blueprint for custom handling.
	 */
	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnCinematic OnCinematic;

	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnConversationStarted OnConversationStarted;

	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnConversationFinished OnConversationFinished;

	// ------------------------------------------------------------------
	// Native delegates — C++ / Slate
	// ------------------------------------------------------------------
	FNB_OnLineNative      OnLineNative;
	FNB_OnChoicesNative   OnChoicesNative;
	FNB_OnTagNative       OnTagNative;
	FNB_OnCinematicNative OnCinematicNative;

	DECLARE_MULTICAST_DELEGATE_OneParam(FOnConversationStartedNative,  UDialogueRunnerComponent*);
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnConversationFinishedNative, UDialogueRunnerComponent*);
	FOnConversationStartedNative  OnConversationStartedNative;
	FOnConversationFinishedNative OnConversationFinishedNative;

	// ------------------------------------------------------------------
	// Internal callbacks (must be UFUNCTION for AddDynamic)
	// ------------------------------------------------------------------
	UFUNCTION()
	void HandleConversationStarted(UDialogueRunnerComponent* Runner);
	UFUNCTION()
	void HandleConversationFinished(UDialogueRunnerComponent* Runner);

private:

	const FNB_DialoguePage* Current    = nullptr;
	int32                   LineCursor = 0;

	/**
	 * Creates the Slate dialogue widget if needed and attaches it to the
	 * local player's own viewport — not the global GEngine->GameViewport.
	 * This is what makes dialogue appear on the correct player's screen
	 * in split-screen and multi-window PIE.
	 */
	void EnsureDialogueWidget();

	/** Applies all tags at a page entry point (called before the first Advance). */
	void ApplyTags(const TMap<FName, FString>& Tags);

	/**
	 * Evaluates a "require" tag expression against NarrativeStateSubsystem.
	 * Returns true if no require tag is present (passes by default).
	 */
	bool PassesRequire(const TMap<FName, FString>& Tags) const;

	/**
	 * Processes all action tags and broadcasts all tag events:
	 *   "require"         — evaluated but not re-broadcast (used as a gate, not an event)
	 *   "set"             — writes to NarrativeStateSubsystem
	 *   "event"           — broadcasts via NarrativeEventSubsystem + OnTag/OnTagNative
	 *   "QuestStart" etc  — drives NarrativeQuestSubsystem
	 *   all other keys    — broadcast via OnTag (BP) and OnTagNative (C++) so nothing is lost
	 */
	void ApplySetOrEvent(const TMap<FName, FString>& Tags) const;

	virtual void BeginDestroy() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Per-runner Slate dialogue widget, attached to the local player's viewport. */
	TSharedPtr<SDialogueMenu> ActiveDialogueMenu;

	/** Tracks the currently playing dialogue voice line so we can stop it when advancing. */
	UPROPERTY(Transient)
	UAudioComponent* ActiveDialogueAudio = nullptr;

	UPROPERTY(Transient)
	bool bConversationActive = false;

	int32 HoldCount = 0;
	bool bAdvanceDeferred = false;
	void RunActionScript(const FString& Script);
};