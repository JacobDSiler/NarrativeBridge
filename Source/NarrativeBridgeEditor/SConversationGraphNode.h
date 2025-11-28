#pragma once

#include "CoreMinimal.h"
#include "SGraphNode.h"

class UConversationGraphNode;

/**
 * Slate representation of a conversation graph node.
 */
class SConversationGraphNode : public SGraphNode
{
public:
SLATE_BEGIN_ARGS(SConversationGraphNode) {}
SLATE_END_ARGS()

void Construct(const FArguments& InArgs, UConversationGraphNode* InNode);

// SGraphNode interface
virtual void UpdateGraphNode() override;
virtual void CreatePinWidgets() override;
virtual TSharedRef<SWidget> CreateNodeContentArea() override;
virtual TSharedPtr<SGraphPin> CreatePinWidget(UEdGraphPin* Pin) const override;

protected:
FText GetNodeTitle() const;
FText GetDialogueText() const;
FSlateColor GetBorderColor() const;
};
