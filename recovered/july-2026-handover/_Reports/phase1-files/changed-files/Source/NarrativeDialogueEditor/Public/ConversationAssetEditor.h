// Copyright Jacob Siler. All rights reserved.

#pragma once
class SConversationCrafterWidget;

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeQuestSubsystem.h"   // FQuestRuntimeState, EQuestStageState
#include "NarrativePreviewQuestStore.h"
#include "GraphEditor.h"               // <-- Needed for SGraphEditor & FGraphPanelSelectionSet
#include "Misc/Paths.h"
#include "Framework/Commands/Commands.h"
#include "Styling/AppStyle.h"

class UNarrativePreviewQuestStore;
class UConversationGraph;
class UConversationGraphNode;
class UConversationAsset;
class UNarrativeStateStore;
struct FQuestRuntimeState;
enum class EQuestStageState : uint8;

struct FConversationPreviewEntry
{
    FText Speaker;
    FText Text;
    FName PageId;
    int32 LineIndex;
};



// Define our custom commands
class FConversationCommands : public TCommands<FConversationCommands>
{
public:
    FConversationCommands()
        : TCommands<FConversationCommands>(
            TEXT("ConversationEditor"), 
            NSLOCTEXT("Contexts", "ConversationEditor", "Conversation Editor"), 
            NAME_None, 
            FAppStyle::GetAppStyleSetName()
        )
    {}

    // The actual commands
    TSharedPtr<FUICommandInfo> AlignHorizontal;
    TSharedPtr<FUICommandInfo> AlignVertical;
    TSharedPtr<FUICommandInfo> AlignGrid;

    // Registration logic
    virtual void RegisterCommands() override;
};


/**
 * Asset editor toolkit that hosts the conversation graph and preview widgets.
 */
class FConversationAssetEditor : public FAssetEditorToolkit, public FGCObject
{
public:
    FConversationAssetEditor();
    virtual ~FConversationAssetEditor() override;

    // EXTEND TOOLBAR
    void ExtendToolbar();
    
    void InitConversationEditor(
        UConversationAsset* InConversation,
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
    void SaveSidecarJson();
    void LoadSidecarJson();
    virtual void SaveAsset_Execute() override;

    // ────────────────────────────────────────────────────────────────
    // FGCObject
    // ────────────────────────────────────────────────────────────────
    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
    virtual FString GetReferencerName() const override { return TEXT("FConversationAssetEditor"); }

    // ────────────────────────────────────────────────────────────────
    // Preview API
    // ────────────────────────────────────────────────────────────────
    UConversationAsset* GetConversation() const { return Conversation; }

    /** Rebuild graph + refresh Craft tab after asset data changed externally (e.g. AI Apply). */
    void RefreshAllViews();

    void StartPreviewFromStart();
    void StartPreviewFromSelection();
    void StartSmartPreview();
    // Update signature
    void StopPreview(bool bClearState = true);
    void PreviewAdvance();
    void PreviewChoose(int32 ChoiceIndex);


private:
    // ==================================================================
    // Core editor helpers
    // ==================================================================
    // Initialize to nullptr to prevent random crashes/logic errors
    
    

    void BuildGraphFromConversation();
    void SyncGraphBackToConversation();
    void BindGraphEvents();
    

    void OnGraphChanged(const FEdGraphEditAction& Action);
    void OnGraphSelectionChanged(const TSet<UObject*>& Objects);
    // Node/Graph tab spawners
    TSharedRef<class SDockTab> SpawnGraphTab(const FSpawnTabArgs& Args);
    TSharedRef<class SDockTab> SpawnPreviewTab(const FSpawnTabArgs& Args);
    TSharedRef<class SDockTab> SpawnStateTab(const FSpawnTabArgs& Args);
    TSharedRef<class SDockTab> SpawnCraftTab(const FSpawnTabArgs& Args);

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
    FString GetSidecarJsonPath() const;

    // Holds options: "Started", "Completed", etc.
    TArray<TSharedPtr<FString>> QuestStateOptions;

    public:
    // ==================================================================
    // NEW: Graph organization actions
    // ==================================================================
    enum class ENodeLayoutType
    {
        Horizontal,
        Vertical,
        Grid
    };

    void ArrangeSelectedNodes(ENodeLayoutType LayoutType);

private:
    // ==================================================================
    // NEW: Graph editing actions (delete, cut, copy later)
    // ==================================================================
    void DeleteSelectedNodes();
    bool CanDeleteSelectedNodes() const;

    void CopySelectedNodes();
    bool CanCopySelectedNodes() const;
    void PasteNodes();
    bool CanPasteNodes() const;
    void CutSelectedNodes();
    bool CanCutSelectedNodes() const;
    void DuplicateSelectedNodes();
    bool CanDuplicateSelectedNodes() const;

    TSharedPtr<FUICommandList> GraphEditorCommands;

    // API for the Graph Node to request a safe rename
    void RequestRenameNode(UConversationGraphNode* NodeToRename, const FName& NewName);
    void RenameGraphReference(const FString& OldName, const FString& NewName, bool bIsQuest);

private:
    
    TSharedPtr<class SVerticalBox> StateListContainer;
    void RebuildStatePanel();
public:
    void PerformSmartRename(UConversationGraphNode* NodeToRename, FName NewName);
    
private:

    // Recursion guard to prevent infinite loops during sync operations
    bool bIsSyncing = false;

    /**
     * Pages whose graph node the user explicitly deleted since the last sync.
     *
     * SyncGraphBackToConversation() rescues any page that no node claimed, because that
     * is normally a Craft-tab page the graph never knew about. A deleted node produces an
     * identical signature, so without this set a delete would be undone by the next save
     * and the node would reappear. Recorded on delete, honoured and cleared by the sync.
     */
    TSet<FName> DeletedPageIds;

    // Add this flag to prevent the graph from rebuilding constantly
    bool bGraphBuilt = false; 

    // Tab IDs
    static const FName GraphTabId;
    static const FName PreviewTabId;
    static const FName StateTabId;
    static const FName CraftTabId;

    // Conversation Asset being edited
    UConversationAsset* Conversation = nullptr;
    TSharedPtr<SConversationCrafterWidget> CrafterWidget;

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

    FActionMenuContent OnCreateGraphContextMenu(UEdGraph* InGraph, const UEdGraphNode* InNode, const UEdGraphPin* InPin, FMenuBuilder* MenuBuilder, bool bIsDebugging);
};

