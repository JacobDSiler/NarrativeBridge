#include "ConversationGraphNode.h"

#include "ConversationGraphSchema.h"
#include "EdGraph/EdGraphPin.h"

// ConversationGraphNode.cpp
void UConversationGraphNode::AllocateDefaultPins()
{
	FEdGraphPinType FlowType;
	FlowType.PinCategory = UConversationGraphSchema::PC_ConversationFlow;

	// Input
	{
		UEdGraphPin* InPin = CreatePin(EGPD_Input, FlowType, TEXT("In"));
		InPin->bHidden = false;
		InPin->bNotConnectable = false;
		InPin->bDefaultValueIsIgnored = true;
	}

	// Output
	{
		UEdGraphPin* OutPin = CreatePin(EGPD_Output, FlowType, TEXT("Out"));
		OutPin->bHidden = false;
		OutPin->bNotConnectable = false;
		OutPin->bDefaultValueIsIgnored = true;
	}
}



FText UConversationGraphNode::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (!DialogueText.IsEmpty())
	{
		return FText::FromString(DialogueText);
	}

	return FText::FromName(PageId);
}


