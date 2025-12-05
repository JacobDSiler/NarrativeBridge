#pragma once

#include "CoreMinimal.h"
#include "SGraphPin.h"
#include "EdGraph/EdGraphNode.h"
#include "ConversationGraphNode.generated.h"

/**
 * A single node in the Conversation Graph Editor.
 * Holds dialogue preview text + page ID + speaker + tags.
 * Pins: Exec In / Exec Out.
 */
UCLASS()
class UConversationGraphNode : public UEdGraphNode
{
        GENERATED_BODY()

public:

        /** ID of the dialogue page this node represents */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FName PageId;

        /** Editable  Speaker name shown in preview/editor */
        UPROPERTY(EditAnywhere, Category="Conversation")
        FName Speaker;

        // Editable list of tags
        UPROPERTY(EditAnywhere, Category="Conversation")
        TArray<FString> Tags;


        /** First line of text on this page (preview aid) */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FString DialogueText;

        /** Tags attached to the page (summary only) */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FString TagSummary;

        /** Highlighted when preview selects this page */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        bool bIsActiveNode = false;

public:

        // ─────────────────────────────────────────────
        // Required EdGraphNode overrides
        // ─────────────────────────────────────────────

        /** Creates the input/output pins */
        virtual void AllocateDefaultPins() override;

        /** Title shown on the Slate node */
        virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

        /** Highlights the node when active in preview */
        virtual FLinearColor GetNodeTitleColor() const override
        {
                return bIsActiveNode ? FLinearColor::Yellow : FLinearColor::White;
        }

        virtual void NodeConnectionListChanged() override
        {
                Modify();
        }

        virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override
        {
                Super::PostEditChangeProperty(PropertyChangedEvent);
        }


};
