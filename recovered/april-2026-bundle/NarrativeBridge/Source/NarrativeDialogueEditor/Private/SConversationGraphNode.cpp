#include "SConversationGraphNode.h"

#include "ConversationGraph.h"
#include "ConversationGraphGlobals.h"
#include "ConversationGraphNode.h"
#include "DialogueRunnerComponent.h"
#include "GameplayTagsManager.h"
#include "SConversationChoiceRow.h"
#include "SConversationGraphPin.h"
#include "SGraphPanel.h"
#include "Styling/AppStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMenuAnchor.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/Text/SInlineEditableTextBlock.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"



void SConversationGraphNode::Construct(const FArguments& InArgs, UConversationGraphNode* InNode)
{
    GraphNode = InNode;

    // Seed speaker options (replace with your source; this is just an example)
    SpeakerOptions.Empty();
    FConversationGlobals::AddSpeaker(TEXT("NPC"));
    FConversationGlobals::AddSpeaker(TEXT("Guard"));
    FConversationGlobals::AddSpeaker(TEXT("Player"));
    FConversationGlobals::AddSpeaker(TEXT("Protagonist"));
    FConversationGlobals::AddSpeaker(TEXT("Antagonist"));
    FConversationGlobals::AddSpeaker(TEXT("Merchant"));
    

        // Setting the Op Options for the Tags Menu UI
        OpOptions.Add(MakeShared<FString>("="));
        OpOptions.Add(MakeShared<FString>("=="));
        OpOptions.Add(MakeShared<FString>("!="));
        OpOptions.Add(MakeShared<FString>(">="));
        OpOptions.Add(MakeShared<FString>("<="));
        OpOptions.Add(MakeShared<FString>(">"));
        OpOptions.Add(MakeShared<FString>("<"));


    // Initialize selected speaker from node
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        const FString Current = Node->Speaker.IsNone() ? FString() : Node->Speaker.ToString();
        if (!Current.IsEmpty())
        {
            SelectedSpeaker = MakeShared<FString>(Current);
        }

        TagItems.Empty();
        for (const auto& Pair : Node->Tags)
        {
            FString KeyValStr = FString::Printf(TEXT("%s=%s"), *Pair.Key.ToString(), *Pair.Value);
    
            // ERROR IS HERE: You probably have "Tag" inside the parentheses below
            TagItems.Add(MakeShared<FString>(KeyValStr)); 
    
            FConversationGlobals::AddTag(Pair.Key.ToString());
        }
    }

    GatherWizardOptions();

    SetCursor(EMouseCursor::CardinalCross);
    UpdateGraphNode();
}



