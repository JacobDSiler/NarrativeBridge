// InkImporterFactory.cpp
#include "InkImporterFactory.h"
#include "DialogueRunnerComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

UInkImporterFactory::UInkImporterFactory()
{
	SupportedClass = UConversationMock::StaticClass();
	bEditorImport = true;
	Formats.Add(TEXT("ink;Inkle Ink Script"));
	//Formats.Add(TEXT("json;Ink Compiled JSON"));
}

bool UInkImporterFactory::FactoryCanImport(const FString& File)
{
	const FString Ext = FPaths::GetExtension(File).ToLower();
	return Ext == "ink";// || Ext == "json";
}

UObject* UInkImporterFactory::FactoryCreateFile(
	UClass* InClass, UObject* InParent, FName InName,
	EObjectFlags Flags, const FString& Filename,
	const TCHAR*, FFeedbackContext* Warn, bool& bOutCanceled)
{
	bOutCanceled = false;
	FString Source;
	if(!FFileHelper::LoadFileToString(Source, *Filename))
		return nullptr;

	UConversationMock* Conv = NewObject<UConversationMock>(InParent, InClass, InName, Flags);

	// Very naive demo: make each ink line a dialog line
	FNB_DialoguePage Page;
	Page.PageId = "Start";
	TArray<FString> Lines;
	Source.ParseIntoArrayLines(Lines);
	for (auto& L : Lines)
	{
		if(L.TrimStart().IsEmpty()) continue;
		FNB_DialogueLine Line;
		Line.Speaker = "Narrator";
		Line.Text = FText::FromString(L);
		Page.Lines.Add(Line);
	}
	Conv->StartPageId = Page.PageId;
	Conv->Pages.Add(Page);
	return Conv;
}