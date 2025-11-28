#include "ConversationGraphSchema.h"

#include "ConversationGraphNode.h"
#include "ConversationGraph.h"

const FName UConversationGraphSchema::PC_ConversationFlow(TEXT("ConversationFlow"));


const FPinConnectionResponse UConversationGraphSchema::CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const
{
        if (A->GetOwningNode() == B->GetOwningNode())
        {
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Cannot connect node to itself"));
        }

        const bool bABIsInput = (A->Direction == EGPD_Input);
        const bool bBBIsInput = (B->Direction == EGPD_Input);

        if (bABIsInput == bBBIsInput)
        {
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Connections must be from output to input"));
        }

        if (A->PinType.PinCategory != PC_ConversationFlow || B->PinType.PinCategory != PC_ConversationFlow)
        {
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Incompatible pin types"));
        }

        return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
}

void UConversationGraphSchema::GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const
{
        struct FConversationGraphSchemaAction_NewNode : public FEdGraphSchemaAction
        {
                FConversationGraphSchemaAction_NewNode()
                        : FEdGraphSchemaAction(FText::FromString(TEXT("Conversation")), FText::FromString(TEXT("Add Conversation Page")), FText::FromString(TEXT("Adds a conversation page")), 0)
                {}

                virtual UEdGraphNode* PerformAction(UEdGraph* ParentGraph, UEdGraphPin* FromPin, const FVector2D Location, bool bSelectNewNode) override
                {
                        UConversationGraphNode* NewNode = NewObject<UConversationGraphNode>(ParentGraph);
                        ParentGraph->AddNode(NewNode, true, bSelectNewNode);
                        NewNode->NodePosX = Location.X;
                        NewNode->NodePosY = Location.Y;
                        NewNode->AllocateDefaultPins();

                        if (FromPin)
                        {
                                if (FromPin->Direction == EGPD_Output)
                                {
                                        NewNode->FindPin(TEXT("In"))->MakeLinkTo(FromPin);
                                }
                        }

                        return NewNode;
                }
        };

        ContextMenuBuilder.AddAction(MakeShared<FConversationGraphSchemaAction_NewNode>());
}

FLinearColor UConversationGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
        if (PinType.PinCategory == PC_ConversationFlow)
        {
                return FLinearColor::Blue;
        }
        return FLinearColor::White;
}

FPinConnectionResponse UConversationGraphSchema::TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const
{
       
        if (!A || !B)
                return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT("Pending"));

        if (A == B)
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Same pin"));

        if (A->GetOwningNode() == B->GetOwningNode())
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Same node"));

        if (A->Direction != EGPD_Output || B->Direction != EGPD_Input)
        {
                if (A->Direction != EGPD_Input || B->Direction != EGPD_Output)
                        return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Bad direction"));
        }

        if (A->PinType.PinCategory != PC_ConversationFlow ||
            B->PinType.PinCategory != PC_ConversationFlow)
        {
                return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Wrong type"));
        }

        return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
}