void SConversationGraphNode::UpdateGraphNode()
{
    // 1. Cleanup Old UI
    InputPins.Empty();
    OutputPins.Empty();
    LeftNodeBox.Reset();
    RightNodeBox.Reset();
    ContentArea.Reset();
    
    // 2. Reset Data Sources
    TagItems.Empty();
    ChoiceItems.Empty(); 

    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        // --- Speaker ---
        if (!Node->Speaker.IsNone())
        {
            const FString Current = Node->Speaker.ToString();
            SelectedSpeaker = MakeShared<FString>(Current);
            FConversationGlobals::AddSpeaker(Current);
        }
        if (SpeakerComboBox.IsValid())
        {
            SpeakerComboBox->RefreshOptions();
            SpeakerComboBox->SetSelectedItem(SelectedSpeaker);
        }

        // --- Tags (TMap Fix) ---
        for (const auto& Pair : Node->Tags)
        {
            FString KeyValStr = FString::Printf(TEXT("%s=%s"), *Pair.Key.ToString(), *Pair.Value);
            TagItems.Add(MakeShared<FString>(KeyValStr));
            FConversationGlobals::AddTag(Pair.Key.ToString());
        }
        if (TagListView.IsValid()) TagListView->RequestListRefresh();

        // --- Choices ---
        for (const auto& Choice : Node->Choices)
        {
            ChoiceItems.Add(MakeShared<FString>(Choice.Text.ToString()));
        }
        if (ChoiceListView.IsValid()) ChoiceListView->RequestListRefresh();
    }

    this->ContentScale.Bind(this, &SGraphNode::GetContentScale);
    SetupErrorReporting();

    // -------------------------------------------------------------------------
    // SLATE UI LAYOUT
    // -------------------------------------------------------------------------
    this->GetOrAddSlot(ENodeZone::Center)
    [
        SNew(SHorizontalBox)

        // --- CENTER CONTENT (No Pins) ---
        + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Fill)
        [
            SNew(SOverlay)
            
            // Background
            + SOverlay::Slot()
            [
                SNew(SImage)
                .Image(GetNodeBodyBrush())
                .ColorAndOpacity(this, &SGraphNode::GetNodeBodyColor)
            ]
            
            // Main Stack
            + SOverlay::Slot()
            [
                SAssignNew(ContentArea, SVerticalBox)

                // 1. TITLE BAR
                + SVerticalBox::Slot().AutoHeight()
                [
                    SNew(SBorder)
                    .BorderImage(FAppStyle::GetBrush("Graph.Node.ColorSpill"))
                    .Padding(FMargin(10, 5, 30, 3))
                    .BorderBackgroundColor(this, &SGraphNode::GetNodeTitleColor)
                    [
                        SNew(SInlineEditableTextBlock)
                        .Cursor(EMouseCursor::Hand)
                        .Text(this, &SConversationGraphNode::GetTitleText)
                        .OnTextCommitted(this, &SConversationGraphNode::OnTitleTextCommitted)
                        .IsSelected_Lambda([this]() { return IsNodeSelected(); })
                    ]
                ]

                // 2. SPEAKER SECTION
                + SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
                [
                    SNew(SExpandableArea)
                    .AreaTitle(FText::FromString("Speaker"))
                    .InitiallyCollapsed(true)
                    .BodyContent()
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(SpeakerComboBox, SComboBox<TSharedPtr<FString>>)
                            .OptionsSource(&FConversationGlobals::AllSpeakers)
                            .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : TEXT(""))); })
                            .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type) { 
                                if(Val.IsValid()) {
                                    SelectedSpeaker = Val;
                                    if(auto* N = Cast<UConversationGraphNode>(GraphNode)) { N->Modify(); N->Speaker = FName(**Val); }
                                }
                            })
                            .InitiallySelectedItem(SelectedSpeaker)
                            [
                                SNew(STextBlock).Text_Lambda([this]() { return SelectedSpeaker.IsValid() ? FText::FromString(*SelectedSpeaker) : FText::FromString("Select Speaker"); })
                            ]
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
                        [
                            BuildAutoCompleteEntry(FText::FromString("Or Custom..."), FString(), 
                                [this](const FString& Val) {
                                    if(auto* N = Cast<UConversationGraphNode>(GraphNode)){ N->Modify(); N->Speaker = FName(*Val); }
                                    SelectedSpeaker = MakeShared<FString>(Val);
                                    FConversationGlobals::AddSpeaker(Val);
                                }, 
                                []() -> const TArray<TSharedPtr<FString>>& { return FConversationGlobals::AllSpeakers; }
                            )
                        ]
                    ]
                ]

                // 3. TAGS SECTION
                + SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
                [
                    SNew(SExpandableArea)
                    .AreaTitle(FText::FromString("Tags"))
                    .InitiallyCollapsed(true)
                    .BodyContent()
                    [
                        SNew(SVerticalBox)
                        
                        // Tag List
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(TagListView, SListView<TSharedPtr<FString>>)
                            .ListItemsSource(&TagItems)
                            .OnGenerateRow(this, &SConversationGraphNode::GenerateTagRowWidget)
                        ]
                        
                        // Add Button (Manual)
                        + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
                        [
                            SNew(SHorizontalBox)
                            + SHorizontalBox::Slot().AutoWidth()
                            [
                                SNew(SButton).Text(FText::FromString("Add")).OnClicked(this, &SConversationGraphNode::OnAddTagButtonClicked)
                            ]
                        ]

                        // --- TAG BUILDER WIZARD ---
                        + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
                        [
                            SNew(SExpandableArea)
                            .AreaTitle(FText::FromString("Tag Builder Wizard"))
                            .InitiallyCollapsed(true)
                            .BorderBackgroundColor(FLinearColor(0.1f, 0.1f, 0.1f, 0.5f))
                            .BodyContent()
                            [
                                SNew(SVerticalBox)
                                
                                // A. MODE TABS (Variable vs Quest)
                                + SVerticalBox::Slot().AutoHeight().Padding(2)
                                [
                                    SNew(SHorizontalBox)
                                    + SHorizontalBox::Slot().FillWidth(0.5f)
                                    [
                                        SNew(SCheckBox)
                                        .Style(FAppStyle::Get(), "RadioButton")
                                        .IsChecked_Lambda([this](){ return Wiz_SelectedType && *Wiz_SelectedType == "Variable" ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                                        .OnCheckStateChanged_Lambda([this](ECheckBoxState S){ if(S==ECheckBoxState::Checked) Wiz_SelectedType = MakeShared<FString>("Variable"); })
                                        [ SNew(STextBlock).Text(FText::FromString("Variable Logic")) ]
                                    ]
                                    + SHorizontalBox::Slot().FillWidth(0.5f)
                                    [
                                        SNew(SCheckBox)
                                        .Style(FAppStyle::Get(), "RadioButton")
                                        .IsChecked_Lambda([this](){ return Wiz_SelectedType && *Wiz_SelectedType == "Quest" ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                                        .OnCheckStateChanged_Lambda([this](ECheckBoxState S){ if(S==ECheckBoxState::Checked) Wiz_SelectedType = MakeShared<FString>("Quest"); })
                                        [ SNew(STextBlock).Text(FText::FromString("Quest Logic")) ]
                                    ]
                                ]

                                // B. SWITCHER (Changes content based on Mode)
                                + SVerticalBox::Slot().AutoHeight().Padding(2)
                                [
                                    SNew(SWidgetSwitcher)
                                    .WidgetIndex_Lambda([this]() { return (Wiz_SelectedType && *Wiz_SelectedType == "Quest") ? 1 : 0; })
                                    
                                    // --- SLOT 0: VARIABLE WIZARD ---
                                    + SWidgetSwitcher::Slot()
                                    [
                                        SNew(SVerticalBox)
                                        + SVerticalBox::Slot().AutoHeight().Padding(2)
                                        [
                                            SNew(SHorizontalBox)
                                            // Command (Set/Require)
                                            + SHorizontalBox::Slot().AutoWidth()
                                            [
                                                SNew(SComboBox<TSharedPtr<FString>>)
                                                .OptionsSource(&WizardCommands)
                                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> It){ return SNew(STextBlock).Text(FText::FromString(*It)); })
                                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type){ Wiz_SelectedCmd = Val; })
                                                .InitiallySelectedItem(WizardCommands[0])
                                                [ SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(Wiz_SelectedCmd.IsValid() ? *Wiz_SelectedCmd : "Set"); }) ]
                                            ]
                                            // Variable Name (AutoComplete)
                                            + SHorizontalBox::Slot().FillWidth(1.f).Padding(4, 0)
                                            [
                                                BuildAutoCompleteEntry(FText::FromString("Variable Name..."), Wiz_CurrentKey, 
                                                    [this](const FString& Val){ Wiz_CurrentKey = Val; },
                                                    [this]() -> const TArray<TSharedPtr<FString>>& { return WizardVarNames; })
                                            ]
                                        ]
                                        + SVerticalBox::Slot().AutoHeight().Padding(2)
                                        [
                                            SNew(SHorizontalBox)
                                            // Operator
                                            + SHorizontalBox::Slot().AutoWidth()
                                            [
                                                SNew(SComboBox<TSharedPtr<FString>>)
                                                .OptionsSource(&OpOptions)
                                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> It){ return SNew(STextBlock).Text(FText::FromString(*It)); })
                                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type){ Wiz_SelectedOp = Val; })
                                                .InitiallySelectedItem(OpOptions[0])
                                                [ SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(Wiz_SelectedOp.IsValid() ? *Wiz_SelectedOp : "="); }) ]
                                            ]
                                            // Value
                                            + SHorizontalBox::Slot().FillWidth(1.f).Padding(4, 0)
                                            [
                                                SNew(SEditableTextBox)
                                                .HintText(FText::FromString("Value (true, 50, etc)"))
                                                .OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type){ Wiz_CurrentValue = T.ToString(); })
                                            ]
                                        ]
                                    ]

                                    // --- SLOT 1: QUEST WIZARD ---
                                    + SWidgetSwitcher::Slot()
                                    [
                                        SNew(SVerticalBox)
                                        + SVerticalBox::Slot().AutoHeight().Padding(2)
                                        [
                                            SNew(SHorizontalBox)
                                            // Action (Start/Complete/Require)
                                            + SHorizontalBox::Slot().AutoWidth()
                                            [
                                                SNew(SComboBox<TSharedPtr<FString>>)
                                                .OptionsSource(&WizardQuestCmds)
                                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> It){ return SNew(STextBlock).Text(FText::FromString(*It)); })
                                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type){ Wiz_SelectedCmd = Val; })
                                                [ SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(Wiz_SelectedCmd.IsValid() ? *Wiz_SelectedCmd : "Select Action"); }) ]
                                            ]
                                            // Quest ID (AutoComplete)
                                            + SHorizontalBox::Slot().FillWidth(1.f).Padding(4, 0)
                                            [
                                                BuildAutoCompleteEntry(FText::FromString("Quest ID..."), Wiz_CurrentKey, 
                                                    [this](const FString& Val){ Wiz_CurrentKey = Val; },
                                                    [this]() -> const TArray<TSharedPtr<FString>>& { return WizardQuestIDs; })
                                            ]
                                        ]
                                        // Condition Row (Only visible if "Require State" is selected)
                                        + SVerticalBox::Slot().AutoHeight().Padding(2)
                                        [
                                            SNew(SHorizontalBox)
                                            .Visibility_Lambda([this]() { 
                                                return (Wiz_SelectedCmd.IsValid() && *Wiz_SelectedCmd == "Require State") ? EVisibility::Visible : EVisibility::Collapsed; 
                                            })
                                            + SHorizontalBox::Slot().AutoWidth()
                                            [
                                                SNew(STextBlock).Text(FText::FromString("Must match: "))
                                            ]
                                            + SHorizontalBox::Slot().FillWidth(1.f).Padding(4, 0)
                                            [
                                                SNew(SComboBox<TSharedPtr<FString>>)
                                                .OptionsSource(&WizardQuestStates)
                                                .OnGenerateWidget_Lambda([](TSharedPtr<FString> It){ return SNew(STextBlock).Text(FText::FromString(*It)); })
                                                .OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type){ Wiz_SelectedQuestState = Val; })
                                                [ SNew(STextBlock).Text_Lambda([this](){ return FText::FromString(Wiz_SelectedQuestState.IsValid() ? *Wiz_SelectedQuestState : "Started"); }) ]
                                            ]
                                        ]
                                    ]
                                ]

                                // C. INSERT BUTTON
                                + SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 2)
                                [
                                    SNew(SButton)
                                    .HAlign(HAlign_Center)
                                    .Text(FText::FromString("Insert Generated Tag"))
                                    .OnClicked(this, &SConversationGraphNode::OnWizardAddClicked)
                                ]
                            ]
                        ]
                    ]
                ]

                // 4. CHOICES SECTION
                + SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
                [
                    SNew(SExpandableArea)
                    .AreaTitle(FText::FromString("Choices"))
                    .InitiallyCollapsed(true)
                    .BodyContent()
                    [
                        SNew(SVerticalBox)
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(ChoiceListView, SListView<TSharedPtr<FString>>)
                            .ListItemsSource(&ChoiceItems)
                            .OnGenerateRow(this, &SConversationGraphNode::GenerateChoiceRowWidget)
                        ]
                        + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
                        [
                            SNew(SButton).Text(FText::FromString("Add Choice")).OnClicked(this, &SConversationGraphNode::OnAddChoiceButtonClicked)
                        ]
                    ]
                ]

                // 5. DIALOGUE TEXT
                + SVerticalBox::Slot().AutoHeight().Padding(FMargin(8.f, 4.f))
                [
                    SNew(SScrollBox)
                    .Orientation(Orient_Vertical)
                    + SScrollBox::Slot()
                    [
                        SNew(SBox)
                        .WidthOverride(260.f)
                        .MaxDesiredHeight(120.f)
                        [
                            SNew(SMultiLineEditableTextBox)
                            .AllowMultiLine(true)
                            .AutoWrapText(true)
                            .Padding(4.f)
                            .Text_Lambda([this]() {
                                if (auto* Node = Cast<UConversationGraphNode>(GraphNode)) return FText::FromString(Node->DialogueText);
                                return FText();
                            })
                            .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type) {
                                if (auto* Node = Cast<UConversationGraphNode>(GraphNode)) {
                                    Node->Modify();
                                    Node->DialogueText = NewText.ToString();
                                }
                            })
                        ]
                    ]
                ]
            ]
        ]
    ];

    // NOTE: CreatePinWidgets() intentionally removed.
}



