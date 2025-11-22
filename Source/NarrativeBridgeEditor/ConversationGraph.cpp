#include "ConversationGraph.h"

#include "ConversationGraphSchema.h"

UConversationGraph::UConversationGraph(const FObjectInitializer& ObjectInitializer)
        : Super(ObjectInitializer)
{
        Schema = UConversationGraphSchema::StaticClass();
}

