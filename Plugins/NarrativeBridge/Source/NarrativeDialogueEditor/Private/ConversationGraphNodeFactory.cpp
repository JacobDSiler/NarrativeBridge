#include "ConversationGraphNodeFactory.h"

#include "ConversationGraphNode.h"
#include "SConversationGraphNode.h"

TSharedPtr<SGraphNode> FConversationGraphNodeFactory::CreateNode(UEdGraphNode* Node) const
{
    if (UConversationGraphNode* ConversationNode = Cast<UConversationGraphNode>(Node))
    {
        return SNew(SConversationGraphNode, ConversationNode);
    }

    return nullptr;
}
