#include "ConversationGraphSchema.h"
#include "ConversationGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Misc/Guid.h"

const FName UConversationGraphSchema::PC_ConversationFlow(TEXT("ConversationFlow"));

// ----------------------------------------------------------------------
// 1. Can Create Connection
// ----------------------------------------------------------------------
const FPinConnectionResponse UConversationGraphSchema::CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const
{
    //if (!A || !B) return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Invalid"));
    //if (A->GetOwningNode() == B->GetOwningNode()) return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Same node"));
    
    // Only block if directions are identical (In-to-In or Out-to-Out)
    // if (A->Direction == B->Direction) 
    //     return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Wrong Direction"));

    return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
}

// ----------------------------------------------------------------------
// 2. Try Create Connection
// ----------------------------------------------------------------------
FPinConnectionResponse UConversationGraphSchema::TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const
{
    const FPinConnectionResponse Response = CanCreateConnection(A, B);
    if (Response.Response == CONNECT_RESPONSE_DISALLOW)
    {
        return Response;
    }

    if (A && B)
    {
        A->Modify();
        B->Modify();

        // Single-Input Rule: Break existing links on Inputs
        if (A->Direction == EGPD_Input) A->BreakAllPinLinks();
        if (B->Direction == EGPD_Input) B->BreakAllPinLinks();

        A->MakeLinkTo(B);
    }

    return Response;
}

// ----------------------------------------------------------------------
// 3. Context Menu (The Fix for Auto-Connect)
// ----------------------------------------------------------------------
void UConversationGraphSchema::GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const
{
    struct FConversationGraphSchemaAction_NewNode : public FEdGraphSchemaAction
    {
        FConversationGraphSchemaAction_NewNode()
            : FEdGraphSchemaAction(FText::FromString(TEXT("Conversation")), FText::FromString(TEXT("Add Page")), FText::FromString(TEXT("Add a new conversation page")), 0) {}

        virtual UEdGraphNode* PerformAction(UEdGraph* ParentGraph, UEdGraphPin* FromPin, const FVector2D Location, bool bSelectNewNode) override
        {
            // 1. Create Node
            UConversationGraphNode* NewNode = NewObject<UConversationGraphNode>(ParentGraph);
            
            // 2. Generate Unique Name (Fixes "None" issue)
            NewNode->PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
            NewNode->DialogueText = TEXT("New Dialogue");

            ParentGraph->AddNode(NewNode, true, bSelectNewNode);
            NewNode->NodePosX = Location.X;
            NewNode->NodePosY = Location.Y;
            NewNode->AllocateDefaultPins();

            // 3. Manually Connect (Fixes "Invalid Pins" / No Connection)
            if (FromPin)
            {
                UEdGraphPin* InputPin = NewNode->FindPin(TEXT("In"));
                UEdGraphPin* OutputPin = NewNode->FindPin(TEXT("Out"));

                if (FromPin->Direction == EGPD_Output && InputPin)
                {
                    // Dragged from Output -> Connect to New Input
                    FromPin->BreakAllPinLinks(); // Optional: if you want single-choice logic
                    FromPin->MakeLinkTo(InputPin);
                }
                else if (FromPin->Direction == EGPD_Input && OutputPin)
                {
                    // Dragged from Input -> Connect to New Output
                    // (Note: Input pins usually only take 1 wire, so we break others)
                    FromPin->BreakAllPinLinks();
                    OutputPin->MakeLinkTo(FromPin);
                }
            }

            return NewNode;
        }
    };

    ContextMenuBuilder.AddAction(MakeShared<FConversationGraphSchemaAction_NewNode>());
}

FLinearColor UConversationGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
    return FLinearColor::White;
}