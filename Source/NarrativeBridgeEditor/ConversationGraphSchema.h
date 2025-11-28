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
        virtual FPinConnectionResponse TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const override;   // ← add this
        virtual void GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const override;
        virtual FLinearColor GetPinTypeColor(const FEdGraphPinType& PinType) const override;
};

