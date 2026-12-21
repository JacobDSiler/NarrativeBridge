#pragma once

#include "CoreMinimal.h"
#include "SGraphNode.h"
#include "Widgets/Views/SListView.h"

class UConversationGraphNode;

class SConversationGraphNode : public SGraphNode
{
public:
	SLATE_BEGIN_ARGS(SConversationGraphNode) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UConversationGraphNode* InNode);

protected:

	// Core overrides
	virtual void UpdateGraphNode() override;
	virtual TSharedPtr<SGraphPin> CreatePinWidget(UEdGraphPin* Pin) const override;
	virtual void CreatePinWidgets() override;
	void OnDialogueTextCommitted(const FText& NewText, ETextCommit::Type);
	virtual void AddPin(const TSharedRef<SGraphPin>& PinToAdd) override;

	// UI helpers
	FText GetTitleText() const;
	FText GetDialogueText() const;
	void OnTitleTextCommitted(const FText& NewText, ETextCommit::Type);

	// Update the signature
	virtual void MoveTo(const FVector2D& NewPosition, FNodeSet& NodeFilter, bool bMarkDirty = true) override;

	FText GetSpeakerText() const;
	void OnSpeakerChanged(TSharedPtr<FString> NewValue, ESelectInfo::Type);

	bool IsNodeSelected() const;

	// Tags
	TSharedRef<ITableRow> GenerateTagRowWidget(
		TSharedPtr<FString> Item,
		const TSharedRef<STableViewBase>& OwnerTable
	);

	void AddTag(const FString& NewTag);
	FReply OnAddTagButtonClicked();   // Button-click wrapper


public:
	// Make this public so the row widget can find indices
	TArray<TSharedPtr<FString>> ChoiceItems;

	// Helper to allow the row to ask for deletion
	void RemoveChoiceFromList(TSharedPtr<FString> ItemToRemove);
	TSharedPtr<SListView<TSharedPtr<FString>>> ChoiceListView;

	// Helper functions
	TSharedRef<ITableRow> GenerateChoiceRowWidget(TSharedPtr<FString> Item, const TSharedRef<STableViewBase>& OwnerTable);
	FReply OnAddChoiceButtonClicked();
	const TArray<TSharedPtr<FString>>& GetCachedPageIds();
	
	// Auto-complete helper signature
	TSharedRef<SWidget> BuildAutoCompleteEntry(
	const FText& Hint,
	const FString& InitialValue, // <--- New Argument
	TFunction<void(const FString&)> OnCommit,
	TFunction<const TArray<TSharedPtr<FString>>&()> GetOptions);

private:
	TArray<TSharedPtr<FString>> OpOptions;
	TSharedPtr<FString> SelectedOp;
	
	// --- WIZARD DATA SOURCES ---
	TArray<TSharedPtr<FString>> WizardVarNames;   // Scanned from graph (e.g. "HasRing")
	TArray<TSharedPtr<FString>> WizardQuestIDs;   // Scanned from graph (e.g. "FindRing")
	TArray<TSharedPtr<FString>> WizardCommands;   // "Set", "Require"
	TArray<TSharedPtr<FString>> WizardQuestCmds;  // "QuestStart", "QuestComplete", "Require State"
	TArray<TSharedPtr<FString>> WizardQuestStates;// "Started", "Completed", etc.

	// --- WIZARD CURRENT SELECTIONS ---
	TSharedPtr<FString> Wiz_SelectedType;         // "Variable" or "Quest"
	TSharedPtr<FString> Wiz_SelectedCmd;          // Current Command
	FString             Wiz_CurrentKey;           // The Variable/Quest Name typed/selected
	TSharedPtr<FString> Wiz_SelectedOp;           // ==, !=, etc.
	FString             Wiz_CurrentValue;         // The value typed
	TSharedPtr<FString> Wiz_SelectedQuestState;   // For quest checks

	// --- HELPER FUNCTIONS ---
	void GatherWizardOptions(); // Scans graph to populate lists
	FReply OnWizardAddClicked();

protected:

	// UI storage
	TSharedPtr<SVerticalBox> ContentArea;
	TSharedPtr<SVerticalBox> LeftNodeBox;
	TSharedPtr<SVerticalBox> RightNodeBox;

	// Speaker combo options
	TArray<TSharedPtr<FString>> SpeakerOptions;
	TSharedPtr<FString> SelectedSpeaker;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> SpeakerComboBox;

	// Cache for the dynamic page list
	TArray<TSharedPtr<FString>> CachedPageIds;

	// Tag list
	TArray<TSharedPtr<FString>> TagItems;
	TSharedPtr<SListView<TSharedPtr<FString>>> TagListView;
};
