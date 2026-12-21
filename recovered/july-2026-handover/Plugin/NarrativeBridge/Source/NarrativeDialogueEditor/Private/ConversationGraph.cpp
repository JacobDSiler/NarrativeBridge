// Copyright Jacob Siler. All rights reserved.

#include "ConversationGraph.h"
#include "ConversationGraphSchema.h"
#include "DialogueRunnerComponent.h" // UConversationAsset

UConversationGraph::UConversationGraph()
{
        // Safe to assign Schema AFTER Super construction (inside body)
        Schema = UConversationGraphSchema::StaticClass();
}

void UConversationGraph::MarkOwningConversationDirty() const
{
        if (UConversationAsset* Asset = OwningConversation.Get())
        {
                Asset->MarkPackageDirty();
        }
}



