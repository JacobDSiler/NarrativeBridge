#include "SConversationGraphNode.h"
#include "ConversationGraphNode.h"
#include "SConversationGraphPin.h"

#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SConversationGraphNode::Construct(const FArguments& InArgs, UConversationGraphNode* InNode)
{
    GraphNode = InNode;
    SetCursor(EMouseCursor::CardinalCross);

    UpdateGraphNode();
}

void SConversationGraphNode::UpdateGraphNode()
{
    InputPins.Empty();
    OutputPins.Empty();
    RightNodeBox.Reset();
    LeftNodeBox.Reset();

    this->ContentScale.Bind(this, &SGraphNode::GetContentScale);

    const FSlateBrush* BodyBrush = FAppStyle::GetBrush("Graph.Node.Body");

    this->GetOrAddSlot(ENodeZone::Center)
    [
        SNew(SBorder)
        .BorderImage(BodyBrush)
        .BorderBackgroundColor(this, &SConversationGraphNode::GetBorderColor)
        .Padding(FMargin(2.f))
        .Visibility(EVisibility::SelfHitTestInvisible)
        [
            SNew(SVerticalBox)

            + SVerticalBox::Slot()
            .AutoHeight()
            .HAlign(HAlign_Center)
            .Padding(FMargin(4.f, 2.f))
            [
                SNew(STextBlock)
                .Text(this, &SConversationGraphNode::GetNodeTitle)
                .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                .Justification(ETextJustify::Center)
                .WrapTextAt(260.f)
                .Visibility(EVisibility::HitTestInvisible)
            ]

            + SVerticalBox::Slot()
            .FillHeight(1.0f)
            [
                SNew(SHorizontalBox)

                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(VAlign_Fill)
                [
                    SAssignNew(LeftNodeBox, SVerticalBox)
                ]

                + SHorizontalBox::Slot()
                .Padding(FMargin(6.f, 0.f))
                .FillWidth(1.0f)
                .VAlign(VAlign_Fill)
                [
                    CreateNodeContentArea()
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(VAlign_Fill)
                [
                    SAssignNew(RightNodeBox, SVerticalBox)
                ]
            ]
        ]
    ];

    CreatePinWidgets();
}

void SConversationGraphNode::CreatePinWidgets()
{
    for (UEdGraphPin* CurPin : GraphNode->Pins)
    {
        TSharedPtr<SGraphPin> NewPin = CreatePinWidget(CurPin);
        if (NewPin.IsValid())
        {
            AddPin(NewPin.ToSharedRef());
        }
    }
}

TSharedPtr<SGraphPin> SConversationGraphNode::CreatePinWidget(UEdGraphPin* Pin) const
{
    return SNew(SConversationGraphPin, Pin);
}

TSharedRef<SWidget> SConversationGraphNode::CreateNodeContentArea()
{
    return SNew(SBorder)
        .BorderImage(FAppStyle::GetBrush("Graph.Node.Body"))
        .BorderBackgroundColor(FSlateColor(FLinearColor::Transparent))
        .Padding(FMargin(6.f))
        .Visibility(EVisibility::HitTestInvisible)
        [
            SNew(STextBlock)
            .Text(this, &SConversationGraphNode::GetDialogueText)
            .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
            .WrapTextAt(260.f)
        ];
}

FText SConversationGraphNode::GetNodeTitle() const
{
    if (const UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        if (!Node->PageId.IsNone())
        {
            return FText::FromName(Node->PageId);
        }
    }

    return FText::FromString(TEXT("Conversation Node"));
}

FText SConversationGraphNode::GetDialogueText() const
{
    if (const UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        if (!Node->DialogueText.IsEmpty())
        {
            return FText::FromString(Node->DialogueText);
        }
    }

    return GetNodeTitle();
}

FSlateColor SConversationGraphNode::GetBorderColor() const
{
    if (const UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        return Node->bIsActiveNode ? FSlateColor(FLinearColor::Yellow) : FSlateColor(FLinearColor::White);
    }

    return FSlateColor(FLinearColor::White);
}