FReply SConversationGraphNode::OnWizardAddClicked()
{
    if (!Wiz_SelectedType.IsValid()) Wiz_SelectedType = MakeShared<FString>("Variable");
    
    FString KeyToAdd;
    FString ValueToAdd;

    if (*Wiz_SelectedType == "Variable")
    {
        // Format: Key="set", Value="Name=Value"
        // Format: Key="require", Value="Name>=Value"
        if (!Wiz_SelectedCmd.IsValid() || Wiz_CurrentKey.IsEmpty()) return FReply::Handled();

        KeyToAdd = *Wiz_SelectedCmd; // "set" or "require"
        
        // Construct condition
        FString Op = Wiz_SelectedOp.IsValid() ? *Wiz_SelectedOp : TEXT("=");
        ValueToAdd = FString::Printf(TEXT("%s%s%s"), *Wiz_CurrentKey, *Op, *Wiz_CurrentValue);
    }
    else // Quest
    {
        if (!Wiz_SelectedCmd.IsValid() || Wiz_CurrentKey.IsEmpty()) return FReply::Handled();

        if (*Wiz_SelectedCmd == "Require State")
        {
            KeyToAdd = "require";
            // Format: QuestState_QuestID == State
            FString State = Wiz_SelectedQuestState.IsValid() ? *Wiz_SelectedQuestState : TEXT("Started");
            ValueToAdd = FString::Printf(TEXT("QuestState_%s==%s"), *Wiz_CurrentKey, *State);
        }
        else
        {
            // Format: Key="QuestStart", Value="QuestID"
            KeyToAdd = *Wiz_SelectedCmd;
            ValueToAdd = Wiz_CurrentKey;
        }
    }

    // Apply to Node
    AddTag(KeyToAdd); // Adds key with empty value
    // Now set the value correctly using the Map logic
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        // Remove the empty one we just added via AddTag to prevent dupe logic, or just set it
        if(Node->Tags.Contains(FName(*KeyToAdd)))
        {
            Node->Tags[FName(*KeyToAdd)] = ValueToAdd;
        }
        else
        {
            Node->Tags.Add(FName(*KeyToAdd), ValueToAdd);
        }
    }

    // Force Refresh
    UpdateGraphNode(); 
    return FReply::Handled();
}



