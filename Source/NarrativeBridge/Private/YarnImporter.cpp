// #include "YarnImporter.h"
// #include "Misc/FileHelper.h"
// #include "UObject/Package.h"
// #include "DialogueConversation.h"
// #include "DialogueRunnerComponent.h"
//
// UDialogueConversation* UYarnImporter::ImportYarnJSON(const FString& FilePath)
// {
// 	FString JsonStr;
// 	if (!FFileHelper::LoadFileToString(JsonStr, *FilePath))
// 	{
// 		UE_LOG(LogTemp, Error, TEXT("Could not read Yarn JSON: %s"), *FilePath);
// 		return nullptr;
// 	}
//
// 	TArray<TSharedPtr<FJsonValue>> Nodes;
// 	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
// 	if (!FJsonSerializer::Deserialize(Reader, Nodes))
// 	{
// 		UE_LOG(LogTemp, Error, TEXT("Invalid Yarn JSON format"));
// 		return nullptr;
// 	}
//
// 	auto* Conversation = NewObject<UDialogueConversation>();
//
// 	for (const TSharedPtr<FJsonValue>& Val : Nodes)
// 	{
// 		const TSharedPtr<FJsonObject> Obj = Val->AsObject();
// 		if (!Obj.IsValid()) continue;
//
// 		FNB_DialoguePage Page;
// 		Page.PageId = FName(*Obj->GetStringField("title"));
// 		Page.StartPageId = Page.PageId;
// 		Page.Lines.Empty();
//
// 		// simplistic parse: Yarn's "body" → individual lines split by '\n'
// 		FString Body = Obj->GetStringField("body");
// 		TArray<FString> Lines;
// 		Body.ParseIntoArrayLines(Lines);
// 		for (const FString& L : Lines)
// 		{
// 			if (L.StartsWith("<<choice", ESearchCase::IgnoreCase))
// 			{
// 				FNB_DialogueChoice Choice;
// 				Choice.Text = FText::FromString(L);
// 				Page.Choices.Add(Choice);
// 			}
// 			else
// 			{
// 				FNB_DialogueLine Line;
// 				Line.Speaker = FName("Narrator");
// 				Line.Text = FText::FromString(L);
// 				Page.Lines.Add(Line);
// 			}
// 		}
// 		Conversation->Pages.Add(Page);
// 	}
//
// 	return Conversation;
// }
