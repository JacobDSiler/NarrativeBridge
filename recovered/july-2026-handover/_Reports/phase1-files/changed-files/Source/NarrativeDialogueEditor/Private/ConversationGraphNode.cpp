// Copyright Jacob Siler. All rights reserved.

#include "ConversationGraphNode.h"

#include "ConversationGraph.h"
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

bool UConversationGraphNode::Modify(bool bAlwaysMarkDirty)
{
	const bool bResult = Super::Modify(bAlwaysMarkDirty);

	// The graph is transient, so Super::Modify() dirtied nothing the user can save.
	// Push the dirty flag through to the asset the graph is actually editing.
	if (bAlwaysMarkDirty)
	{
		if (const UConversationGraph* OwningGraph = Cast<UConversationGraph>(GetGraph()))
		{
			OwningGraph->MarkOwningConversationDirty();
		}
	}

	return bResult;
}

void UConversationGraphNode::PreEditChange(FProperty* PropertyAboutToChange)
{
	// Record the outgoing PageId so SyncGraphBackToConversation() can still locate this
	// node's asset page after the rename lands. Without this, editing PageId in the
	// Details panel rebuilds the page from scratch and drops Lines[1..N].
	// Guarded on IsNone() so that renaming A -> B -> C with no sync in between still
	// remembers A, which is the id the asset page is actually filed under. Overwriting
	// with B would make both merge lookups miss and the page would be rebuilt.
	if (PropertyAboutToChange &&
		PropertyAboutToChange->GetFName() == GET_MEMBER_NAME_CHECKED(UConversationGraphNode, PageId) &&
		PreviousPageId.IsNone())
	{
		PreviousPageId = PageId;
	}

	Super::PreEditChange(PropertyAboutToChange);
}

void UConversationGraphNode::PostEditImport()
{
	Super::PostEditImport();
	// Generate new ID on Paste
	CreateNewGuid();
	PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
	// A pasted node is a brand-new page, not a rename of an existing one.
	PreviousPageId = NAME_None;
}

void UConversationGraphNode::PostDuplicate(bool bDuplicateForPIE)
{
	Super::PostDuplicate(bDuplicateForPIE);
	// Generate new ID on Duplicate (Ctrl+W)
	if (!bDuplicateForPIE)
	{
		CreateNewGuid();
		PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
		// A duplicated node is a brand-new page, not a rename of an existing one.
		PreviousPageId = NAME_None;
	}
}