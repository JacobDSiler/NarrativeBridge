#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeQuestSubsystem.h"   // FQuestRuntimeState, EQuestStageState
#include "NarrativePreviewQuestStore.h"
#include "GraphEditor.h"               // <-- Needed for SGraphEditor & FGraphPanelSelectionSet


class UNarrativePreviewQuestStore;
class UConversationGraph;
class UConversationGraphNode;
class UConversationMock;
class UNarrativeStateStore;
struct FQuestRuntimeState;
enum class EQuestStageState : uint8;

struct FConversationPreviewEntry
{
    FText Speaker;
    FText Text;
};


/**
 * Asset editor toolkit that hosts the conversation graph and preview widgets.
 */
class FConversationAssetEditor : public FAssetEditorToolkit, public FGCObject
{
public:
    FConversationAssetEditor();
    virtual ~FConversationAssetEditor() override;

    void InitConversationEditor(
        UConversationMock* InConversation,
        const EToolkitMode::Type Mode,
        const TSharedPtr<IToolkitHost>& InitToolkitHost
    );

    // ────────────────────────────────────────────────────────────────
    // FAssetEditorToolkit overrides
    // ────────────────────────────────────────────────────────────────
    virtual FName GetToolkitFName() const override { return FName("ConversationEditor"); }
    virtual FText GetBaseToolkitName() const override;
    virtual FString GetWorldCentricTabPrefix() const override { return TEXT("Conversation"); }
    virtual FLinearColor GetWorldCentricTabColorScale() const override
    {
        return FLinearColor(0.2f, 0.5f, 0.9f);
    }
    virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
    virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
    virtual void SaveAsset_Execute() override;

    // ────────────────────────────────────────────────────────────────
    // FGCObject
    // ────────────────────────────────────────────────────────────────
    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;

    // ────────────────────────────────────────────────────────────────
    // Preview API
    // ────────────────────────────────────────────────────────────────
    UConversationMock* GetConversation() const { return Conversation; }
    void StartPreviewFromStart();
    void StartPreviewFromSelection();
    void StopPreview();
    void PreviewAdvance();
    void PreviewChoose(int32 ChoiceIndex);


private:
    // ==================================================================
    // Core editor helpers
    // ==================================================================
    void BuildGraphFromConversation();
    void SyncGraphBackToConversation();
    void BindGraphEvents();

    void OnGraphSelectionChanged(const TSet<UObject*>& Objects);
    // Node/Graph tab spawners
    TSharedRef<class SDockTab> SpawnGraphTab(const FSpawnTabArgs& Args);
    TSharedRef<class SDockTab> SpawnPreviewTab(const FSpawnTabArgs& Args);
    TSharedRef<class SDockTab> SpawnStateTab(const FSpawnTabArgs& Args);

    // Preview helpers
    void AppendPreviewLine(const FNB_DialogueLine& Line);
    void RefreshChoiceButtons(const TArray<FNB_DialogueChoice>& Choices);
    void UpdateActiveNode(const FName& PageId);
    bool PassesRequire(const TMap<FName, FString>& Tags) const;
    void ApplySetOrEvent(const TMap<FName, FString>& Tags);

    // UI helpers
    TSharedRef<ITableRow> GenerateChatRow(
        TSharedPtr<FConversationPreviewEntry> InItem,
        const TSharedRef<STableViewBase>& OwnerTable
    );
    FText GetTagSummaryText() const;
    FText GetBoolStateText() const;
    FText GetIntStateText() const;
    FText GetStrStateText() const;
    FText GetQuestStateText() const;


    // ==================================================================
    // NEW: Graph editing actions (delete, cut, copy later)
    // ==================================================================
    void DeleteSelectedNodes();
    bool CanDeleteSelectedNodes() const;

    // NEW: Command list for graph editor (Delete, Cut/Copy later)
    TSharedPtr<FUICommandList> GraphEditorCommands;


private:

    // Tab IDs
    static const FName GraphTabId;
    static const FName PreviewTabId;
    static const FName StateTabId;

    // Conversation Asset being edited
    UConversationMock* Conversation = nullptr;

    // Graph representation
    UConversationGraph* ConversationGraph = nullptr;

    // Slate Widgets
    TSharedPtr<class SGraphEditor> GraphEditorWidget;

    TSharedPtr<class SListView<TSharedPtr<FConversationPreviewEntry>>> ChatListView;
    TArray<TSharedPtr<FConversationPreviewEntry>> ChatEntries;

    TSharedPtr<class SVerticalBox> ChoiceContainer;
    TSharedPtr<class STextBlock> TagSummaryTextBlock;

    // ==================================================================
    // Preview State
    // ==================================================================
    struct FPreviewState
    {
        FName CurrentPageId;
        int32 LineIndex = 0;
        bool bActive = false;
    } PreviewState;

    UNarrativePreviewQuestStore* PreviewStateStore = nullptr;

    TMap<FName, bool> PreviewBoolVars;
    TMap<FName, int32> PreviewIntVars;
    TMap<FName, FString> PreviewStrVars;
    TMap<FName, FQuestRuntimeState> PreviewQuestStates;

    TArray<FNB_DialogueChoice> CurrentChoices;
    FString CurrentTagSummary;
};

