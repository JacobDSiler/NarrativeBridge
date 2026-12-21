#include "SConversationGraphPin.h"

#include "SConversationGraphNode.h"
#include "SGraphPanel.h" // <-- IMPORTANT (contains FDragConnection)
#include "Widgets/Text/STextBlock.h"
#include "Input/Reply.h"

void SConversationGraphPin::Construct(
    const FArguments& InArgs, UEdGraphPin* InPin)
{
    this->SetCursor(EMouseCursor::Hand);

    SGraphPin::Construct(
        SGraphPin::FArguments()
        .Visibility(EVisibility::Visible),
        InPin
    );
}



TSharedPtr<SGraphPin> SConversationGraphNode::CreatePinWidget(UEdGraphPin* Pin) const
{
    // Use the default UE5 pin first to ensure logic works, then switch back to custom later if needed.
    return SNew(SGraphPin, Pin); 
}