#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DialogueRunnerComponent.generated.h"

class SDialogueMenu;

// -----------------------------------------------------------------------------
// Dialogue data structures
// -----------------------------------------------------------------------------
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialogueLine
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialogueChoice
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Text;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
};

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_DialoguePage
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName PageId;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FNB_DialogueLine> Lines;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TArray<FNB_DialogueChoice> Choices;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) TMap<FName, FString> Tags;
	/** Position of this node in the graph editor canvas */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FVector2D GraphPosition = FVector2D(0.f, 0.f);
};

// NOTE: The shared Slate widget is a private static member of UDialogueRunnerComponent.
//       There is no free-standing static here — that was a bug causing linker errors.

UCLASS(BlueprintType)
class NARRATIVECORE_API UConversationMock : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName StartPageId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FNB_DialoguePage> Pages;

	const FNB_DialoguePage* FindPage(FName Id) const
	{
		for (const auto& P : Pages)
			if (P.PageId == Id)
				return &P;
		return nullptr;
	}

	void PreviewConversation();
};

// -----------------------------------------------------------------------------
// Delegates
// -----------------------------------------------------------------------------
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationStarted,  UDialogueRunnerComponent*, Runner);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationFinished, UDialogueRunnerComponent*, Runner);

// Blueprint-dynamic delegates (bindable from BP Event Graphs)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FNB_OnLine,    const FNB_DialogueLine&,           Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam (FNB_OnChoices, const TArray<FNB_DialogueChoice>&, Choices);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FNB_OnTag,     FName, Key, const FString&,        Value);

// Native delegates (C++ / Slate use)
DECLARE_MULTICAST_DELEGATE_OneParam (FNB_OnLineNative,    const FNB_DialogueLine&);
DECLARE_MULTICAST_DELEGATE_OneParam (FNB_OnChoicesNative, const TArray<FNB_DialogueChoice>&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FNB_OnTagNative,     FName, const FString&);

// -----------------------------------------------------------------------------
// Dialogue runner
// -----------------------------------------------------------------------------
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVECORE_API UDialogueRunnerComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	/** The conversation asset to run. Can also be set at runtime via StartConversationWithAsset(). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner")
	UConversationMock* Conversation = nullptr;

	/** If true, StartConversation is called automatically one tick after BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Runner")
	bool bAutoStartOnBeginPlay = false;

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
	void StartConversationWithAsset(UConversationMock* NewConversation, FName PageId = NAME_None);

	/** Advance to the next line. Ends the conversation if no lines and no choices remain. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Dialogue")
	void Advance();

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

	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnConversationStarted OnConversationStarted;

	UPROPERTY(BlueprintAssignable, Category="Narrative|Dialogue")
	FNB_OnConversationFinished OnConversationFinished;

	// ------------------------------------------------------------------
	// Native delegates — C++ / Slate
	// ------------------------------------------------------------------
	FNB_OnLineNative    OnLineNative;
	FNB_OnChoicesNative OnChoicesNative;
	FNB_OnTagNative     OnTagNative;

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

	/** Single shared Slate widget for all runner components in the world. */
	static TSharedPtr<SDialogueMenu> SharedDialogueMenu;

	/** Per-runner cached reference to the shared widget. */
	TSharedPtr<SDialogueMenu> ActiveDialogueMenu;

	UPROPERTY(Transient)
	bool bConversationActive = false;
};
