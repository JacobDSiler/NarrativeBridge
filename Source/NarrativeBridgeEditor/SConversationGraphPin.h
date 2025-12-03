#pragma once

#include "CoreMinimal.h"
#include "SGraphPin.h"

/**
 * Simple custom pin that just uses the engine's drag/drop behaviour.
 * We only override the visual/default-value bits, not the drag logic.
 */
class SConversationGraphPin : public SGraphPin
{
public:
    SLATE_BEGIN_ARGS(SConversationGraphPin) {}
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs, UEdGraphPin* InPin);

    // Optional: hide any inline default widget (we don't use it)
    virtual TSharedRef<SWidget> GetDefaultValueWidget() override;
};