TSharedRef<ITableRow> SConversationGraphNode::GenerateChoiceRowWidget(TSharedPtr<FString> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
    return SNew(SConversationChoiceRow, OwnerTable, Cast<UConversationGraphNode>(GraphNode), InItem, this);
}


void SConversationGraphNode::RemoveChoiceFromList(TSharedPtr<FString> ItemToRemove)
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        int32 Index = ChoiceItems.Find(ItemToRemove);
        if (Node->Choices.IsValidIndex(Index))
        {
            Node->Choices.RemoveAt(Index);
        }
    }
    ChoiceItems.Remove(ItemToRemove);
    if (ChoiceListView.IsValid())
    {
        ChoiceListView->RequestListRefresh();
    }
}


FReply SConversationGraphNode::OnAddChoiceButtonClicked()
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        
        // Add new data to Node
        FNB_DialogueChoice NewChoice;
        NewChoice.Text = FText::FromString(TEXT("New Option"));
        Node->Choices.Add(NewChoice);

        // Add to UI List
        ChoiceItems.Add(MakeShared<FString>(NewChoice.Text.ToString()));

        if (ChoiceListView.IsValid())
        {
            ChoiceListView->RequestListRefresh();
        }
    }
    return FReply::Handled();
}

const TArray<TSharedPtr<FString>>& SConversationGraphNode::GetCachedPageIds()
{
    // 1. Clear the old list so we don't have duplicates or stale names
    CachedPageIds.Empty();

    // 2. Safety Check
    if (GraphNode && GraphNode->GetGraph())
    {
        // 3. Iterate over every node currently in the graph
        for (UEdGraphNode* Node : GraphNode->GetGraph()->Nodes)
        {
            // 4. Cast to see if it's one of our conversation nodes
            if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
            {
                // 5. Add to the list
                // (Optional: ConvNode != GraphNode check prevents linking to self)
                if (ConvNode != GraphNode)
                {
                    CachedPageIds.Add(MakeShared<FString>(ConvNode->PageId.ToString()));
                }
            }
        }
    }

    return CachedPageIds;
}


