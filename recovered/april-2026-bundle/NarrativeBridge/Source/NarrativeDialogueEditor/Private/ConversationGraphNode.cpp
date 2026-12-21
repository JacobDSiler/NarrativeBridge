#include "ConversationGraphNode.h"

#include "ConversationGraphSchema.h"
#include "DialogueRunnerComponent.h"
#include "EdGraph/EdGraphPin.h"

// ConversationGraphNode.cpp
void UConversationGraphNode::AllocateDefaultPins()
{
	FEdGraphPinType FlowType;
	// THIS MUST MATCH THE SCHEMA EXACTLY
	FlowType.PinCategory = UConversationGraphSchema::PC_ConversationFlow; 

	// Input
	CreatePin(EGPD_Input, FlowType, TEXT("In"));

	// Output
	CreatePin(EGPD_Output, FlowType, TEXT("Out"));
}



FText UConversationGraphNode::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	if (!DialogueText.IsEmpty())
	{
		return FText::FromString(DialogueText);
	}

	return FText::FromName(PageId);
}

FLinearColor UConversationGraphNode::GetNodeTitleColor() const
{
	// 1. Highlight if active in Preview (Orange/Yellow)
	if (bIsActiveNode) 
	{
		return FLinearColor(0.8f, 0.4f, 0.0f);
	}

	// 2. Highlight if this is the "Start" node (Green)
	if (PageId == FName("Start"))
	{
		return FLinearColor(0.2f, 0.8f, 0.2f); 
	}

	// Default (Grey)
	return FLinearColor(0.1f, 0.1f, 0.1f);
}

void UConversationGraphNode::PostEditImport()
{
	Super::PostEditImport();
	// Generate new ID on Paste
	CreateNewGuid();
	PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
}

void UConversationGraphNode::PostDuplicate(bool bDuplicateForPIE)
{
	Super::PostDuplicate(bDuplicateForPIE);
	// Generate new ID on Duplicate (Ctrl+W)
	if (!bDuplicateForPIE)
	{
		CreateNewGuid();
		PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
	}
}