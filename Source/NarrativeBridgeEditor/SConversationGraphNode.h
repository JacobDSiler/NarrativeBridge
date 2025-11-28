#pragma once

#include "CoreMinimal.h"
#include "SGraphNode.h"

class UConversationGraphNode;

class SConversationGraphNode : public SGraphNode
{
public:
        SLATE_BEGIN_ARGS(SConversationGraphNode) {}
        SLATE_END_ARGS()

        void Construct(const FArguments& InArgs, UConversationGraphNode* InNode);

protected:
        // ✅ ONLY override these - NOT CreatePinWidgets()
        virtual TSharedRef<SWidget> CreateNodeContentArea() override;

        FText GetNodeTitle() const;
        FSlateColor GetBorderColor() const;
};