void SConversationGraphNode::MoveTo(const FVector2D& NewPosition, FNodeSet& NodeFilter, bool bMarkDirty)
{
    // Call the base class with the new boolean
    SGraphNode::MoveTo(NewPosition, NodeFilter, bMarkDirty);

    if (UConversationGraphNode* MyNode = Cast<UConversationGraphNode>(GraphNode))
    {
        // ... your existing logic ...
        MyNode->Modify();
        MyNode->NodePosX = NewPosition.X;
        MyNode->NodePosY = NewPosition.Y;
    }
}


FText SConversationGraphNode::GetTitleText() const
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
        return FText::FromName(Node->PageId);

    return FText::FromString(TEXT("Conversation Node"));
}


void SConversationGraphNode::OnTitleTextCommitted(const FText& NewText, ETextCommit::Type CommitType)
{
    UConversationGraphNode* MyNode = Cast<UConversationGraphNode>(GraphNode);
    if (!MyNode) return;

    FString NewNameStr = NewText.ToString();
    FName NewName(*NewNameStr);
    
    // Safety: Don't rename if name hasn't changed
    if (MyNode->PageId == NewName) return;

    // ▼▼▼ CALL THE EDITOR VIA THE GRAPH ▼▼▼
    if (UConversationGraph* MyGraph = Cast<UConversationGraph>(MyNode->GetGraph()))
    {
        // This sends the signal up to FConversationAssetEditor::RequestRenameNode
        MyGraph->OnRenameNodeRequest.ExecuteIfBound(MyNode, NewName);
    }
}


FText SConversationGraphNode::GetSpeakerText() const
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        if (!Node->Speaker.IsNone())
        {
            return FText::FromName(Node->Speaker);
        }
    }
    return FText::FromString(TEXT("Speaker"));
}



bool SConversationGraphNode::IsNodeSelected() const
{
    if (!GraphNode)
        return false;

    TSharedPtr<SGraphPanel> Panel = GetOwnerPanel();
    if (!Panel.IsValid())
        return false;

    return Panel->SelectionManager.IsNodeSelected(GraphNode);
}



