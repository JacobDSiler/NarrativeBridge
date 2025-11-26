#include "SConversationGraphNode.h"
#include "ConversationGraphNode.h"

#include "SlateOptMacros.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SConversationGraphNode::Construct(const FArguments& InArgs, UConversationGraphNode* InNode)
{
    GraphNode = InNode;
    UpdateGraphNode();
}

void SConversationGraphNode::UpdateGraphNode()
{
    InputPins.Empty();
    OutputPins.Empty();
    RightNodeBox.Reset();
    LeftNodeBox.Reset();

    SetupErrorReporting();
    this->ContentScale.Bind(this, &SGraphNode::GetContentScale);

    // Simple crash-safe node UI (no pins yet)
    this->GetOrAddSlot(ENodeZone::Center)
    [
        SNew(SBorder)
        .BorderImage(FAppStyle::GetBrush("Graph.Node.Body"))
        .BorderBackgroundColor(this, &SConversationGraphNode::GetBorderColor)
        .Padding(4.0f)
        [
            SNew(SVerticalBox)
            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SNew(STextBlock)
                .Text(this, &SConversationGraphNode::GetNodeTitle)
                .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
            ]
            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SNew(STextBlock)
                .Text_Lambda([this]()
                {
                    if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
                    {
                        return FText::FromString(ConvNode->DialogueText);
                    }
                    return FText::GetEmpty();
                })
            ]
        ]
    ];

    // ❌ IMPORTANT: DO NOT CALL CreatePinWidgets() YET
    // We will reintroduce pins once the graph is stable.
}

FText SConversationGraphNode::GetNodeTitle() const
{
    if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
    {
        if (!ConvNode->PageId.IsNone())
        {
            return FText::FromName(ConvNode->PageId);
        }
    }

    return FText::FromString(TEXT("Conversation Node"));
}

FSlateColor SConversationGraphNode::GetBorderColor() const
{
    if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
    {
        return ConvNode->bIsActiveNode
            ? FSlateColor(FLinearColor::Yellow)
            : FSlateColor(FLinearColor::White);
    }

    return FSlateColor(FLinearColor::White);
}
