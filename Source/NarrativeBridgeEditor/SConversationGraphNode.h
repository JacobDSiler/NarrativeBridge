#pragma once

#include "CoreMinimal.h"
#include "SGraphNode.h"

class UConversationGraphNode;

/** Slate representation of a conversation graph node (no pins yet, crash-safe). */
class SConversationGraphNode : public SGraphNode
{
public:
        SLATE_BEGIN_ARGS(SConversationGraphNode) {}
        SLATE_END_ARGS()

        void Construct(const FArguments& InArgs, UConversationGraphNode* InNode);

        // SGraphNode
        virtual void UpdateGraphNode() override;

protected:
        FText GetNodeTitle() const;
        FSlateColor GetBorderColor() const;
};