// SAFE VERSION FOR TARRAY<FSTRING>
// This assumes strings are stored as "Key=Value" or just "Key"
TSharedRef<ITableRow> SConversationGraphNode::GenerateTagRowWidget(TSharedPtr<FString> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
    // 1. Parse "Key=Value"
    FString FullStr = InItem.IsValid() ? *InItem : TEXT("");
    FString KeyStr, ValStr;
    
    // Split once. Everything after the first = is the Value.
    if (!FullStr.Split("=", &KeyStr, &ValStr)) 
    { 
        KeyStr = FullStr; 
        ValStr = ""; 
    }

    return SNew(STableRow<TSharedPtr<FString>>, OwnerTable)
    [
        SNew(SHorizontalBox)

        // 1. KEY (e.g. "require")
        + SHorizontalBox::Slot().FillWidth(0.3f).Padding(2, 0)
        [
            SNew(SEditableTextBox)
            .Text(FText::FromString(KeyStr))
            .HintText(FText::FromString("Command"))
            .OnTextCommitted_Lambda([this, InItem, ValStr](const FText& NewText, ETextCommit::Type)
            {
                if (!InItem.IsValid()) return;
                FString NewKey = NewText.ToString();
                if (NewKey.IsEmpty()) return;

                // Auto-Capitalization Polish
                if (NewKey.Equals("require", ESearchCase::IgnoreCase)) NewKey = "Require";
                else if (NewKey.Equals("set", ESearchCase::IgnoreCase)) NewKey = "Set";
                else if (NewKey.Equals("queststart", ESearchCase::IgnoreCase)) NewKey = "QuestStart";
                // ... etc

                FString NewFull = ValStr.IsEmpty() ? NewKey : (NewKey + "=" + ValStr);

                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                {
                    Node->Modify();
                    // Map Logic: Remove old key, add new key with same value
                    // We re-parse InItem here to be safe
                    FString OldKey, OldVal;
                    if(!InItem->Split("=", &OldKey, &OldVal)) OldKey = *InItem;
                    
                    if (Node->Tags.Contains(FName(*OldKey)))
                    {
                        FString ExistingVal = Node->Tags[FName(*OldKey)];
                        Node->Tags.Remove(FName(*OldKey));
                        Node->Tags.Add(FName(*NewKey), ExistingVal);
                    }
                    else
                    {
                        Node->Tags.Add(FName(*NewKey), ValStr);
                    }
                }
                *InItem = NewFull;
            })
        ]

        // 2. OPEN BRACKET " { "
        + SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
        .VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Text(FText::FromString("{"))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
            .ColorAndOpacity(FSlateColor(FLinearColor::Gray))
        ]

        // 3. VALUE (e.g. "QuestState_Ring==None")
        + SHorizontalBox::Slot().FillWidth(0.7f).Padding(2, 0)
        [
            SNew(SEditableTextBox)
            .Text(FText::FromString(ValStr))
            .HintText(FText::FromString("Condition / Parameter"))
            .OnTextCommitted_Lambda([this, InItem, KeyStr](const FText& NewText, ETextCommit::Type)
            {
                if (!InItem.IsValid()) return;
                FString NewFull = KeyStr + "=" + NewText.ToString();

                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                {
                    Node->Modify();
                    // Map Logic: Update value for key
                    Node->Tags.Add(FName(*KeyStr), NewText.ToString());
                }
                *InItem = NewFull;
            })
        ]

        // 4. CLOSE BRACKET " } "
        + SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
        .VAlign(VAlign_Center)
        [
            SNew(STextBlock)
            .Text(FText::FromString("}"))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
            .ColorAndOpacity(FSlateColor(FLinearColor::Gray))
        ]

        // 5. DELETE
        + SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
        [
            SNew(SButton)
            .ButtonStyle(FAppStyle::Get(), "SimpleButton")
            .ContentPadding(FMargin(2))
            .OnClicked_Lambda([this, InItem]()
            {
                FString K, V;
                if(!InItem->Split("=", &K, &V)) K = *InItem;

                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                {
                    Node->Modify();
                    Node->Tags.Remove(FName(*K));
                }
                TagItems.Remove(InItem);
                if (TagListView.IsValid()) TagListView->RequestListRefresh();
                return FReply::Handled();
            })
            [
                SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1, 0.5, 0.5, 0.5)))
            ]
        ]
    ];
}


