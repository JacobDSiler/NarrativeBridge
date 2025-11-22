#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "ConversationGraph.generated.h"

/**
 * Editor-only graph that hosts conversation nodes. Acts as the container for the
 * UConversationGraphNode instances that mirror pages in a conversation asset.
 */
UCLASS()
class NARRATIVEBRIDGEEDITOR_API UConversationGraph : public UEdGraph
{
        GENERATED_BODY()
public:
        UConversationGraph(const FObjectInitializer& ObjectInitializer);
};

