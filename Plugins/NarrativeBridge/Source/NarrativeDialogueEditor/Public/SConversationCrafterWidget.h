#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeVariableRegistry.h"

class FConversationAssetEditor;

// ============================================================================
// SConversationCrafterWidget
// The WYSIWYG "Craft" tab inside FConversationAssetEditor.
// Split view: page list on left, selected page detail on right.
// ============================================================================
class SConversationCrafterWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SConversationCrafterWidget) {}
		SLATE_ARGUMENT(TSharedPtr<FConversationAssetEditor>, Editor)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Called by the editor when the asset changes externally (e.g. JSON sync). */
	void RefreshFromAsset();

private:

	// ── Layout ────────────────────────────────────────────────────────────────

	TSharedRef<SWidget> BuildLeftPanel();
	TSharedRef<SWidget> BuildRightPanel();
	TSharedRef<SWidget> BuildPageListItem(const FNB_DialoguePage& Page, int32 Index);

	// ── Right panel sections ──────────────────────────────────────────────────

	TSharedRef<SWidget> BuildPageHeader(FNB_DialoguePage& Page);
	TSharedRef<SWidget> BuildLinesSection(FNB_DialoguePage& Page);
	TSharedRef<SWidget> BuildLineEntry(FNB_DialoguePage& Page, int32 LineIndex);
	TSharedRef<SWidget> BuildChoicesSection(FNB_DialoguePage& Page);
	TSharedRef<SWidget> BuildChoiceEntry(FNB_DialoguePage& Page, int32 ChoiceIndex);
	TSharedRef<SWidget> BuildActionPills(TMap<FName, FString>& Tags,
		const FString& GotoContext);

	// ── Condition builder ─────────────────────────────────────────────────────

	TSharedRef<SWidget> BuildConditionBuilder(TMap<FName, FString>& Tags,
		const FString& FieldLabel);

	/** Parse a require string into terms for the dropdown builder. */
	struct FConditionTerm
	{
		FString Variable;
		FString Operator = TEXT("==");
		FString Value;
		bool bIsOr = false; // true = this term is joined by || to the previous
	};
	TArray<FConditionTerm> ParseCondition(const FString& Expr) const;
	FString SerializeCondition(const TArray<FConditionTerm>& Terms) const;

	// ── Registry helpers ──────────────────────────────────────────────────────

	TArray<UNarrativeVariableRegistry*> GetAllRegistries() const;
	TArray<FName> GetAllVariableNames() const;
	TArray<FName> GetAllQuestIds() const;
	TArray<FName> GetAllSpeakerNames() const;
	TArray<FString> GetAllPageIds() const;

	/** Show the "variable not registered — add?" prompt. */
	void PromptAddToRegistry(const FString& VarName, ENB_VarType SuggestedType);

	// ── Actions ───────────────────────────────────────────────────────────────

	void OnAddPage();
	void OnDeletePage(int32 Index);
	void OnSelectPage(int32 Index);
	void OnAddLine(FNB_DialoguePage& Page);
	void OnDeleteLine(FNB_DialoguePage& Page, int32 Index);
	void OnAddChoice(FNB_DialoguePage& Page);
	void OnDeleteChoice(FNB_DialoguePage& Page, int32 Index);

	void NotifyModified();
	void RebuildRightPanel();

	// ── State ─────────────────────────────────────────────────────────────────

	TWeakPtr<FConversationAssetEditor> EditorPtr;
	int32 SelectedPageIndex = 0;

	// Shared option arrays for combo boxes (kept alive as member vars)
	TArray<TSharedPtr<FString>> OperatorOptions;
	TArray<TSharedPtr<FString>> TypeOptions;

	TSharedPtr<SVerticalBox> PageListBox;
	TSharedPtr<SVerticalBox> RightPanelBox;

	// Condition builder raw/dropdown toggle per field (key = field identity string)
	TMap<FString, bool> bRawModeByField;
};
