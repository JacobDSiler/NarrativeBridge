#include "ConversationGraphNode.h"
#include "EdGraph/EdGraphPin.h"

static const FName ConversationExecPin(TEXT("ConversationExec"));

void UConversationGraphNode::AllocateDefaultPins()
{
	UEdGraphPin* InPin = CreatePin(
		EGPD_Input,
		ConversationExecPin,
		TEXT("In")
	);

	UEdGraphPin* OutPin = CreatePin(
		EGPD_Output,
		ConversationExecPin,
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
