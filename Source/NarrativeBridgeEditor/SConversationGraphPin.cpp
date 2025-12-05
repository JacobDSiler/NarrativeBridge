#include "SConversationGraphPin.h"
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



