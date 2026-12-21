#include "CSVImporterFactory.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "DialogueRunnerComponent.h"
#include "Misc/FeedbackContext.h"

UCSVImporterFactory::UCSVImporterFactory()
{
    SupportedClass = UConversationMock::StaticClass();
    bEditorImport = true;
    Formats.Add(TEXT("csv;Comma-Separated Values"));
}

bool UCSVImporterFactory::FactoryCanImport(const FString& Filename)
{
    return FPaths::GetExtension(Filename).Equals(TEXT("csv"), ESearchCase::IgnoreCase);
}

UObject* UCSVImporterFactory::FactoryCreateFile(
    UClass* InClass,
    UObject* InParent,
    FName InName,
    EObjectFlags Flags,
    const FString& Filename,
    const TCHAR* /*Parms*/,
    FFeedbackContext* Warn,
    bool& bOutCanceled)
{
    bOutCanceled = false;

    // Load entire CSV into a string
    FString FileData;
    if (!FFileHelper::LoadFileToString(FileData, *Filename))
    {
        Warn->Logf(ELogVerbosity::Error, TEXT("Cannot read CSV file: %s"), *Filename);
        return nullptr;
    }

    // Split into lines
    TArray<FString> Lines;
    FileData.ParseIntoArrayLines(Lines);

    if (Lines.Num() < 2)
    {
        Warn->Logf(ELogVerbosity::Warning, TEXT("CSV has no data rows: %s"), *Filename);
    }

    // Parse header row
    TArray<FString> Header;
    Lines[0].ParseIntoArray(Header, TEXT(","), true);
    int32 ColPageId = Header.IndexOfByKey(TEXT("PageId"));
    int32 ColSpeaker= Header.IndexOfByKey(TEXT("Speaker"));
    int32 ColText   = Header.IndexOfByKey(TEXT("Text"));
    int32 ColTags   = Header.IndexOfByKey(TEXT("Tags"));

    // Create the Conversation asset
    UConversationMock* Conversation = NewObject<UConversationMock>(InParent, InClass, InName, Flags);

    // Temp map pages by PageId
    TMap<FName, FNB_DialoguePage> PagesMap;

    // Process each data row
    for (int32 LineIdx = 1; LineIdx < Lines.Num(); ++LineIdx)
    {
        const FString& RowString = Lines[LineIdx];
        TArray<FString> Cells;
        RowString.ParseIntoArray(Cells, TEXT(","), true);

        // Determine PageId
        FName PageId = FName(TEXT("Start"));
        if (Cells.IsValidIndex(ColPageId) && !Cells[ColPageId].IsEmpty())
        {
            PageId = FName(*Cells[ColPageId].TrimStartAndEnd());
        }

        FNB_DialoguePage& Page = PagesMap.FindOrAdd(PageId);
        Page.PageId = PageId;

        // Build the line
        FNB_DialogueLine DLine;
        // Speaker
        if (Cells.IsValidIndex(ColSpeaker) && !Cells[ColSpeaker].IsEmpty())
            DLine.Speaker = FName(*Cells[ColSpeaker].TrimStartAndEnd());
        else
            DLine.Speaker = FName(TEXT("Narrator"));

        // Text
        if (Cells.IsValidIndex(ColText))
            DLine.Text = FText::FromString(Cells[ColText].TrimStartAndEnd());

        // Tags (semicolon-delimited key=value)
        if (Cells.IsValidIndex(ColTags))
        {
            TArray<FString> Pairs;
            Cells[ColTags].ParseIntoArray(Pairs, TEXT(";"), true);
            for (const FString& Pair : Pairs)
            {
                FString Key, Val;
                if (Pair.Split(TEXT("="), &Key, &Val))
                {
                    Key = Key.TrimStartAndEnd();
                    Val = Val.TrimStartAndEnd();
                    DLine.Tags.Add(FName(*Key), Val);
                }
            }
        }

        Page.Lines.Add(DLine);
    }

    // Move pages into the Conversation asset
    for (auto& KV : PagesMap)
    {
        Conversation->Pages.Add(KV.Value);
    }

    // Set the StartPageId to the first page if not set
    if (Conversation->Pages.Num() > 0 && Conversation->StartPageId.IsNone())
    {
        Conversation->StartPageId = Conversation->Pages[0].PageId;
    }

    return Conversation;
}