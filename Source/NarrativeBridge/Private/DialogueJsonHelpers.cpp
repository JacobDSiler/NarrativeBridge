#include "DialogueJsonHelpers.h"

#include "ConversationMock.h"
#include "Misc/FeedbackContext.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
        void ReadTags(const TSharedPtr<FJsonObject>& Obj, TMap<FName, FString>& OutTags)
        {
                if (!Obj.IsValid())
                {
                        return;
                }

                for (const auto& KV : Obj->Values)
                {
                        OutTags.Add(*KV.Key, KV.Value->AsString());
                }
        }

        void WriteTags(const TMap<FName, FString>& Tags, TSharedRef<TJsonWriter<>> Writer)
        {
                if (Tags.Num() == 0)
                {
                        return;
                }

                Writer->WriteObjectStart(TEXT("tags"));

                TArray<FName> Keys;
                Tags.GetKeys(Keys);
                Keys.Sort(FNameLexicalLess());

                for (const FName& Key : Keys)
                {
                        const FString* Value = Tags.Find(Key);
                        if (Value)
                        {
                                Writer->WriteValue(Key.ToString(), *Value);
                        }
                }

                Writer->WriteObjectEnd();
        }
}

bool UDialogueJsonHelpers::ImportConversationFromJson(UConversationMock* Conversation, const FString& JsonText, FFeedbackContext* Warn)
{
        if (!Conversation)
        {
                return false;
        }

        TSharedPtr<FJsonObject> RootObject;
        const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
        if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
        {
            if (Warn)
            {
                    Warn->Logf(ELogVerbosity::Error, TEXT("Invalid JSON data."));
            }
            return false;
        }

        const TArray<TSharedPtr<FJsonValue>>* PagesArray = nullptr;
        if (!RootObject->TryGetArrayField(TEXT("pages"), PagesArray))
        {
                if (Warn)
                {
                        Warn->Logf(ELogVerbosity::Error, TEXT("JSON missing 'pages' array."));
                }
                return false;
        }

        Conversation->Pages.Reset();

        FString StartId;
        RootObject->TryGetStringField(TEXT("start"), StartId);

        for (const TSharedPtr<FJsonValue>& PageVal : *PagesArray)
        {
                const TSharedPtr<FJsonObject> PageObj = PageVal->AsObject();
                if (!PageObj.IsValid())
                {
                        continue;
                }

                FNB_DialoguePage Page;
                Page.PageId = FName(*PageObj->GetStringField(TEXT("id")));

                const TSharedPtr<FJsonObject>* PageTags = nullptr;
                if (PageObj->TryGetObjectField(TEXT("tags"), PageTags))
                {
                        ReadTags(*PageTags, Page.Tags);
                }

                const TArray<TSharedPtr<FJsonValue>>* LinesArray = nullptr;
                if (PageObj->TryGetArrayField(TEXT("lines"), LinesArray))
                {
                        for (const TSharedPtr<FJsonValue>& LineVal : *LinesArray)
                        {
                                const TSharedPtr<FJsonObject> LineObj = LineVal->AsObject();
                                if (!LineObj.IsValid())
                                {
                                        continue;
                                }

                                FNB_DialogueLine Line;
                                FString Speaker;
                                LineObj->TryGetStringField(TEXT("speaker"), Speaker);
                                Line.Speaker = Speaker.IsEmpty() ? FName(TEXT("Narrator")) : FName(*Speaker);
                                Line.Text = FText::FromString(LineObj->GetStringField(TEXT("text")));

                                const TSharedPtr<FJsonObject>* LineTags = nullptr;
                                if (LineObj->TryGetObjectField(TEXT("tags"), LineTags))
                                {
                                        ReadTags(*LineTags, Line.Tags);
                                }

                                Page.Lines.Add(Line);
                        }
                }

                const TArray<TSharedPtr<FJsonValue>>* ChoicesArray = nullptr;
                if (PageObj->TryGetArrayField(TEXT("choices"), ChoicesArray))
                {
                        for (const TSharedPtr<FJsonValue>& ChoiceVal : *ChoicesArray)
                        {
                                const TSharedPtr<FJsonObject> ChoiceObj = ChoiceVal->AsObject();
                                if (!ChoiceObj.IsValid())
                                {
                                        continue;
                                }

                                FNB_DialogueChoice Choice;
                                Choice.Text = FText::FromString(ChoiceObj->GetStringField(TEXT("text")));

                                const TSharedPtr<FJsonObject>* ChoiceTags = nullptr;
                                if (ChoiceObj->TryGetObjectField(TEXT("tags"), ChoiceTags))
                                {
                                        ReadTags(*ChoiceTags, Choice.Tags);
                                }

                                Page.Choices.Add(Choice);
                        }
                }

                Conversation->Pages.Add(Page);
        }

        if (!StartId.IsEmpty())
        {
                Conversation->StartPageId = FName(*StartId);
        }
        else if (Conversation->Pages.Num() > 0)
        {
                Conversation->StartPageId = Conversation->Pages[0].PageId;
        }
        else
        {
                Conversation->StartPageId = NAME_None;
        }

        return true;
}

bool UDialogueJsonHelpers::ExportConversationToJson(const UConversationMock* Conversation, FString& OutJsonText, FFeedbackContext* Warn)
{
        if (!Conversation)
        {
                if (Warn)
                {
                        Warn->Logf(ELogVerbosity::Error, TEXT("No conversation provided for export."));
                }
                return false;
        }

        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&OutJsonText);

        Writer->WriteObjectStart();
        if (!Conversation->StartPageId.IsNone())
        {
                Writer->WriteValue(TEXT("start"), Conversation->StartPageId.ToString());
        }

        Writer->WriteArrayStart(TEXT("pages"));
        for (const FNB_DialoguePage& Page : Conversation->Pages)
        {
                Writer->WriteObjectStart();
                Writer->WriteValue(TEXT("id"), Page.PageId.ToString());
                WriteTags(Page.Tags, Writer);

                Writer->WriteArrayStart(TEXT("lines"));
                for (const FNB_DialogueLine& Line : Page.Lines)
                {
                        Writer->WriteObjectStart();
                        if (!Line.Speaker.IsNone())
                        {
                                Writer->WriteValue(TEXT("speaker"), Line.Speaker.ToString());
                        }
                        Writer->WriteValue(TEXT("text"), Line.Text.ToString());
                        WriteTags(Line.Tags, Writer);
                        Writer->WriteObjectEnd();
                }
                Writer->WriteArrayEnd();

                Writer->WriteArrayStart(TEXT("choices"));
                for (const FNB_DialogueChoice& Choice : Page.Choices)
                {
                        Writer->WriteObjectStart();
                        Writer->WriteValue(TEXT("text"), Choice.Text.ToString());
                        WriteTags(Choice.Tags, Writer);
                        Writer->WriteObjectEnd();
                }
                Writer->WriteArrayEnd();

                Writer->WriteObjectEnd();
        }
        Writer->WriteArrayEnd();

        Writer->WriteObjectEnd();

        return Writer->Close();
}
