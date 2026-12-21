#include "SConversationChoiceRow.h"
#include "ConversationGraphNode.h"
#include "DialogueRunnerComponent.h"
#include "SConversationGraphNode.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Text/SInlineEditableTextBlock.h"


// ==============================================================================
// SConversationChoiceRow Implementation
// ==============================================================================

void SConversationChoiceRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable, UConversationGraphNode* InNode, TSharedPtr<FString> InItem, SConversationGraphNode* InOwnerGraphWidget)
{
    GraphNode = InNode;
    Item = InItem;
    OwnerGraphWidget = InOwnerGraphWidget;

    STableRow<TSharedPtr<FString>>::Construct(STableRow::FArguments(), OwnerTable);

    // Holder for the editable text
    TSharedPtr<SInlineEditableTextBlock> InlineText;

    this->SetContent(
        SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(2)
        [
            SNew(SHorizontalBox)
            
            // 1. Text
            + SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
            [
                SAssignNew(InlineText, SInlineEditableTextBlock)
                .Text(FText::FromString(Item.IsValid() ? *Item : TEXT("")))
                .OnTextCommitted(this, &SConversationChoiceRow::OnLabelCommitted)
                .Style(FAppStyle::Get(), "Graph.Node.NodeTitleInlineEditableText")
            ]

            // 2. Pencil
            + SHorizontalBox::Slot().AutoWidth().Padding(2, 0)
            [
                SNew(SButton)
                .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                .ContentPadding(FMargin(2))
                .OnClicked_Lambda([InlineText]() {
                    if(InlineText.IsValid()){
                        InlineText->EnterEditingMode();
                        FSlateApplication::Get().SetKeyboardFocus(InlineText, EFocusCause::SetDirectly);
                    }
                    return FReply::Handled();
                })
                [
                    SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Edit")).ColorAndOpacity(FSlateColor::UseForeground())
                ]
            ]

            // 3. Target (NOW WORKING because we are in .cpp)
            + SHorizontalBox::Slot().FillWidth(0.3f).Padding(10, 0, 2, 0)
            [
                OwnerGraphWidget->BuildAutoCompleteEntry(
                    FText::FromString("Target..."),
                    GetGotoText().ToString(),
                    [this](const FString& NewVal){ OnGotoCommitted(NewVal); },
                    [this]() -> const TArray<TSharedPtr<FString>>& { return OwnerGraphWidget->GetCachedPageIds(); }
                )
            ]

            // 4. Delete
            + SHorizontalBox::Slot().AutoWidth().Padding(2)
            [
                SNew(SButton).Text(FText::FromString("X")).OnClicked(this, &SConversationChoiceRow::OnDeleteClicked)
            ]
        ]
        
        // Tags area
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SExpandableArea)
            .AreaTitle(FText::FromString("Logic & Tags"))
            .InitiallyCollapsed(true)
            .BodyContent()
            [
                SNew(SVerticalBox)
                + SVerticalBox::Slot().AutoHeight()[ SAssignNew(TagContainer, SVerticalBox) ]
                + SVerticalBox::Slot().AutoHeight().Padding(10, 2, 0, 2)
                [
                    SNew(SButton).Text(FText::FromString("+ Logic")).OnClicked(this, &SConversationChoiceRow::OnAddTagClicked)
                ]
            ]
        ]
    );

    RefreshTagList();
}

FNB_DialogueChoice* SConversationChoiceRow::GetChoicePtr()
{
    if (!GraphNode.IsValid() || !Item.IsValid()) return nullptr;
    int32 Index = OwnerGraphWidget->ChoiceItems.Find(Item);
    if (GraphNode->Choices.IsValidIndex(Index)) return &GraphNode->Choices[Index];
    return nullptr;
}

FText SConversationChoiceRow::GetGotoText() const
{
    // Need const_cast because helper isn't const, or make helper const
    if (auto* Choice = const_cast<SConversationChoiceRow*>(this)->GetChoicePtr())
    {
        if (const FString* Val = Choice->Tags.Find("goto")) return FText::FromString(*Val);
    }
    return FText::GetEmpty();
}

void SConversationChoiceRow::OnLabelCommitted(const FText& NewText, ETextCommit::Type)
{
    if (auto* Choice = GetChoicePtr())
    {
        if(GraphNode.IsValid()) GraphNode->Modify();
        Choice->Text = NewText;
        *Item = NewText.ToString();
    }
}

void SConversationChoiceRow::OnGotoCommitted(const FString& NewText)
{
    if (auto* Choice = GetChoicePtr())
    {
        if(GraphNode.IsValid()) GraphNode->Modify();
        if (NewText.IsEmpty()) Choice->Tags.Remove("goto");
        else Choice->Tags.Add("goto", NewText);
    }
}

FReply SConversationChoiceRow::OnDeleteClicked()
{
    OwnerGraphWidget->RemoveChoiceFromList(Item);
    return FReply::Handled();
}

FReply SConversationChoiceRow::OnAddTagClicked()
{
    if (auto* Choice = GetChoicePtr())
    {
        if(GraphNode.IsValid()) GraphNode->Modify();
        Choice->Tags.Add("Set", "Val=1");
        RefreshTagList();
    }
    return FReply::Handled();
}

void SConversationChoiceRow::RefreshTagList()
{
    TagContainer->ClearChildren();
    FNB_DialogueChoice* Choice = GetChoicePtr();
    if (!Choice) return;

    for (auto It = Choice->Tags.CreateIterator(); It; ++It)
    {
        FName TagKey = It.Key();
        if (TagKey == "goto") continue;
        FString TagValue = It.Value();

        TagContainer->AddSlot().AutoHeight().Padding(10, 2)
        [
            SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(0.4f)
            [
                SNew(SEditableTextBox).Text(FText::FromName(TagKey))
                .OnTextCommitted_Lambda([this, TagKey](const FText& T, ETextCommit::Type){
                    if(auto* C=GetChoicePtr()){ 
                        if(GraphNode.IsValid()) GraphNode->Modify();
                        FString V=C->Tags[TagKey]; C->Tags.Remove(TagKey); C->Tags.Add(FName(*T.ToString()), V); RefreshTagList(); 
                    }
                })
            ]
            + SHorizontalBox::Slot().AutoWidth().Padding(4,0)[ SNew(STextBlock).Text(FText::FromString(":")) ]
            + SHorizontalBox::Slot().FillWidth(0.5f)
            [
                SNew(SEditableTextBox).Text(FText::FromString(TagValue))
                .OnTextCommitted_Lambda([this, TagKey](const FText& T, ETextCommit::Type){
                    if(auto* C=GetChoicePtr()){ 
                        if(GraphNode.IsValid()) GraphNode->Modify();
                        C->Tags.Add(TagKey, T.ToString()); 
                    }
                })
            ]
            + SHorizontalBox::Slot().AutoWidth()
            [
                SNew(SButton).Text(FText::FromString("x"))
                .OnClicked_Lambda([this, TagKey](){
                    if(auto* C=GetChoicePtr()){ 
                        if(GraphNode.IsValid()) GraphNode->Modify();
                        C->Tags.Remove(TagKey); RefreshTagList(); 
                    }
                    return FReply::Handled();
                })
            ]
        ];
    }
}