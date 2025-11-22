#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "ConversationGraphNode.generated.h"

/** Editor representation of a dialogue page. */
UCLASS()
class NARRATIVEBRIDGEEDITOR_API UConversationGraphNode : public UEdGraphNode
{
        GENERATED_BODY()
public:
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation")
        FName PageId;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation")
        FName Speaker;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation", meta=(MultiLine="true"))
        FString DialogueText;

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Conversation")
        FString TagSummary;

        UPROPERTY(VisibleAnywhere, Category="Conversation")
        bool bIsActiveNode = false;

        virtual void AllocateDefaultPins() override;
        virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
        virtual FText GetTooltipText() const override;
};