TSharedRef<SWidget> SConversationGraphNode::BuildAutoCompleteEntry(
    const FText& Hint,
    const FString& InitialValue, // <--- New Argument
    TFunction<void(const FString&)> OnCommit,
    TFunction<const TArray<TSharedPtr<FString>>&()> GetOptions)
{
    TSharedPtr<TArray<TSharedPtr<FString>>> Filtered = MakeShared<TArray<TSharedPtr<FString>>>();
    TSharedPtr<SEditableTextBox> TextBox;
    TWeakPtr<SEditableTextBox> WeakTextBox;
    TSharedPtr<SListView<TSharedPtr<FString>>> SuggestList;
    TWeakPtr<SListView<TSharedPtr<FString>>> WeakSuggestList;
    TSharedPtr<SMenuAnchor> Anchor;

    // Helper to filter the list based on text input
    auto RefreshFilter = [Filtered, GetOptions, WeakTextBox, WeakSuggestList]()
    {
        Filtered->Empty();

        const TSharedPtr<SEditableTextBox> PinnedTextBox = WeakTextBox.Pin();
        const FString Prefix = PinnedTextBox.IsValid() ? PinnedTextBox->GetText().ToString() : FString();

        for (const TSharedPtr<FString>& Opt : GetOptions())
        {
            if (!Opt.IsValid()) continue;
            // Case insensitive contains or starts-with check
            if (Prefix.IsEmpty() || Opt->StartsWith(Prefix, ESearchCase::IgnoreCase))
            {
                Filtered->Add(Opt);
            }
        }

        if (const TSharedPtr<SListView<TSharedPtr<FString>>> PinnedList = WeakSuggestList.Pin(); PinnedList.IsValid())
        {
            PinnedList->RequestListRefresh();
        }
    };

    return SAssignNew(Anchor, SMenuAnchor)
    .Placement(MenuPlacement_BelowAnchor)
    .UseApplicationMenuStack(true)
    .MenuContent(
        SAssignNew(SuggestList, SListView<TSharedPtr<FString>>)
        .ListItemsSource(Filtered.Get())
        .OnGenerateRow_Lambda([Filtered](TSharedPtr<FString> Item, const TSharedRef<STableViewBase>& Owner)
        {
            return SNew(STableRow<TSharedPtr<FString>>, Owner)
            [
                SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : TEXT("")))
            ];
        })
        .OnSelectionChanged_Lambda([Anchor, WeakTextBox, OnCommit](TSharedPtr<FString> Item, ESelectInfo::Type)
        {
            if (Anchor.IsValid())
            {
                Anchor->SetIsOpen(false);
            }

            const TSharedPtr<SEditableTextBox> PinnedTextBox = WeakTextBox.Pin();
            if (Item.IsValid() && PinnedTextBox.IsValid())
            {
                PinnedTextBox->SetText(FText::FromString(*Item));
                OnCommit(*Item);
            }
        })
        .SelectionMode(ESelectionMode::Single)
    )
    [
        SAssignNew(TextBox, SEditableTextBox)
        .HintText(Hint)
        .Text(FText::FromString(InitialValue)) // <--- Apply Initial Value Here
        .OnTextChanged_Lambda([Anchor, RefreshFilter, Filtered](const FText& NewText)
        {
            RefreshFilter();

            if (Anchor.IsValid())
            {
                // Only open the menu if the user typed something and we have matches,
                // or if they cleared it and we want to show options (optional).
                if (Filtered->Num() > 0 && !NewText.IsEmpty())
                {
                    Anchor->SetIsOpen(true);
                }
                else
                {
                    Anchor->SetIsOpen(false);
                }
            }
        })
        .OnTextCommitted_Lambda([Anchor, OnCommit](const FText& NewText, ETextCommit::Type)
        {
            if (Anchor.IsValid())
            {
                Anchor->SetIsOpen(false);
            }
            OnCommit(NewText.ToString());
        })
    ];

    WeakTextBox = TextBox;
    WeakSuggestList = SuggestList;

    // Do NOT call RefreshFilter() immediately if you don't want the menu to pop open on spawn.
    // However, if you want the internal list ready, you can call it, but ensure SetIsOpen checks the text length.
    RefreshFilter();

    return Anchor.ToSharedRef();
}

void SConversationGraphNode::GatherWizardOptions()
{
    // 1. Reset Lists
    WizardVarNames.Empty();
    WizardQuestIDs.Empty();
    
    // 2. Initialize Static Options (if empty)
    if (WizardCommands.Num() == 0)
    {
        WizardCommands.Add(MakeShared<FString>("set"));
        WizardCommands.Add(MakeShared<FString>("require"));
        
        WizardQuestCmds.Add(MakeShared<FString>("QuestStart"));
        WizardQuestCmds.Add(MakeShared<FString>("QuestComplete"));
        WizardQuestCmds.Add(MakeShared<FString>("QuestFail"));
        WizardQuestCmds.Add(MakeShared<FString>("QuestAbandon"));
        WizardQuestCmds.Add(MakeShared<FString>("Require State")); // Special logic for checking

        WizardQuestStates.Add(MakeShared<FString>("None"));
        WizardQuestStates.Add(MakeShared<FString>("Started"));
        WizardQuestStates.Add(MakeShared<FString>("Completed"));
        WizardQuestStates.Add(MakeShared<FString>("Failed"));
        WizardQuestStates.Add(MakeShared<FString>("Abandoned"));
    }

    // 3. Scan Graph for existing Keys
    TSet<FString> FoundVars;
    TSet<FString> FoundQuests;

    if (GraphNode && GraphNode->GetGraph())
    {
        for (UEdGraphNode* Node : GraphNode->GetGraph()->Nodes)
        {
            if (auto* ConvNode = Cast<UConversationGraphNode>(Node))
            {
                // Scan Tags
                for (const auto& Pair : ConvNode->Tags)
                {
                    FString Key = Pair.Key.ToString();
                    FString LowKey = Key.ToLower();

                    if (LowKey.StartsWith("quest")) FoundQuests.Add(Pair.Value); // Value is ID
                    else if (LowKey == "set") 
                    {
                        // set: Key=Value -> Extract Key
                        FString LHS, RHS;
                        if(Pair.Value.Split("=", &LHS, &RHS)) FoundVars.Add(LHS);
                    }
                }
            }
        }
    }

    // 4. Populate Arrays
    for (const FString& S : FoundVars) WizardVarNames.Add(MakeShared<FString>(S));
    for (const FString& S : FoundQuests) WizardQuestIDs.Add(MakeShared<FString>(S));

    // Default Selections if null
    if (!Wiz_SelectedCmd.IsValid()) Wiz_SelectedCmd = WizardCommands[0]; 
    if (!Wiz_SelectedOp.IsValid()) Wiz_SelectedOp = OpOptions[0]; // Reuse existing OpOptions
    if (!Wiz_SelectedQuestState.IsValid()) Wiz_SelectedQuestState = WizardQuestStates[1]; // Started
}




