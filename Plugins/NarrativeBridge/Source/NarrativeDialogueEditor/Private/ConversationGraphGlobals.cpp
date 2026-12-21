#include "ConversationGraphGlobals.h"

#include "DialogueRunnerComponent.h"
#include "AssetRegistry/AssetRegistryModule.h"

// All Speaker and All Tag Auto-Complete pools.
TArray<TSharedPtr<FString>> FConversationGlobals::AllSpeakers;
TArray<TSharedPtr<FString>> FConversationGlobals::AllTags;

void FConversationGlobals::ScanProjectForSpeakers()
{
    // Load Asset Registry
    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    
    // Find all assets of type UConversationMock
    TArray<FAssetData> AssetDataList;
    AssetRegistryModule.Get().GetAssetsByClass(UConversationMock::StaticClass()->GetClassPathName(), AssetDataList);

    // Use a Set to avoid duplicates locally
    TSet<FString> UniqueSpeakers;

    for (const FAssetData& AssetData : AssetDataList)
    {
        // We load the asset to read its data
        // NOTE: For massive projects with 1000s of dialogues, this might hitch slightly on first open.
        if (UConversationMock* Conversation = Cast<UConversationMock>(AssetData.GetAsset()))
        {
            for (const auto& Page : Conversation->Pages)
            {
                for (const auto& Line : Page.Lines)
                {
                    if (!Line.Speaker.IsNone())
                    {
                        UniqueSpeakers.Add(Line.Speaker.ToString());
                    }
                }
            }
        }
    }

    // Populate Globals
    for (const FString& Speaker : UniqueSpeakers)
    {
        AddSpeaker(Speaker);
    }
    
    UE_LOG(LogTemp, Log, TEXT("Conversation Editor: Scanned %d assets, found %d unique speakers."), AssetDataList.Num(), UniqueSpeakers.Num());
}