#include "ConversationGraphNode.h"

#include "ConversationGraphSchema.h"
#include "EdGraph/EdGraphPin.h"

void UConversationGraphNode::AllocateDefaultPins()
{
	UEdGraphPin* InPin = CreatePin(
		EGPD_Input,
		UConversationGraphSchema::PC_ConversationFlow,
		TEXT("In")
	);

	UEdGraphPin* OutPin = CreatePin(
		EGPD_Output,
		UConversationGraphSchema::PC_ConversationFlow,
		TEXT("Out")
	);

	check(InPin && OutPin);
}


FText UConversationGraphNode::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (!DialogueText.IsEmpty())
	{
		return FText::FromString(DialogueText);
	}

	return FText::FromName(PageId);
}
