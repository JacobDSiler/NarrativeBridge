#include "SConversationGraphNode.h"

#include "ConversationGraphGlobals.h"
#include "ConversationGraphNode.h"
#include "GameplayTagsManager.h"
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


    // Initialize selected speaker from node
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        const FString Current = Node->Speaker.IsNone() ? FString() : Node->Speaker.ToString();
        if (!Current.IsEmpty())
        {
            SelectedSpeaker = MakeShared<FString>(Current);
        }
        // else
        // {
        //     SelectedSpeaker.Reset();
        // }

        TagItems.Empty();
        for (const FString& ATag : Node->Tags)
        {
            TagItems.Add(MakeShared<FString>(ATag));
        }
    }



    SetCursor(EMouseCursor::CardinalCross);
    UpdateGraphNode();
}



void SConversationGraphNode::UpdateGraphNode()
{
    InputPins.Empty();
    OutputPins.Empty();

    LeftNodeBox.Reset();
    RightNodeBox.Reset();
    ContentArea.Reset();
    TagItems.Empty();

    // Update Global Auto Complete Lists From the Node Lists Present
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        // Speaker
        if (!Node->Speaker.IsNone())
        {
            const FString Current = Node->Speaker.ToString();
            SelectedSpeaker = MakeShared<FString>(Current);
            FConversationGlobals::AddSpeaker(Current);
        }

        // Refresh the speaker Options
        if (SpeakerComboBox.IsValid())
        {
            SpeakerComboBox->RefreshOptions();
            SpeakerComboBox->SetSelectedItem(SelectedSpeaker);
        }

        // Tags
        TagItems.Empty(); // Empty the current tags to prepare for Tag List population
        for (const FString& ATag : Node->Tags)
        {
            TagItems.Add(MakeShared<FString>(ATag));
            FConversationGlobals::AddTag(ATag);
        }

        // Refresh the Tag Options
        if (TagListView.IsValid())
        {
            TagListView->RequestListRefresh();
        }

    }


    // Get the currently selected Speaker from the speaker dropdown.
    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        // Current speaker
        const FString Current = Node->Speaker.IsNone() ? FString() : Node->Speaker.ToString();
        if (!Current.IsEmpty())
        {
            SelectedSpeaker = MakeShared<FString>(Current);

            // Ensure it's in the options list
            bool bExists = false;
            for (const auto& Opt : SpeakerOptions)
            {
                if (Opt.IsValid() && *Opt == Current)
                {
                    bExists = true;
                    break;
                }
            }
            if (!bExists)
            {
                SpeakerOptions.Add(SelectedSpeaker);
            }
        }
        
    }


    this->ContentScale.Bind(this, &SGraphNode::GetContentScale);
    SetupErrorReporting();

    this->GetOrAddSlot(ENodeZone::Center)
    [
        SNew(SHorizontalBox)

        // Left pins
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill)
        [
            SAssignNew(LeftNodeBox, SVerticalBox)
        ]

        // Node content
        + SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Fill)
        [
            SNew(SOverlay)

            + SOverlay::Slot()
            [
                SNew(SImage)
                .Image(GetNodeBodyBrush())
                .ColorAndOpacity(this, &SGraphNode::GetNodeBodyColor)
            ]

            + SOverlay::Slot()
            [
                SAssignNew(ContentArea, SVerticalBox)

                // Title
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

                // Speaker (collapsible)
                + SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
                [
                    SNew(SExpandableArea)
                    .Cursor(EMouseCursor::Hand)
                    .AreaTitle(FText::FromString("Speaker"))
                    .InitiallyCollapsed(true)
                    .BodyContent()
                    [
                        SNew(SVerticalBox)

                        // Preset dropdown
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(SpeakerComboBox, SComboBox<TSharedPtr<FString>>)
                            .Cursor(EMouseCursor::Hand)
                            .OptionsSource(&FConversationGlobals::AllSpeakers)
                            .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
                            {
                                return SNew(STextBlock).Text(FText::FromString(Item.IsValid() ? *Item : TEXT("")));
                            })
                            .OnSelectionChanged_Lambda([this](TSharedPtr<FString> NewSelection, ESelectInfo::Type)
                            {
                                if (!NewSelection.IsValid())
                                {
                                    return;
                                }
                                SelectedSpeaker = NewSelection;

                                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                                {
                                    Node->Modify();
                                    Node->Speaker = FName(**NewSelection);
                                }
                            })
                            .InitiallySelectedItem(SelectedSpeaker)
                            [
                                SNew(STextBlock)
                                .Text_Lambda([this]()
                                {
                                    return SelectedSpeaker.IsValid()
                                               ? FText::FromString(*SelectedSpeaker)
                                               : FText::FromString(TEXT("Select speaker"));
                                })
                            ]
                        ]

                        // Custom entry with auto-complete
                        + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
                        [
                            // Speaker field
                            BuildAutoCompleteEntry(
                                FText::FromString("Or enter custom speaker"),
                                [this](const FString& NewValue)
                                {
                                    if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                                    {
                                        Node->Modify();
                                        Node->Speaker = FName(*NewValue);
                                    }
                                    SelectedSpeaker = MakeShared<FString>(NewValue);
                                    FConversationGlobals::AddSpeaker(NewValue);
                                    if (SpeakerComboBox.IsValid())
                                    {
                                        SpeakerComboBox->RefreshOptions();
                                        SpeakerComboBox->SetSelectedItem(SelectedSpeaker);
                                    }

                                },
                                []() -> const TArray<TSharedPtr<FString>>& { return FConversationGlobals::AllSpeakers; }
                            )
                        ]
                    ]
                ]

                // Tags (collapsible)
                + SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
                [
                    SNew(SExpandableArea)
                    .Cursor(EMouseCursor::Hand)
                    .AreaTitle(FText::FromString("Tags"))
                    .InitiallyCollapsed(true)
                    .BodyContent()
                    [
                        SNew(SVerticalBox)

                        // Existing tags list
                        + SVerticalBox::Slot().AutoHeight()
                        [
                            SAssignNew(TagListView, SListView<TSharedPtr<FString>>)
                            .ListItemsSource(&FConversationGlobals::AllTags)
                            .OnGenerateRow(this, &SConversationGraphNode::GenerateTagRowWidget)
                        ]

                        // Add tag row: button + auto-complete entry
                        + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)
                        [
                            SNew(SHorizontalBox)

                            + SHorizontalBox::Slot().AutoWidth()
                            [
                                SNew(SButton)
                                .Cursor(EMouseCursor::Hand)
                                .Text(FText::FromString("Add Tag"))
                                .OnClicked(this, &SConversationGraphNode::OnAddTagButtonClicked)
                            ]

                            + SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f)
                            [
                                // Tag field
                                BuildAutoCompleteEntry(
                                    FText::FromString("New tag"),
                                    [this](const FString& NewTag)
                                    {
                                        AddTag(NewTag);
                                        FConversationGlobals::AddTag(NewTag);
                                        if (TagListView.IsValid())
                                        {
                                            TagListView->RequestListRefresh();
                                        }
                                    },
                                    []() -> const TArray<TSharedPtr<FString>>& { return FConversationGlobals::AllTags; }
                                )
                            ]
                        ]
                    ]
                ]

                // Dialogue text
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
                            .Text_Lambda([this]()
                            {
                                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                                {
                                    return FText::FromString(Node->DialogueText);
                                }
                                return FText();
                            })
                            .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type)
                            {
                                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                                {
                                    Node->Modify();
                                    Node->DialogueText = NewText.ToString();
                                }
                            })
                        ]
                    ]
                ]
            ]
        ]

        // Right pins
        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Fill)
        [
            SAssignNew(RightNodeBox, SVerticalBox)
        ]
    ];

    CreatePinWidgets();
}


