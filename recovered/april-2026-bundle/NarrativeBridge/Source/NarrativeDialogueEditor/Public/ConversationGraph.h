#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "ConversationGraph.generated.h"

class UConversationGraphNode;

// 1. Declare the Delegate Signature
// Note: Ensure this is BEFORE the UCLASS
DECLARE_DELEGATE_TwoParams(FOnRenameNodeRequest, UConversationGraphNode*, const FName&);

UCLASS()
class NARRATIVEDIALOGUEEDITOR_API UConversationGraph : public UEdGraph
{
        GENERATED_BODY()

public:
        UConversationGraph();

        // 2. Add the Delegate Variable
        FOnRenameNodeRequest OnRenameNodeRequest;
};