#pragma once

#include "CoreMinimal.h"
#include "SGraphPin.h"

/**
 * Simple conversation graph pin that uses the default GraphEditor behaviour.
 */
class SConversationGraphPin : public SGraphPin
{
public:
    SLATE_BEGIN_ARGS(SConversationGraphPin) {}
    SLATE_END_ARGS()

    /** Construct the pin using the standard SGraphPin path. */
    void Construct(const FArguments& InArgs, UEdGraphPin* InPin);
};
