#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphSchema.h"
#include "ConversationGraphSchema.generated.h"


UCLASS()
class NARRATIVEBRIDGEEDITOR_API UConversationGraphSchema : public UEdGraphSchema
{
        GENERATED_BODY()

public:
        static const FName PC_ConversationFlow;

        virtual const FPinConnectionResponse CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const override;
        virtual FPinConnectionResponse TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const override;

        virtual void GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const override;
        virtual FLinearColor GetPinTypeColor(const FEdGraphPinType& PinType) const override;

        // REQUIRED FOR DRAGGING
        // virtual bool SupportsDropPinOnNode(const UEdGraphNode* Node, const UEdGraphPin* Pin) const override { return true; }
        virtual bool ShouldHidePinDefaultValue(UEdGraphPin* Pin) const override { return true; }

        // Helps dragging visuals work
        virtual bool SupportsDropPinOnNode(const UEdGraphNode* Node, const UEdGraphPin* Pin) const { return true; }
        virtual bool IsCacheable() const { return true; }
        

        // Correct signature + override
        virtual bool SupportsDropPinOnNode(const UEdGraphNode* Node, const UEdGraphPin* Pin, const FVector2D GraphPosition) const { return true; }


};
