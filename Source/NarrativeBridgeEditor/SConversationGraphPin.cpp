#include "SConversationGraphPin.h"
#include "Widgets/SNullWidget.h"

void SConversationGraphPin::Construct(const FArguments& InArgs, UEdGraphPin* InPin)
{
    SGraphPin::Construct(SGraphPin::FArguments(), InPin);
}

TSharedRef<SWidget> SConversationGraphPin::GetDefaultValueWidget()
{
    return SNullWidget::NullWidget;
}
