#pragma once

#include "CoreMinimal.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/SListView.h"

// Forward Declarations
// These allow us to reference these types without including their headers yet.
class SConversationGraphNode;
class UConversationGraphNode;
struct FNB_DialogueChoice; 

/**
 * A custom row widget for the Choice List.
 * Displays: [Text Box] [Target Box] [Delete]
 * Expandable: [Logic Tags]
 */
class SConversationChoiceRow : public STableRow<TSharedPtr<FString>>
{
public:
    SLATE_BEGIN_ARGS(SConversationChoiceRow) {}
    SLATE_END_ARGS()

    /** Constructor: Initializes raw pointers to null for safety */
    SConversationChoiceRow() : OwnerGraphWidget(nullptr) {}

    /** 
     * Constructs the widget.
     * NOTE: The implementation of this function must be in the .cpp file 
     * (SConversationGraphNode.cpp) so it can see the full definition of SConversationGraphNode.
     */
    void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, UConversationGraphNode* InNode, TSharedPtr<FString> InItem, SConversationGraphNode* InOwnerGraphWidget);

private:
    /** Reference to the underlying Graph Node Data */
    TWeakObjectPtr<UConversationGraphNode> GraphNode;

    /** The string item representing this row in the UI list */
    TSharedPtr<FString> Item;

    /** Pointer to the parent widget (to access AutoComplete and Refresh helpers) */
    SConversationGraphNode* OwnerGraphWidget;

    /** The vertical box that holds the list of logic tags */
    TSharedPtr<SVerticalBox> TagContainer;

private:
    // --- Helpers ---

    /** Finds the actual data struct in the Node's array that matches this UI row */
    FNB_DialogueChoice* GetChoicePtr();

    /** Gets the current "goto" tag value for the text box */
    FText GetGotoText() const;

    /** Rebuilds the UI for the logic tags (Requires, Set, etc.) */
    void RefreshTagList();

    // --- Events ---

    void OnLabelCommitted(const FText& NewText, ETextCommit::Type CommitType);
    void OnGotoCommitted(const FString& NewText);
    FReply OnDeleteClicked();
    FReply OnAddTagClicked();
};