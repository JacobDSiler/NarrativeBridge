#include "SConversationGraphNode.h"

#include "ConversationGraphNode.h"
#include "ConversationGraphSchema.h"
#include "SlateOptMacros.h"
#include "Styling/AppStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"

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

        // Create main node UI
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
                                .Text_Lambda([this]()
                                {
                                        if (GraphNode)
                                        {
                                                return GraphNode->GetNodeTitle(ENodeTitleType::FullTitle);
                                        }
                                        return FText::GetEmpty();
                                })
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
                                                return FText::FromString(ConvNode->Speaker.ToString());
                                        }
                                        return FText::GetEmpty();
                                })
                                .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                        ]
                        + SVerticalBox::Slot()
                        .AutoHeight()
                        [
                                SAssignNew(DialogueTextWidget, SMultiLineEditableTextBox)
                                .Text_Lambda([this]()
                                {
                                        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
                                        {
                                                return FText::FromString(ConvNode->DialogueText);
                                        }
                                        return FText::GetEmpty();
                                })
                                .OnTextCommitted(this, &SConversationGraphNode::HandleDialogueCommitted)
                        ]
                ]
        ];

        CreatePinWidgets();
}

TSharedRef<SWidget> SConversationGraphNode::CreateNodeContentArea()
{
        return SGraphNode::CreateNodeContentArea();
}

const FSlateBrush* SConversationGraphNode::GetShadowBrush(bool bSelected) const
{
        if (const UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
        {
            if (ConvNode->bIsActiveNode)
            {
                    return FAppStyle::GetBrush("Graph.Node.ShadowSelected");
            }
        }

        return SGraphNode::GetShadowBrush(bSelected);
}

FSlateColor SConversationGraphNode::GetBorderColor() const
{
        if (const UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
        {
                if (ConvNode->bIsActiveNode)
                {
                        return FSlateColor(FLinearColor(0.2f, 0.6f, 1.0f));
                }
        }
        return FSlateColor::UseForeground();
}

void SConversationGraphNode::HandleDialogueCommitted(const FText& NewText, ETextCommit::Type /*CommitType*/)
{
        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(GraphNode))
        {
                ConvNode->Modify();
                ConvNode->DialogueText = NewText.ToString();
        }
}

