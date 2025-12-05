#pragma once

#include "CoreMinimal.h"
#include "SGraphPin.h"

class SConversationGraphPin : public SGraphPin
{
public:
    SLATE_BEGIN_ARGS(SConversationGraphPin) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs, UEdGraphPin* InPin);

protected:
    // virtual TSharedRef<SWidget> GetDefaultValueWidget() override;


    // virtual FReply OnDragDetected(const FGeometry& MyGeometry,
    //                                const FPointerEvent& MouseEvent) override;

    virtual bool IsInteractable() const override { return true; }
};
