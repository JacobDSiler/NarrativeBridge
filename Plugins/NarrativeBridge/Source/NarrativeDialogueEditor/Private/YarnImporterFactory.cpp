#include "YarnImporterFactory.h"
#include "DialogueRunnerComponent.h"
#include "Misc/FeedbackContext.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

UYarnImporterFactory::UYarnImporterFactory()
{
	SupportedClass = UConversationMock::StaticClass();
	bEditorImport = true;
	Formats.Add(TEXT("yarn;Yarn script"));
	Formats.Add(TEXT("json;Yarn JSON"));
}

bool UYarnImporterFactory::FactoryCanImport(const FString& Filename)
{
	const FString Ext = FPaths::GetExtension(Filename).ToLower();
	return Ext == TEXT("yarn") || Ext == TEXT("json");
}

UObject* UYarnImporterFactory::FactoryCreateFile(
	UClass*  InClass,
	UObject* InParent,
	FName    InName,
	EObjectFlags Flags,
	const FString& Filename,
	const TCHAR* /*Parms*/,
	FFeedbackContext* Warn,
	bool&  bOutOperationCanceled)
{
	bOutOperationCanceled = false;

	FString FileText;
	if(!FFileHelper::LoadFileToString(FileText, *Filename))
	{
		Warn->Logf(ELogVerbosity::Error, TEXT("Cannot read %s"), *Filename);
		return nullptr;
	}

	// Create the conversation asset
	UConversationMock* Conversation = NewObject<UConversationMock>(InParent, InClass, InName, Flags);

	// --- Example minimal Yarn -> Conversation conversion ---
	FNB_DialoguePage Page;
	Page.PageId = FName("Start");
	TArray<FString> YarnLines;
	FileText.ParseIntoArrayLines(YarnLines);

	for(const FString& LineStr : YarnLines)
	{
		FNB_DialogueLine Line;
		Line.Speaker = FName("Narrator");
		Line.Text = FText::FromString(LineStr);
		Page.Lines.Add(Line);
	}

	Conversation->StartPageId = Page.PageId;
	Conversation->Pages.Add(Page);

	UE_LOG(LogTemp, Log, TEXT("Imported %s: %d lines"), *Filename, YarnLines.Num());
	return Conversation;
}