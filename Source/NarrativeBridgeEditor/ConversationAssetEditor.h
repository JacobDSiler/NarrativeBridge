#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeQuestSubsystem.h"   // for FQuestRuntimeState, EQuestStageState
#include "NarrativePreviewQuestStore.h"


class UNarrativePreviewQuestStore;
class UConversationGraph;
class UConversationGraphNode;
class UConversationMock;
class UNarrativeStateStore;
class UNarrativePreviewQuestStore;
struct FQuestRuntimeState;
enum class EQuestStageState : uint8;


struct FConversationPreviewEntry
{
        FText Speaker;
        FText Text;
};

/** Asset editor toolkit that hosts the conversation graph and preview widgets. */
class FConversationAssetEditor : public FAssetEditorToolkit, public FGCObject
{
public:
        FConversationAssetEditor();
        virtual ~FConversationAssetEditor() override;

        void InitConversationEditor(UConversationMock* InConversation, const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& InitToolkitHost);

        // FAssetEditorToolkit
        virtual FName GetToolkitFName() const override { return FName("ConversationEditor"); }
        virtual FText GetBaseToolkitName() const override;
        virtual FString GetWorldCentricTabPrefix() const override { return TEXT("Conversation"); }
        virtual FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.2f, 0.5f, 0.9f); }
        virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
        virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
        virtual void SaveAsset_Execute() override;

        // FGCObject
        virtual void AddReferencedObjects(FReferenceCollector& Collector) override;

        UConversationMock* GetConversation() const { return Conversation; }
        void StartPreviewFromStart();
        void StartPreviewFromSelection();
        void StopPreview();
        void PreviewAdvance();
        void PreviewChoose(int32 ChoiceIndex);

private:
        void BuildGraphFromConversation();
        void SyncGraphBackToConversation();

        void BindGraphEvents();

        TSharedRef<SDockTab> SpawnGraphTab(const FSpawnTabArgs& Args);
        TSharedRef<SDockTab> SpawnPreviewTab(const FSpawnTabArgs& Args);
        TSharedRef<SDockTab> SpawnStateTab(const FSpawnTabArgs& Args);

        // Preview controls
        void AppendPreviewLine(const FNB_DialogueLine& Line);
        void RefreshChoiceButtons(const TArray<FNB_DialogueChoice>& Choices);
        void UpdateActiveNode(const FName& PageId);
        bool PassesRequire(const TMap<FName, FString>& Tags) const;
        void ApplySetOrEvent(const TMap<FName, FString>& Tags);

        // Helpers for widgets
        TSharedRef<ITableRow> GenerateChatRow(TSharedPtr<FConversationPreviewEntry> InItem, const TSharedRef<STableViewBase>& OwnerTable);
        FText GetTagSummaryText() const;
        FText GetBoolStateText() const;
        FText GetIntStateText() const;
        FText GetStrStateText() const;
        FText GetQuestStateText() const;

        UNarrativePreviewQuestStore* PreviewStateStore = nullptr;


private:
        static const FName GraphTabId;
        static const FName PreviewTabId;
        static const FName StateTabId;

        UConversationMock* Conversation = nullptr;
        UConversationGraph* ConversationGraph = nullptr;

        TSharedPtr<class SGraphEditor> GraphEditorWidget;
        TSharedPtr<SListView<TSharedPtr<FConversationPreviewEntry>>> ChatListView;
        TArray<TSharedPtr<FConversationPreviewEntry>> ChatEntries;
        TSharedPtr<SVerticalBox> ChoiceContainer;
        TSharedPtr<STextBlock> TagSummaryTextBlock;

        struct FPreviewState
        {
                FName CurrentPageId;
                int32 LineIndex = 0;
                bool bActive = false;
        } PreviewState;

        TMap<FName, bool> PreviewBoolVars;
        TMap<FName, int32> PreviewIntVars;
        TMap<FName, FString> PreviewStrVars;
        TMap<FName, FQuestRuntimeState> PreviewQuestStates;


        TArray<FNB_DialogueChoice> CurrentChoices;
        FString CurrentTagSummary;
};

