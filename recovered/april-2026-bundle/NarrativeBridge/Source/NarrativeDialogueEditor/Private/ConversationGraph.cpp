#include "ConversationGraph.h"
#include "ConversationGraphSchema.h"

UConversationGraph::UConversationGraph()
{
        // Safe to assign Schema AFTER Super construction (inside body)
        Schema = UConversationGraphSchema::StaticClass();
}