void SConversationGraphNode::MoveTo(const FVector2D& NewPosition, FNodeSet& NodeFilter)
{
    SGraphNode::MoveTo(NewPosition, NodeFilter);

    if (UConversationGraphNode* MyNode = Cast<UConversationGraphNode>(GraphNode))
    {
        UE_LOG(LogTemp, Warning, TEXT("SConversationGraphNode::MoveTo called, and Modify() run!"));
        MyNode->Modify();
        MyNode->NodePosX = NewPosition.X;
        MyNode->NodePosY = NewPosition.Y;

        MyNode->GetGraph()->Modify();   // Needed to mark asset dirty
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
    if (UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        Node->Modify();
        Node->PageId = FName(*NewText.ToString());

        if (UEdGraph* Graph = Node->GetGraph())
        {
            Graph->Modify();

            if (UObject* OwnerAsset = Graph->GetOuter())
            {
                OwnerAsset->Modify();   // <--- CRITICAL FOR SAVING
            }

            Graph->NotifyGraphChanged();
        }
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



TSharedRef<ITableRow> SConversationGraphNode::GenerateTagRowWidget(
    TSharedPtr<FString> InItem,
    const TSharedRef<STableViewBase>& OwnerTable)
{
    return SNew(STableRow<TSharedPtr<FString>>, OwnerTable)
    [
        SNew(SHorizontalBox)

        + SHorizontalBox::Slot().FillWidth(1.f).Padding(2)
        [
            SNew(SInlineEditableTextBlock)
            .Text(FText::FromString(InItem.IsValid() ? *InItem : TEXT("")))
            .OnTextCommitted_Lambda([this, InItem](const FText& NewText, ETextCommit::Type)
            {
                if (!InItem.IsValid()) return;
                const FString OldTag = *InItem;
                const FString NewTag = NewText.ToString();

                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                {
                    Node->Modify();
                    if (!NewTag.IsEmpty() && OldTag != NewTag)
                    {
                        Node->Tags.Remove(OldTag);
                        Node->Tags.Add(NewTag);
                        *InItem = NewTag;
                    }
                }

                if (TagListView.IsValid())
                {
                    TagListView->RequestListRefresh();
                }
            })
        ]

        + SHorizontalBox::Slot().AutoWidth().Padding(2)
        [
            SNew(SButton)
            .Text(FText::FromString("X"))
            .OnClicked_Lambda([this, InItem]()
            {
                if (auto* Node = Cast<UConversationGraphNode>(GraphNode))
                {
                    Node->Modify();
                    if (InItem.IsValid())
                    {
                        Node->Tags.Remove(*InItem);
                    }
                }

                TagItems.Remove(InItem);
                if (TagListView.IsValid())
                {
                    TagListView->RequestListRefresh();
                }

                return FReply::Handled();
            })
        ]
    ];
}



TSharedRef<SWidget> SConversationGraphNode::BuildAutoCompleteEntry(
    const FText& Hint,
    TFunction<void(const FString&)> OnCommit,
    TFunction<const TArray<TSharedPtr<FString>>&()> GetOptions)
{
    TSharedPtr<TArray<TSharedPtr<FString>>> Filtered = MakeShared<TArray<TSharedPtr<FString>>>();
    TSharedPtr<SEditableTextBox> TextBox;
    TWeakPtr<SEditableTextBox> WeakTextBox;
    TSharedPtr<SListView<TSharedPtr<FString>>> SuggestList;
    TWeakPtr<SListView<TSharedPtr<FString>>> WeakSuggestList;
    TSharedPtr<SMenuAnchor> Anchor;

    auto RefreshFilter = [Filtered, GetOptions, WeakTextBox, WeakSuggestList]()
    {
        Filtered->Empty();

        const TSharedPtr<SEditableTextBox> PinnedTextBox = WeakTextBox.Pin();
        const FString Prefix = PinnedTextBox.IsValid() ? PinnedTextBox->GetText().ToString() : FString();

        for (const TSharedPtr<FString>& Opt : GetOptions())
        {
            if (!Opt.IsValid()) continue;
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
        .OnTextChanged_Lambda([Anchor, RefreshFilter, Filtered](const FText& NewText)
        {
            RefreshFilter();

            if (Anchor.IsValid())
            {
                if (Filtered->Num() > 0)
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

    RefreshFilter(); // prime suggestions

    return Anchor.ToSharedRef();
}




FReply SConversationGraphNode::OnAddTagButtonClicked()
{
    // For now, just create a placeholder tag. Later you can pop an edit box/modal.
    const FString NewTag = TEXT("NewTag");
    AddTag(NewTag);

    if (TagListView.IsValid())
    {
        TagListView->RequestListRefresh();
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

        if (!Node->Tags.Contains(NewTag))
        {
            Node->Tags.Add(NewTag);
            TagItems.Add(MakeShared<FString>(NewTag));
        }
    }
}




TSharedPtr<SGraphPin> SConversationGraphNode::CreatePinWidget(UEdGraphPin* Pin) const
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

