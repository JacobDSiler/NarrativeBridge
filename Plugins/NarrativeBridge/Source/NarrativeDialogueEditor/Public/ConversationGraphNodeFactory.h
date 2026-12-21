#pragma once

#include "CoreMinimal.h"
#include "EdGraphUtilities.h"

class SGraphNode;

/** Factory to spawn Slate widgets for conversation nodes. */
class FConversationGraphNodeFactory : public FGraphPanelNodeFactory
{
public:
        virtual TSharedPtr<SGraphNode> CreateNode(UEdGraphNode* Node) const override;
};

