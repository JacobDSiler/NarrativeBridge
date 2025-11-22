#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DialogueJsonHelpers.generated.h"

class FFeedbackContext;
class UConversationMock;

UCLASS()
class NARRATIVEBRIDGE_API UDialogueJsonHelpers : public UObject
{
        GENERATED_BODY()

public:
        static bool ImportConversationFromJson(UConversationMock* Conversation, const FString& JsonText, FFeedbackContext* Warn);
        static bool ExportConversationToJson(const UConversationMock* Conversation, FString& OutJsonText, FFeedbackContext* Warn);
};
