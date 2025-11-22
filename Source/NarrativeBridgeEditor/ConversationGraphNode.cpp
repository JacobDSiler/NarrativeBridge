#include "ConversationGraphNode.h"

#include "ConversationGraphSchema.h"

void UConversationGraphNode::AllocateDefaultPins()
{
        CreatePin(EGPD_Input, UConversationGraphSchema::PC_ConversationFlow, TEXT("In"));
        CreatePin(EGPD_Output, UConversationGraphSchema::PC_ConversationFlow, TEXT("Out"));
}

FText UConversationGraphNode::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
        if (TitleType == ENodeTitleType::FullTitle)
        {
                return FText::FromString(PageId.IsNone() ? FString(TEXT("Page")) : PageId.ToString());
        }

        return FText::FromString(Speaker.IsNone() ? DialogueText : FString::Printf(TEXT("%s: %s"), *Speaker.ToString(), *DialogueText));
}

FText UConversationGraphNode::GetTooltipText() const
{
        return FText::FromString(DialogueText);
}

