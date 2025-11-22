#include "JSONImporterFactory.h"
#include "ConversationMock.h"
#include "DialogueJsonHelpers.h"
#include "Misc/FeedbackContext.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

UJSONImporterFactory::UJSONImporterFactory()
{
    SupportedClass = UConversationMock::StaticClass();
    bEditorImport = true;
    Formats.Add(TEXT("json;Dialogue JSON"));
}

bool UJSONImporterFactory::FactoryCanImport(const FString& Filename)
{
    return FPaths::GetExtension(Filename).Equals(TEXT("json"), ESearchCase::IgnoreCase);
}

UObject* UJSONImporterFactory::FactoryCreateFile(
    UClass*        InClass,
    UObject*       InParent,
    FName          InName,
    EObjectFlags   Flags,
    const FString& Filename,
    const TCHAR*   /*Parms*/,
    FFeedbackContext* Warn,
    bool&          bOutCanceled)
{
    bOutCanceled = false;

    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *Filename))
    {
        Warn->Logf(ELogVerbosity::Error, TEXT("Cannot read JSON file: %s"), *Filename);
        return nullptr;
    }

    UConversationMock* Conversation = NewObject<UConversationMock>(InParent, InClass, InName, Flags);

    if (!UDialogueJsonHelpers::ImportConversationFromJson(Conversation, JsonText, Warn))
    {
        return nullptr;
    }

    Conversation->SourceJsonPath = Filename;

    return Conversation;
}