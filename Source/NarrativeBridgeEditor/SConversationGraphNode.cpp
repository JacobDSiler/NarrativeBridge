#include "SConversationGraphNode.h"
#include "ConversationGraphNode.h"

#include "Styling/AppStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"

void SConversationGraphNode::Construct(const FArguments& InArgs, UConversationGraphNode* InNode)
{
    GraphNode = InNode;
    SetCursor(EMouseCursor::CardinalCross);
    
    // Let the base class handle EVERYTHING
    UpdateGraphNode();
}

TSharedRef<SWidget> SConversationGraphNode::CreateNodeContentArea()
{
    return SNew(SBorder)
        .BorderImage(FAppStyle::GetBrush("Graph.Node.Body"))
        .BorderBackgroundColor(this, &SConversationGraphNode::GetBorderColor)
        .Padding(FMargin(6))
        [
            SNew(SVerticalBox)
            
            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(FMargin(4, 2))
            [
                SNew(STextBlock)
                .Text(this, &SConversationGraphNode::GetNodeTitle)
                .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
            ]
            
            + SVerticalBox::Slot()
            .AutoHeight()
            .Padding(FMargin(4, 4))
            [
                SNew(STextBlock)
                .Text_Lambda([this]()
                {
                    if (UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
                    {
                        return FText::FromString(Node->DialogueText);
                    }
                    return FText::GetEmpty();
                })
                .WrapTextAt(260.0f)
            ]
        ];
}

FText SConversationGraphNode::GetNodeTitle() const
{
    if (UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        if (!Node->PageId.IsNone())
        {
            return FText::FromName(Node->PageId);
        }
    }
    return FText::FromString(TEXT("Conversation Node"));
}

FSlateColor SConversationGraphNode::GetBorderColor() const
{
    if (UConversationGraphNode* Node = Cast<UConversationGraphNode>(GraphNode))
    {
        return Node->bIsActiveNode 
            ? FSlateColor(FLinearColor::Yellow)
            : FSlateColor(FLinearColor::White);
    }
    return FSlateColor(FLinearColor::White);
}

void UConversationGraphNode::AllocateDefaultPins()
{
    // Create one input pin
    CreatePin(EGPD_Input, FName("Conversation"), FName("In"));
    
    // Create one output pin
    CreatePin(EGPD_Output, FName("Conversation"), FName("Out"));
}