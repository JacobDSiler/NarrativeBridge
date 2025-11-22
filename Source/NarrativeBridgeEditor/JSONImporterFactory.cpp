#include "JSONImporterFactory.h"
#include "DialogueRunnerComponent.h"
#include "ConversationMock.h"
#include "Dom/JsonObject.h"
#include "Misc/FeedbackContext.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

static bool bDebugImport = true;   // Set false to silence import debug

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

    // 1) Load file text
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *Filename))
    {
        Warn->Logf(ELogVerbosity::Error, TEXT("Cannot read JSON file: %s"), *Filename);
        return nullptr;
    }
    

    // 2) Deserialize into a JsonObject
    TSharedPtr<FJsonObject> Root;
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
    {
        Warn->Logf(ELogVerbosity::Error, TEXT("Invalid JSON in file: %s"), *Filename);
        return nullptr;
    }

    // 3) Create the Conversation asset
    UConversationMock* Conversation = NewObject<UConversationMock>(InParent, InClass, InName, Flags);

    // *** CRITICAL FIX — clear arrays before populating ***
    Conversation->Pages.Empty();

    const TArray<TSharedPtr<FJsonValue>>* PagesArray = nullptr;
    if (!RootObj->TryGetArrayField(TEXT("pages"), PagesArray))
    {
        Warn->Logf(ELogVerbosity::Error, TEXT("JSON missing 'pages' array: %s"), *Filename);
        return nullptr;
    }

    // 5) Iterate pages
    for (const TSharedPtr<FJsonValue>& PageVal : *PagesArray)
    {
        const TSharedPtr<FJsonObject> PageObj = PageVal->AsObject();
        if (!PageObj.IsValid()) continue;

        FNB_DialoguePage Page;

        // PageId
        FString PageIdStr = PageObj->GetStringField(TEXT("PageId"));
        Page.PageId = PageIdStr.IsEmpty() ? FName("Start") : FName(*PageIdStr);

        // Page-level tags
        const TSharedPtr<FJsonObject>* PageTagsObj = nullptr;
        if (PageObj->TryGetObjectField(TEXT("Tags"), PageTagsObj))
        {
            for (const auto& KV : (*PageTagsObj)->Values)
            {
                Page.Tags.Add(FName(*KV.Key), KV.Value->AsString());
            }
        }

        // Lines
        const TArray<TSharedPtr<FJsonValue>>* LinesArray = nullptr;
        if (PageObj->TryGetArrayField(TEXT("Lines"), LinesArray))
        {
            for (const TSharedPtr<FJsonValue>& LineVal : *LinesArray)
            {
                const TSharedPtr<FJsonObject> LineObj = LineVal->AsObject();
                if (!LineObj.IsValid()) continue;

                FNB_DialogueLine Line;
                // Speaker
                FString Spk = LineObj->GetStringField(TEXT("Speaker"));
                Line.Speaker = Spk.IsEmpty() ? FName("Narrator") : FName(*Spk);
                // Text
                Line.Text = FText::FromString(LineObj->GetStringField(TEXT("Text")));
                // Line-level tags
                const TSharedPtr<FJsonObject>* LineTagsObj = nullptr;
                if (LineObj->TryGetObjectField(TEXT("Tags"), LineTagsObj))
                {
                    for (const auto& KV : (*LineTagsObj)->Values)
                    {
                        Line.Tags.Add(FName(*KV.Key), KV.Value->AsString());
                    }
                }
                Page.Lines.Add(Line);
            }
        }

        // Choices
        const TArray<TSharedPtr<FJsonValue>>* ChoicesArray = nullptr;
        if (PageObj->TryGetArrayField(TEXT("Choices"), ChoicesArray))
        {
            for (const TSharedPtr<FJsonValue>& ChoiceVal : *ChoicesArray)
            {
                const TSharedPtr<FJsonObject> ChoiceObj = ChoiceVal->AsObject();
                if (!ChoiceObj.IsValid()) continue;

                FNB_DialogueChoice Choice;
                Choice.Text = FText::FromString(ChoiceObj->GetStringField(TEXT("Text")));

                const TSharedPtr<FJsonObject>* ChoiceTagsObj = nullptr;
                if (ChoiceObj->TryGetObjectField(TEXT("Tags"), ChoiceTagsObj))
                {
                    for (const auto& KV : (*ChoiceTagsObj)->Values)
                    {
                        Choice.Tags.Add(FName(*KV.Key), KV.Value->AsString());
                    }
                }
                Page.Choices.Add(Choice);
            }
        }

        // Add page to conversation
        Conversation->Pages.Add(Page);
    }

    // 6) Set the start page if not set
    if (Conversation->StartPageId.IsNone() && Conversation->Pages.Num() > 0)
    {
        Conversation->StartPageId = Conversation->Pages[0].PageId;
    }

    return Conversation;
}