FReply SConversationGraphNode::OnAddTagButtonClicked()
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        
        // Find a unique key name
        FString NewKey = "NewTag";
        if (Node->Tags.Contains(FName(*NewKey)))
        {
            int32 Idx = 1;
            while (Node->Tags.Contains(FName(*FString::Printf(TEXT("NewTag%d"), Idx))))
            {
                Idx++;
            }
            NewKey = FString::Printf(TEXT("NewTag%d"), Idx);
        }

        // Add to Map
        Node->Tags.Add(FName(*NewKey), TEXT(""));
        
        // Add to UI
        TagItems.Add(MakeShared<FString>(NewKey + "="));
        
        if (TagListView.IsValid())
        {
            TagListView->RequestListRefresh();
        }
    }
    return FReply::Handled();
}



void SConversationGraphNode::AddTag(const FString& NewTag)
{
    if (NewTag.IsEmpty())
    {
        return;
    }

    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();

        // Convert string to Name for the Key
        FName TagKey(*NewTag);

        // Check if Key exists in Map
        if (!Node->Tags.Contains(TagKey))
        {
            // Add Key with empty Value
            Node->Tags.Add(TagKey, TEXT(""));

            // Add to UI List formatted as "Key=" so the row widget parses it correctly
            TagItems.Add(MakeShared<FString>(NewTag + TEXT("=")));
        }
    }
}




TSharedPtr<SGraphPin> CreatePinWidget(UEdGraphPin* Pin)
{
    // Keep your custom pin widget type
    return SNew(SConversationGraphPin, Pin);
}

void SConversationGraphNode::CreatePinWidgets()
{
    InputPins.Empty();
    OutputPins.Empty();

    if (!GraphNode)
    {
        return;
    }

    // Mirror the engine's SGraphNode::CreatePinWidgets, but use our CreatePinWidget
    for (UEdGraphPin* CurPin : GraphNode->Pins)
    {
        if (!ensureMsgf(
                CurPin->GetOuter() == GraphNode,
                TEXT("Conversation node has pin with wrong outer; skipping")))
        {
            continue;
        }

        // Respect pin-visibility rules (hide advanced/unused, etc.)
        const bool bShowPin = ShouldPinBeHidden(CurPin);
        /*if (!bShowPin)
        {
            continue;
        }*/

        TSharedPtr<SGraphPin> NewPin = CreatePinWidget(CurPin);
        check(NewPin.IsValid());

        // This will put the pin into LeftNodeBox / RightNodeBox and InputPins/OutputPins
        this->AddPin(NewPin.ToSharedRef());
    }
}


void SConversationGraphNode::OnSpeakerChanged(
    TSharedPtr<FString> NewSelection,
    ESelectInfo::Type SelectInfo)
{
    if (!NewSelection.IsValid())
    {
        return;
    }

    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        Node->Speaker = FName(**NewSelection);
    }
}



FText SConversationGraphNode::GetDialogueText() const
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
        return FText::FromString(Node->DialogueText);

    return FText::GetEmpty();
}

void SConversationGraphNode::OnDialogueTextCommitted(const FText& NewText, ETextCommit::Type)
{
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify(); // makes undo/redo work
        Node->DialogueText = NewText.ToString();
    }
}


void SConversationGraphNode::AddPin(const TSharedRef<SGraphPin>& PinToAdd)
{
    PinToAdd->SetOwner(SharedThis(this));

    if (PinToAdd->GetPinObj()->Direction == EGPD_Input)
    {
        InputPins.Add(PinToAdd);

        if (LeftNodeBox.IsValid())
        {
            LeftNodeBox->AddSlot()
            .AutoHeight()
            [
                PinToAdd
            ];
        }
    }
    else // EGPD_Output
    {
        OutputPins.Add(PinToAdd);

        if (RightNodeBox.IsValid())
        {
            RightNodeBox->AddSlot()
            .AutoHeight()
            [
                PinToAdd
            ];
        }
    }
}

