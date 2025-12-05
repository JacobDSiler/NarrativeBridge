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

	void MoveTo(const FVector2D& NewPosition, FNodeSet& NodeFilter);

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

protected:

	// UI storage
	TSharedPtr<SVerticalBox> ContentArea;
	TSharedPtr<SVerticalBox> LeftNodeBox;
	TSharedPtr<SVerticalBox> RightNodeBox;

	// Speaker combo options
	TArray<TSharedPtr<FString>> SpeakerOptions;
	TSharedPtr<FString> SelectedSpeaker;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> SpeakerComboBox;

	// Auto-complete helper signature
	TSharedRef<SWidget> BuildAutoCompleteEntry(
		const FText& Hint,
		TFunction<void(const FString&)> OnCommit,
		TFunction<const TArray<TSharedPtr<FString>>&()> GetOptions);


	// Tag list
	TArray<TSharedPtr<FString>> TagItems;
	TSharedPtr<SListView<TSharedPtr<FString>>> TagListView;
};
