#pragma once

#include "CoreMinimal.h"
#include "SGraphNode.h"

class UConversationGraphNode;
class SMultiLineEditableTextBox;

/** Slate representation of a conversation graph node. */
class SConversationGraphNode : public SGraphNode
{
public:
        SLATE_BEGIN_ARGS(SConversationGraphNode){}
        SLATE_END_ARGS()

        void Construct(const FArguments& InArgs, UConversationGraphNode* InNode);

        virtual void UpdateGraphNode() override;

protected:
        virtual TSharedRef<SWidget> CreateNodeContentArea() override;
        virtual const FSlateBrush* GetShadowBrush(bool bSelected) const override;
        FSlateColor GetBorderColor() const;
        void HandleDialogueCommitted(const FText& NewText, ETextCommit::Type CommitType);

private:
        TSharedPtr<SMultiLineEditableTextBox> DialogueTextWidget;
};

