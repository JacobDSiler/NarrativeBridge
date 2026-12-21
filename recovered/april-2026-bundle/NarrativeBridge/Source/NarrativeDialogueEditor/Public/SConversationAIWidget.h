#pragma once

#include "CoreMinimal.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "NarrativeGameContext.h"
#include "Widgets/SCompoundWidget.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"

class FConversationAssetEditor;

// ============================================================================
// SConversationAIWidget
// The "AI Generate" tab in FConversationAssetEditor.
// Sends context to Gemini via the NarrativeBridge Cloudflare Worker and
// parses the response into a UConversationMock.
// ============================================================================
class SConversationAIWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SConversationAIWidget) {}
		SLATE_ARGUMENT(TSharedPtr<FConversationAssetEditor>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:

	// ── UI builders ───────────────────────────────────────────────────────────
	TSharedRef<SWidget> BuildForm();
	TSharedRef<SWidget> BuildResultPanel();
	TSharedRef<SWidget> BuildStatusBar();

	// ── Persistence ──────────────────────────────────────────────────────────
	void SaveFormState() const;
	void LoadFormState();

	// ── Actions ───────────────────────────────────────────────────────────────
	FReply OnGenerate();
	FReply OnApplyToAsset();
	FReply OnRegeneratePressed();

	// ── HTTP ──────────────────────────────────────────────────────────────────
	void SendRequest(const FString& Prompt, const FString& SystemInstruction);
	void OnRequestComplete(FHttpRequestPtr Request,
		FHttpResponsePtr Response, bool bSuccess);

	// ── Parsing ───────────────────────────────────────────────────────────────
	bool ParseGeneratedJSON(const FString& JsonText);
	FString BuildPrompt() const;

	// ── State ─────────────────────────────────────────────────────────────────
	TWeakPtr<FConversationAssetEditor> EditorPtr;

	// Form fields
	FString NPCName;
	FString NPCPersonality;
	FString Situation;
	FString QuestId;
	FString Tone;
	FString ExtraNotes;
	int32   NumChoices = 3;

	// Result
	FString LastGeneratedJSON;
	FString StatusMessage;
	bool    bIsGenerating = false;
	bool    bHasResult    = false;

	// Generated preview text for display
	TSharedPtr<SMultiLineEditableTextBox> ResultTextBox;
	TSharedPtr<STextBlock>               StatusText;
	TSharedPtr<SButton>                  GenerateButton;
	TSharedPtr<SButton>                  ApplyButton;

	// Active game context
	TWeakObjectPtr<UNarrativeGameContext> ActiveContext;
	TArray<TSharedPtr<FString>> ContextOptions;
	TArray<UNarrativeGameContext*> ContextAssets;

	// Helpers
	UNarrativeGameContext* FindBestContext() const;
	TArray<FName> GetContextSpeakerNames() const;

	// Combo box option arrays — must be members so they outlive BuildForm()
	TArray<TSharedPtr<FString>> ToneOptions;
	TArray<TSharedPtr<FString>> QuestOptions;

	// Worker endpoint
	static constexpr const TCHAR* WorkerUrl =
		TEXT("https://twilight-dew-e570.jacobdsiler.workers.dev/gemini");
	static constexpr const TCHAR* PluginKey =
		TEXT("NB_SHARED_KEY_REDACTED");

	// System prompt
	static FString GetSystemPrompt();
};
