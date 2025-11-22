#include "ConversationGraphNodeFactory.h"

#include "ConversationGraphNode.h"
#include "SConversationGraphNode.h"

TSharedPtr<SGraphNode> FConversationGraphNodeFactory::CreateNode(UEdGraphNode* Node) const
{
        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
        {
                return SNew(SConversationGraphNode, ConvNode);
        }
        return nullptr;
}

