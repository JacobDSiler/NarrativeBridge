// Copyright Jacob Siler. All rights reserved.

#include "ConversationAssetEditor.h"
#include "SConversationCrafterWidget.h"
#include "SConversationAIWidget.h"

#include "ConversationGraph.h"
#include "ConversationGraphSchema.h"
#include "ConversationGraphNode.h"

#include "DialogueRunnerComponent.h"
#include "NarrativePreviewQuestStore.h"
#include "NarrativeQuestSubsystem.h"
#include "NarrativeVariableRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"

#include "AssetEditorModeManager.h"
#include "EditorViewportCommands.h"
#include "EdGraph/EdGraph.h"
#include "Editor.h"

#include "Math/UnrealMathUtility.h" // For Sqrt/Ceil

#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Commands/UICommandList.h"
#include "GraphEditorActions.h"
#include "ScopedTransaction.h"
#include "Framework/Commands/GenericCommands.h"
#include "EdGraphUtilities.h"
#include "HAL/PlatformApplicationMisc.h"
#include "EditorViewportCommands.h"       // For FEditorViewportCommands
#include "Framework/Commands/InputChord.h" // For FInputChord
#include "InputCoreTypes.h"                // For EKeys


#include "Styling/AppStyle.h"
#include "Components/AudioComponent.h"
#include "Misc/MessageDialog.h" // For FMessageDialog
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"
#include "ConnectionDrawingPolicy.h" // Standard UE header
#include "ConversationGraphGlobals.h"
#include "GraphEditAction.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Text/SInlineEditableTextBlock.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonSerializer.h" // <--- ADD THIS
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"


namespace NarrativeBridge
{
    /**
     * Shown on a graph node standing in for a page that has no lines (a choice-only
     * hub, for example). It is a display affordance only and must never be written
     * back into the asset as real dialogue -- see SyncGraphBackToConversation().
     */
    static const TCHAR* const EmptyPagePlaceholder = TEXT("(Empty page)");
}

const FName FConversationAssetEditor::GraphTabId(TEXT("ConversationEditor_Graph"));
const FName FConversationAssetEditor::PreviewTabId(TEXT("ConversationEditor_Preview"));
const FName FConversationAssetEditor::StateTabId(TEXT("ConversationEditor_State"));
const FName FConversationAssetEditor::CraftTabId(TEXT("ConversationEditor_Craft"));


// ============================================================================
// Constructor
// ============================================================================
FConversationAssetEditor::FConversationAssetEditor()
{
    // Nothing required here now
}

FConversationAssetEditor::~FConversationAssetEditor()
{
    FConversationCommands::Unregister();
}

void FConversationAssetEditor::ExtendToolbar()
{
    TSharedPtr<FExtender> ToolbarExtender = MakeShareable(new FExtender);

    ToolbarExtender->AddToolBarExtension(
        "Asset",
        EExtensionHook::After,
        GetToolkitCommands(),
        FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
        {
            Builder.AddSeparator();
            
            // The SYNC Button
            Builder.AddToolBarButton(
                FUIAction(
                    FExecuteAction::CreateSP(this, &FConversationAssetEditor::LoadSidecarJson)
                ),
                NAME_None,
                FText::FromString("Sync JSON"),
                FText::FromString("Force reload data from the .json sidecar file. Overwrites current graph."),
                FSlateIcon(FAppStyle::GetAppStyleSetName(), "SourceControl.Actions.Refresh") // A nice "Cycle/Refresh" icon
            );

            // The VALIDATE Button
            Builder.AddToolBarButton(
                FUIAction(
                    FExecuteAction::CreateLambda([this]()
                    {
                        if (!Conversation) return;
                        TArray<FString> Errors;
                        TArray<FString> Warnings;

                        // Collect all valid page IDs
                        TSet<FName> ValidPages;
                        for (const FNB_DialoguePage& Page : Conversation->Pages)
                            ValidPages.Add(Page.PageId);

                        // Collect all registered variable names from registries
                        TSet<FName> RegisteredVars;
                        {
                            FAssetRegistryModule& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
                            FARFilter Filter;
                            Filter.ClassPaths.Add(UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
                            Filter.bRecursivePaths = true;
                            Filter.PackagePaths.Add("/Game");
                            TArray<FAssetData> RegAssets;
                            AR.Get().GetAssets(Filter, RegAssets);
                            for (const FAssetData& A : RegAssets)
                            {
                                if (UNarrativeVariableRegistry* R = Cast<UNarrativeVariableRegistry>(A.GetAsset()))
                                    for (const FNB_VariableEntry& V : R->Variables)
                                        if (V.IsValid()) RegisteredVars.Add(V.Name);
                            }
                        }

                        auto CheckTags = [&](const TMap<FName, FString>& Tags, const FString& Context)
                        {
                            // Check goto targets
                            if (const FString* Goto = Tags.Find(FName("goto")))
                            {
                                FName Target(*(*Goto));
                                if (!ValidPages.Contains(Target))
                                    Errors.Add(FString::Printf(TEXT("%s: goto '%s' points to non-existent page."), *Context, **Goto));
                            }

                            // Check require references
                            if (const FString* Req = Tags.Find(FName("require")))
                            {
                                // Extract variable names from conditions (LHS of operators)
                                TArray<FString> OrBlocks;
                                Req->ParseIntoArray(OrBlocks, TEXT("||"), true);
                                for (const FString& OrBlock : OrBlocks)
                                {
                                    TArray<FString> AndTerms;
                                    OrBlock.ParseIntoArray(AndTerms, TEXT("&&"), true);
                                    for (FString Term : AndTerms)
                                    {
                                        Term.TrimStartAndEndInline();
                                        if (Term.StartsWith(TEXT("tag:"))) continue;
                                        FString LHS, RHS;
                                        if (Term.Split(TEXT("=="), &LHS, &RHS) ||
                                            Term.Split(TEXT("!="), &LHS, &RHS) ||
                                            Term.Split(TEXT(">="), &LHS, &RHS) ||
                                            Term.Split(TEXT("<="), &LHS, &RHS) ||
                                            Term.Split(TEXT(">"), &LHS, &RHS) ||
                                            Term.Split(TEXT("<"), &LHS, &RHS))
                                        {
                                            LHS.TrimStartAndEndInline();
                                            if (LHS.StartsWith(TEXT("QuestState_"))) continue;
                                            FName VarName(*LHS);
                                            if (!RegisteredVars.Contains(VarName))
                                                Warnings.Add(FString::Printf(TEXT("%s: variable '%s' not found in any registry."), *Context, *LHS));
                                        }
                                    }
                                }
                            }

                            // Check set/setdefault variable names
                            for (const FName& SetKey : { FName("set"), FName("setdefault") })
                            {
                                if (const FString* Val = Tags.Find(SetKey))
                                {
                                    FString LHS, RHS;
                                    if (Val->Split(TEXT("="), &LHS, &RHS))
                                    {
                                        LHS.TrimStartAndEndInline();
                                        FName VarName(*LHS);
                                        if (!RegisteredVars.Contains(VarName))
                                            Warnings.Add(FString::Printf(TEXT("%s: variable '%s' not in any registry (will be created at runtime)."), *Context, *LHS));
                                    }
                                }
                            }
                        };

                        for (const FNB_DialoguePage& Page : Conversation->Pages)
                        {
                            FString PageCtx = FString::Printf(TEXT("Page '%s'"), *Page.PageId.ToString());

                            // Check page-level tags
                            CheckTags(Page.Tags, PageCtx);

                            // Check line tags
                            for (int32 i = 0; i < Page.Lines.Num(); ++i)
                            {
                                FString LineCtx = FString::Printf(TEXT("Page '%s', Line %d"), *Page.PageId.ToString(), i + 1);
                                CheckTags(Page.Lines[i].Tags, LineCtx);
                            }

                            // Check choice tags
                            for (int32 i = 0; i < Page.Choices.Num(); ++i)
                            {
                                FString ChoiceCtx = FString::Printf(TEXT("Page '%s', Choice %d"), *Page.PageId.ToString(), i + 1);
                                CheckTags(Page.Choices[i].Tags, ChoiceCtx);
                            }

                            // Check for empty pages
                            if (Page.Lines.Num() == 0)
                                Warnings.Add(FString::Printf(TEXT("Page '%s': has no dialogue lines."), *Page.PageId.ToString()));
                        }

                        // Build result message
                        FString Message;
                        if (Errors.Num() == 0 && Warnings.Num() == 0)
                        {
                            Message = FString::Printf(TEXT("Validation passed. %d pages checked, no issues found."), Conversation->Pages.Num());
                        }
                        else
                        {
                            if (Errors.Num() > 0)
                            {
                                Message += FString::Printf(TEXT("ERRORS (%d):\n"), Errors.Num());
                                for (const FString& E : Errors)
                                    Message += TEXT("  - ") + E + TEXT("\n");
                            }
                            if (Warnings.Num() > 0)
                            {
                                Message += FString::Printf(TEXT("\nWARNINGS (%d):\n"), Warnings.Num());
                                for (const FString& W : Warnings)
                                    Message += TEXT("  - ") + W + TEXT("\n");
                            }
                        }

                        const FText Title = FText::FromString(TEXT("Conversation Validation"));
                        FMessageDialog::Open(EAppMsgType::Ok,
                            FText::FromString(Message), &Title);
                    })
                ),
                NAME_None,
                FText::FromString("Validate"),
                FText::FromString("Check for broken gotos, unregistered variables, and other issues."),
                FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Warning")
            );
        })
    );

    AddToolbarExtender(ToolbarExtender);
}


// ============================================================================
// FGCObject
// ============================================================================
void FConversationAssetEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
    Collector.AddReferencedObject(Conversation);
    Collector.AddReferencedObject(ConversationGraph);
    Collector.AddReferencedObject(PreviewStateStore);
}


// ============================================================================
// Editor Initialization
// ============================================================================
void FConversationAssetEditor::InitConversationEditor(UConversationAsset* InConversation, const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& InitToolkitHost)
{
    if (ConversationGraph)
    {
        UE_LOG(LogTemp, Warning, TEXT("InitConversation ran again!"));
        return; // Prevent double-init
    }

    // 1. Register our custom hotkeys
    FConversationCommands::Register();

    
    // Scan project for speakers (Magic!)
    FConversationGlobals::ScanProjectForSpeakers();
    
    Conversation = InConversation;

    ExtendToolbar();

    // Create Graph in Transient Package (Memory only)
    ConversationGraph = NewObject<UConversationGraph>(
        GetTransientPackage(), // <--- CRITICAL
        TEXT("ConversationGraph"),
        RF_Transactional
    );
    // BIND THE BRIDGE TO GET HERE WHEN NECESSARY EVEN THOUGH THIS IS TRANSIENT
    ConversationGraph->OnRenameNodeRequest.BindSP(this, &FConversationAssetEditor::RequestRenameNode);
    ConversationGraph->Schema = UConversationGraphSchema::StaticClass();

    // Because the graph is transient, node Modify() calls cannot reach the asset via
    // their Outer chain. This back pointer is what lets graph edits mark the asset
    // unsaved -- without it, typing dialogue into a node produced no save prompt and
    // the work was discarded when the editor closed.
    ConversationGraph->OwningConversation = Conversation;

    // Initialize the Store immediately so the UI is editable before playing
    PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());

    // Initialize options once
    QuestStateOptions.Empty();
    QuestStateOptions.Add(MakeShared<FString>("None"));
    QuestStateOptions.Add(MakeShared<FString>("Started"));
    QuestStateOptions.Add(MakeShared<FString>("Completed"));
    QuestStateOptions.Add(MakeShared<FString>("Failed"));
    QuestStateOptions.Add(MakeShared<FString>("Abandoned"));

    // 1. Build
    BuildGraphFromConversation();

    // 2. Listen
    ConversationGraph->AddOnGraphChangedHandler(
       FOnGraphChanged::FDelegate::CreateSP(this, &FConversationAssetEditor::OnGraphChanged)
    );

    // 3. Bind UI & Layout...
    BindGraphEvents();

    // ... (Rest of your layout code remains the same) ...
    const auto Layout = FTabManager::NewLayout("ConversationEditor_Layout_v3")
       ->AddArea(
           FTabManager::NewPrimaryArea()
           ->SetOrientation(Orient_Vertical)
           ->Split(
               FTabManager::NewStack()
               ->AddTab(CraftTabId, ETabState::OpenedTab)
               ->AddTab(FName("ConversationEditor_AI"), ETabState::OpenedTab)
               ->AddTab(GraphTabId, ETabState::OpenedTab)
               ->SetForegroundTab(CraftTabId)
               ->SetSizeCoefficient(0.65f)
           )
           ->Split(
               FTabManager::NewSplitter()
               ->SetOrientation(Orient_Horizontal)
               ->Split(FTabManager::NewStack()->AddTab(PreviewTabId, ETabState::OpenedTab))
               ->Split(FTabManager::NewStack()->AddTab(StateTabId, ETabState::OpenedTab))
           )
       );

    InitAssetEditor(Mode, InitToolkitHost, FName("ConversationEditor"), Layout, true, true, Conversation);
}


// ============================================================================
// Tabs
// ============================================================================
void FConversationAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(GetBaseToolkitName());
    FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

    InTabManager->RegisterTabSpawner(GraphTabId,
        FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnGraphTab))
        .SetDisplayName(FText::FromString("Graph"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef())
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "GraphEditor.EventGraph_16x"));

    InTabManager->RegisterTabSpawner(PreviewTabId,
        FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnPreviewTab))
        .SetDisplayName(FText::FromString("Preview"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef());

    InTabManager->RegisterTabSpawner(StateTabId,
        FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnStateTab))
        .SetDisplayName(FText::FromString("State & Tags"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef());

    InTabManager->RegisterTabSpawner(CraftTabId,
        FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnCraftTab))
        .SetDisplayName(FText::FromString("Craft"))
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef());

    InTabManager->RegisterTabSpawner(FName("ConversationEditor_AI"),
        FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&) -> TSharedRef<SDockTab>
        {
            return SNew(SDockTab)
                .TabRole(ETabRole::PanelTab)
                .Label(FText::FromString("AI Generate"))
                [
                    SNew(SConversationAIWidget)
                    .Editor(SharedThis(this))
                ];
        }))
        .SetDisplayName(FText::FromString("AI Generate"))
        .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Visible"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FConversationAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
    InTabManager->UnregisterTabSpawner(GraphTabId);
    InTabManager->UnregisterTabSpawner(PreviewTabId);
    InTabManager->UnregisterTabSpawner(CraftTabId);
    InTabManager->UnregisterTabSpawner(FName("ConversationEditor_AI"));
    InTabManager->UnregisterTabSpawner(StateTabId);
}


// ============================================================================
// GRAPH TAB
// ============================================================================
TSharedRef<SDockTab> FConversationAssetEditor::SpawnCraftTab(
    const FSpawnTabArgs& Args)
{
    TSharedRef<SDockTab> Tab = SNew(SDockTab)
        .TabRole(ETabRole::PanelTab)
        .Label(FText::FromString("Craft"))
        [
            SAssignNew(CrafterWidget, SConversationCrafterWidget)
            .Editor(SharedThis(this))
        ];

    // Populate the page list now that the widget exists
    if (CrafterWidget.IsValid())
        CrafterWidget->RefreshFromAsset();

    return Tab;
}

TSharedRef<SDockTab> FConversationAssetEditor::SpawnGraphTab(const FSpawnTabArgs& Args)
{
    check(Args.GetTabId() == GraphTabId);

    SGraphEditor::FGraphEditorEvents GraphEvents;
    GraphEvents.OnSelectionChanged = SGraphEditor::FOnSelectionChanged::CreateSP(
        this,
        &FConversationAssetEditor::OnGraphSelectionChanged
    );

    GraphEvents.OnCreateNodeOrPinMenu = SGraphEditor::FOnCreateNodeOrPinMenu::CreateSP(
        this, &FConversationAssetEditor::OnCreateGraphContextMenu);

    GraphEditorWidget = SNew(SGraphEditor)
    .GraphToEdit(ConversationGraph)
    .AdditionalCommands(GraphEditorCommands)
    .GraphEvents(GraphEvents)
    .IsEditable(true);

    
    return SNew(SDockTab)
        .Label(FText::FromString("Conversation Graph"))
        [
            GraphEditorWidget.ToSharedRef()
        ];
}

// ============================================================================
// PREVIEW TAB
// ============================================================================
TSharedRef<SDockTab> FConversationAssetEditor::SpawnPreviewTab(const FSpawnTabArgs& Args)
{
    check(Args.GetTabId() == PreviewTabId);

    if (!ChatListView.IsValid())
    {
        ChatListView = SNew(SListView<TSharedPtr<FConversationPreviewEntry>>)
            .ListItemsSource(&ChatEntries)
            .OnGenerateRow(this, &FConversationAssetEditor::GenerateChatRow);
    }

    if (!ChoiceContainer.IsValid())
    {
        ChoiceContainer = SNew(SVerticalBox);
    }

    return SNew(SDockTab)
        .Label(FText::FromString("Preview"))
        [
            SNew(SVerticalBox)

            // Buttons
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                [
                    SNew(SButton)
                    .Text(FText::FromString("Start From Beginning"))
                    .OnClicked_Lambda([this]()
                    {
                        StartPreviewFromStart();
                        return FReply::Handled();
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                [
                    SNew(SButton)
                                 .Text(FText::FromString("Test Current State")) // <--- NEW BUTTON
                                 .ToolTipText(FText::FromString(
                                     "Finds the best valid node for the settings in the 'State & Tags' panel."))
                                 .OnClicked_Lambda([this]()
                                 {
                                     StartSmartPreview();
                                     return FReply::Handled();
                                 })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                [
                    SNew(SButton)
                    .Text(FText::FromString("Start From Selected"))
                    .OnClicked_Lambda([this]()
                    {
                        StartPreviewFromSelection();
                        return FReply::Handled();
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                [
                    SNew(SButton)
                    .Text(FText::FromString("Stop"))
                    .OnClicked_Lambda([this]()
                    {
                        StopPreview(false);
                        return FReply::Handled();
                    })
                ]
            ]

            // Dialogue preview
            + SVerticalBox::Slot().FillHeight(1.f)
            [
                SNew(SBorder)
                .Padding(4.f)
                [
                    ChatListView.ToSharedRef()
                ]
            ]

            // Choices
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SBorder)
                .Padding(4.f)
                [
                    ChoiceContainer.ToSharedRef()
                ]
            ]

            // Tag Summary (Editable)
            + SVerticalBox::Slot().AutoHeight().Padding(2.f)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 3, 5, 0)
                [
                    SNew(STextBlock).Text(FText::FromString("Tags:"))
                ]
                + SHorizontalBox::Slot().FillWidth(1.f)
                [
                    SNew(SEditableTextBox)
                    .Text_Lambda([this]()
                    {
                        // Reconstruct string from current node tags
                        // Note: We read from the Graph Node if active, or fall back to summary
                        // But relying on "CurrentTagSummary" string is easier for display
                        return FText::FromString(CurrentTagSummary);
                    })
                    .OnTextCommitted_Lambda([this](const FText& NewText, ETextCommit::Type Commit)
                    {
                        if (Commit == ETextCommit::OnEnter || Commit == ETextCommit::OnUserMovedFocus)
                        {
                            // 1. Find Current Node
                            if (!PreviewState.bActive || !Conversation) return;

                            // We need to update the ACTUAL node in the graph and asset
                            // The PreviewState stores CurrentPageId

                            // Find Graph Node
                            for (UEdGraphNode* GNode : ConversationGraph->Nodes)
                            {
                                if (UConversationGraphNode* CNode = Cast<UConversationGraphNode>(GNode))
                                {
                                    if (CNode->PageId == PreviewState.CurrentPageId)
                                    {
                                        CNode->Modify();

                                        // 2. PARSE STRING (Format: "Key=Value; Key2=Val2")
                                        CNode->Tags.Empty();
                                        FString InputStr = NewText.ToString();
                                        TArray<FString> Pairs;
                                        InputStr.ParseIntoArray(Pairs, TEXT(";"), true);

                                        for (FString& RawTagString : Pairs)
                                        {
                                            RawTagString.TrimStartAndEndInline();
                                            if (RawTagString.IsEmpty()) continue;

                                            FString Key, Val;
                                            // Split "Key=Value" -> Key="Key", Val="Value"
                                            if (RawTagString.Split("=", &Key, &Val))
                                            {
                                                CNode->Tags.Add(FName(*Key), Val);
                                            }
                                            else
                                            {
                                                // No "=" found (e.g. just "MyTag"), value is empty
                                                CNode->Tags.Add(FName(*RawTagString), TEXT(""));
                                            }
                                        }

                                        // 3. SYNC & UPDATE
                                        ConversationGraph->NotifyGraphChanged();
                                        SyncGraphBackToConversation();

                                        // Update local summary string so the UI doesn't flicker back
                                        CurrentTagSummary = InputStr;

                                        // Re-apply logic immediately (e.g. if you added a 'set')
                                        FNB_DialoguePage* PageData = nullptr;
                                        // ... find page data logic ...
                                        // ApplySetOrEvent(PageData->Tags); 

                                        break;
                                    }
                                }
                            }
                        }
                    })
                ]
            ]
        ];
}


// ============================================================================
// STATE TAB
// ============================================================================
TSharedRef<SDockTab> FConversationAssetEditor::SpawnStateTab(const FSpawnTabArgs& Args)
{
    SAssignNew(StateListContainer, SVerticalBox);
    RebuildStatePanel(); // Initial build

    return SNew(SDockTab)
        .Label(FText::FromString("State & Tags"))
        [
            SNew(SScrollBox)
            + SScrollBox::Slot()
            [
                StateListContainer.ToSharedRef()
            ]
        ];
}


// ============================================================================
// GRAPH COMMAND BINDING (Delete etc.)
// ============================================================================
void FConversationAssetEditor::BindGraphEvents()
{
    if (!ConversationGraph) return;

    GraphEditorCommands = MakeShareable(new FUICommandList);

    // 1. Standard Commands
    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Delete,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::DeleteSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanDeleteSelectedNodes)
    );

    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Copy,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::CopySelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanCopySelectedNodes)
    );

    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Paste,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::PasteNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanPasteNodes)
    );

    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Cut,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::CutSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanCutSelectedNodes)
    );

    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Duplicate,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::DuplicateSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanDuplicateSelectedNodes)
    );

    GraphEditorCommands->MapAction(
        FEditorViewportCommands::Get().FocusViewportToSelection,
        FExecuteAction::CreateLambda([this]()
        {
            if (GraphEditorWidget.IsValid()) GraphEditorWidget->ZoomToFit(true);
        })
    );

    // 2. Custom Alignment Commands (H, V, G)
    const FConversationCommands& Commands = FConversationCommands::Get();

    GraphEditorCommands->MapAction(
        Commands.AlignHorizontal,
        FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Horizontal)
    );

    GraphEditorCommands->MapAction(
        Commands.AlignVertical,
        FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Vertical)
    );

    GraphEditorCommands->MapAction(
        Commands.AlignGrid,
        FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Grid)
    );

    // ... Create Widget logic ...
    SGraphEditor::FGraphEditorEvents GraphEvents;
    GraphEvents.OnCreateNodeOrPinMenu = SGraphEditor::FOnCreateNodeOrPinMenu::CreateSP(this, &FConversationAssetEditor::OnCreateGraphContextMenu);
    GraphEvents.OnSelectionChanged = SGraphEditor::FOnSelectionChanged::CreateSP(this, &FConversationAssetEditor::OnGraphSelectionChanged);

    FGraphAppearanceInfo AppearanceInfo;
    AppearanceInfo.CornerText = FText::FromString(TEXT("Conversation"));

    GraphEditorWidget = SNew(SGraphEditor)
        .AdditionalCommands(GraphEditorCommands)
        .GraphToEdit(ConversationGraph)
        .Appearance(AppearanceInfo)
        .GraphEvents(GraphEvents)
        .IsEditable(true);
}



void FConversationAssetEditor::OnGraphChanged(const FEdGraphEditAction& Action)
{
    // Deliberately do NOT sync here. SyncGraphBackToConversation() rebuilds the asset's
    // page array, and calling it from inside a graph notification re-enters while the
    // graph is mid-edit. Sync is driven from explicit points instead (save, paste,
    // rename, arrange, JSON import).
    //
    // Marking dirty, however, is safe and necessary: without it, structural graph edits
    // left the asset clean, so closing the editor discarded them with no prompt.
    if (Conversation && !bIsSyncing)
    {
        Conversation->MarkPackageDirty();
    }
}

void FConversationAssetEditor::OnGraphSelectionChanged(const TSet<UObject*>& NewSelection)
{
    // You can ToDo: add details panel selection syncing here later
    // For now this keeps selection valid and prevents crashes.
}

FText FConversationAssetEditor::GetBaseToolkitName() const
{
    return FText::FromString("Conversation Editor");
}

bool FConversationAssetEditor::CanDeleteSelectedNodes() const
{
    if (!GraphEditorWidget.IsValid())
    {
        return false;
    }

    const FGraphPanelSelectionSet SelectedNodes = GraphEditorWidget->GetSelectedNodes();
    for (UObject* Obj : SelectedNodes)
    {
        if (const UEdGraphNode* Node = Cast<UEdGraphNode>(Obj))
        {
            if (Node->CanUserDeleteNode())
            {
                return true;
            }
        }
    }
    return false;
}

// ============================================================================
// Copy / Paste / Cut / Duplicate
// ============================================================================

void FConversationAssetEditor::CopySelectedNodes()
{
    if (!GraphEditorWidget.IsValid()) return;

    const FGraphPanelSelectionSet SelectedNodes = GraphEditorWidget->GetSelectedNodes();
    FString ExportedText;
    FEdGraphUtilities::ExportNodesToText(SelectedNodes, ExportedText);
    FPlatformApplicationMisc::ClipboardCopy(*ExportedText);
}

bool FConversationAssetEditor::CanCopySelectedNodes() const
{
    if (!GraphEditorWidget.IsValid()) return false;
    const FGraphPanelSelectionSet SelectedNodes = GraphEditorWidget->GetSelectedNodes();
    for (UObject* Obj : SelectedNodes)
    {
        if (UEdGraphNode* Node = Cast<UEdGraphNode>(Obj))
            if (Node->CanDuplicateNode()) return true;
    }
    return false;
}

void FConversationAssetEditor::PasteNodes()
{
    if (!GraphEditorWidget.IsValid() || !ConversationGraph) return;

    FString ClipboardContent;
    FPlatformApplicationMisc::ClipboardPaste(ClipboardContent);

    const FScopedTransaction Transaction(FText::FromString("Paste Nodes"));
    ConversationGraph->Modify();

    // Deselect current
    GraphEditorWidget->ClearSelectionSet();

    TSet<UEdGraphNode*> PastedNodes;
    FEdGraphUtilities::ImportNodesFromText(ConversationGraph, ClipboardContent, PastedNodes);

    // Offset pasted nodes so they don't overlap originals
    FVector2D AvgPos(0, 0);
    for (UEdGraphNode* Node : PastedNodes)
        AvgPos += FVector2D(Node->NodePosX, Node->NodePosY);
    if (PastedNodes.Num() > 0)
        AvgPos /= PastedNodes.Num();

    for (UEdGraphNode* Node : PastedNodes)
    {
        Node->NodePosX += 150;
        Node->NodePosY += 150;

        // Give pasted conversation nodes unique page IDs
        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
        {
            ConvNode->CreateNewGuid();
            const FString NewId = FString::Printf(TEXT("%s_Copy"), *ConvNode->PageId.ToString());
            ConvNode->PageId = FName(*NewId);
        }

        Node->SnapToGrid(16);
        GraphEditorWidget->SetNodeSelection(Node, true);
    }

    SyncGraphBackToConversation();
    ConversationGraph->NotifyGraphChanged();
    if (CrafterWidget.IsValid()) CrafterWidget->RefreshFromAsset();
}

bool FConversationAssetEditor::CanPasteNodes() const
{
    if (!ConversationGraph) return false;

    FString ClipboardContent;
    FPlatformApplicationMisc::ClipboardPaste(ClipboardContent);
    return FEdGraphUtilities::CanImportNodesFromText(ConversationGraph, ClipboardContent);
}

void FConversationAssetEditor::CutSelectedNodes()
{
    CopySelectedNodes();
    DeleteSelectedNodes();
}

bool FConversationAssetEditor::CanCutSelectedNodes() const
{
    return CanCopySelectedNodes() && CanDeleteSelectedNodes();
}

void FConversationAssetEditor::DuplicateSelectedNodes()
{
    CopySelectedNodes();
    PasteNodes();
}

bool FConversationAssetEditor::CanDuplicateSelectedNodes() const
{
    return CanCopySelectedNodes();
}

void FConversationAssetEditor::RequestRenameNode(UConversationGraphNode* NodeToRename, const FName& NewName)
{
    if (!NodeToRename || NodeToRename->PageId == NewName) return;

    const FString OldNameStr = NodeToRename->PageId.ToString();
    const FString NewNameStr = NewName.ToString();
    const FScopedTransaction Transaction(FText::FromString("Rename Node"));

    // 1. Check for Collision (e.g. Renaming to "Start" when "Start" already exists)
    for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
    {
        if (auto* OtherNode = Cast<UConversationGraphNode>(RawNode))
        {
            if (OtherNode != NodeToRename && OtherNode->PageId == NewName)
            {
                // Collision found! Move the OTHER node out of the way.
                OtherNode->Modify();
                FString TempName = FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8));
                // Record where it came from so the sync can carry its page across
                // rather than rebuilding it and losing Lines[1..N].
                if (OtherNode->PreviousPageId.IsNone())
                {
                    OtherNode->PreviousPageId = OtherNode->PageId;
                }
                OtherNode->PageId = FName(*TempName);
                
                // Recursively update references to the node we just moved aside
                // (Simple version: just update references to the name we are stealing)
                // Actually, if we steal "Start", anything pointing to "Start" should now point to US.
                // So we don't need to update references for the node we moved aside, 
                // unless we want to preserve its identity. 
                // For "Start", usually we WANT to steal the identity.
            }
        }
    }

    // 2. Rename the Target Node
    NodeToRename->Modify();
    // The asset page still carries the old id. Record it so SyncGraphBackToConversation()
    // can find and rename that page in place instead of rebuilding it from the node --
    // a rebuild drops Lines[1..N], per-line Sound/LocalizationKey and line-level tags.
    if (NodeToRename->PreviousPageId.IsNone())
    {
        NodeToRename->PreviousPageId = NodeToRename->PageId;
    }
    NodeToRename->PageId = NewName;

    // 3. Update Asset "StartPageId" if needed
    if (Conversation)
    {
        if (NewName == FName("Start"))
        {
            Conversation->Modify();
            Conversation->StartPageId = NewName;
        }
        // If we renamed AWAY from Start, should we update asset? 
        // Maybe, but usually StartPageId stays "Start".
    }

    // 4. UPDATE REFERENCES (The "Goto" Fix)
    for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
    {
        if (auto* LinkNode = Cast<UConversationGraphNode>(RawNode))
        {
            // Don't update self
            if (LinkNode == NodeToRename) continue;

            bool bModified = false;
            for (auto& Choice : LinkNode->Choices)
            {
                if (const FString* GotoVal = Choice.Tags.Find("goto"))
                {
                    // If it pointed to the Old Name, update it to New Name
                    if (*GotoVal == OldNameStr)
                    {
                        if (!bModified) { LinkNode->Modify(); bModified = true; }
                        Choice.Tags.Add("goto", NewNameStr);
                    }
                }
            }
        }
    }

    // 5. Refresh UI
    SyncGraphBackToConversation(); // Sync data to asset
    ConversationGraph->NotifyGraphChanged(); // Refresh visuals
}

void FConversationAssetEditor::RenameGraphReference(const FString& OldName, const FString& NewName, bool bIsQuest)
{
    if (!ConversationGraph) return;

    ConversationGraph->Modify();
    int32 ReplacementCount = 0;

    auto ProcessTagMap = [&](TMap<FName, FString>& Tags, UConversationGraphNode* Node)
    {
        TMap<FName, FString> NewTags;
        bool bChanged = false;

        for (const auto& Pair : Tags)
        {
            FName Key = Pair.Key;
            FString Val = Pair.Value;
            FString LowerKey = Key.ToString().ToLower();

            // 1. Handle "set" (e.g. set: HasRing=true)
            if (LowerKey == "set" && !bIsQuest)
            {
                FString LHS, RHS;
                if (Val.Split("=", &LHS, &RHS))
                {
                    if (LHS.TrimStartAndEnd().Equals(OldName, ESearchCase::IgnoreCase))
                    {
                        Val = NewName + "=" + RHS;
                        bChanged = true;
                    }
                }
            }
            // 2. Handle "Quest Events" (e.g. QuestStart: FindRing)
            else if (bIsQuest && (LowerKey == "queststart" || LowerKey == "questcomplete" || LowerKey == "questfail" || LowerKey == "questabandon"))
            {
                if (Val.TrimStartAndEnd().Equals(OldName, ESearchCase::IgnoreCase))
                {
                    Val = NewName;
                    bChanged = true;
                }
            }
            // 3. Handle "require" (e.g. require: HasRing==true OR QuestState_FindRing==...)
            else if (LowerKey == "require")
            {
                // Simple string replacement is risky, but effective if tokenized. 
                // For Quest States, we look for "QuestState_OldName"
                if (bIsQuest)
                {
                    FString OldToken = "QuestState_" + OldName;
                    FString NewToken = "QuestState_" + NewName;
                    if (Val.Contains(OldToken))
                    {
                        Val = Val.Replace(*OldToken, *NewToken);
                        bChanged = true;
                    }
                }
                else // Variable
                {
                    // Check logic operators to isolate variable name
                    // This is a naive replace, robust enough for unique names
                    // Ideally, you'd regex split by ==, !=, >, <
                    if (Val.Contains(OldName))
                    {
                        // Check bounds to ensure we aren't renaming "HasRing" inside "HasRingTwo"
                        // For this snippet, we'll do a direct replace.
                        Val = Val.Replace(*OldName, *NewName);
                        bChanged = true;
                    }
                }
            }

            NewTags.Add(Key, Val);
        }

        if (bChanged)
        {
            Node->Modify();
            Tags = NewTags;
            ReplacementCount++;
        }
    };

    // Iterate Nodes
    for (UEdGraphNode* GNode : ConversationGraph->Nodes)
    {
        if (UConversationGraphNode* CNode = Cast<UConversationGraphNode>(GNode))
        {
            // Check Node Tags
            ProcessTagMap(CNode->Tags, CNode);

            // Check Choice Tags
            for (auto& Choice : CNode->Choices)
            {
                // We have to copy tags, modify, and copy back because Choice is a struct
                ProcessTagMap(Choice.Tags, CNode);
            }
        }
    }

    if (ReplacementCount > 0)
    {
        SyncGraphBackToConversation();
        ConversationGraph->NotifyGraphChanged();
        UE_LOG(LogTemp, Log, TEXT("Refactored %d references from %s to %s"), ReplacementCount, *OldName, *NewName);
    }
}

void FConversationAssetEditor::RebuildStatePanel()
{
    if (!StateListContainer.IsValid()) return;
    StateListContainer->ClearChildren();

    // Safety check (should be handled by Init, but good practice)
    if (!PreviewStateStore)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(5)
            [ SNew(STextBlock).Text(FText::FromString("Start Preview to see state.")) ];
        return;
    }

    // =========================================================
    // 0. HELPER LAMBDAS
    // =========================================================

    // Helper to draw section headers
    auto AddSectionHeader = [&](const FString& Title)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(0, 10, 0, 2)
        [
            SNew(SBorder)
            .Padding(FMargin(5, 2))
            .BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
            [
                SNew(STextBlock)
                .Text(FText::FromString(Title))
                .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
            ]
        ];
    };

    // Helper to handle renaming variables/quests and refactoring the graph
    auto HandleRename = [this](FName OldKey, const FText& NewText, bool bIsQuest)
    {
        FString NewName = NewText.ToString();
        // Skip if empty or same name
        if (NewName.IsEmpty() || NewName.Equals(OldKey.ToString(), ESearchCase::IgnoreCase)) return;

        // 1. Confirmation Dialog
        EAppReturnType::Type Result = FMessageDialog::Open(
            EAppMsgType::YesNo, 
            FText::Format(FText::FromString("Rename '{0}' to '{1}'?\n\nThis will scan the graph and update all 'Set', 'Require', and 'Quest' tags to match."), FText::FromName(OldKey), NewText)
        );

        if (Result == EAppReturnType::Yes)
        {
            // 2. Update Graph References (Smart Refactor)
            RenameGraphReference(OldKey.ToString(), NewName, bIsQuest);

            // 3. Update Store Data (Swap Key)
            if (bIsQuest) 
            {
                PreviewStateStore->RenameQuest(OldKey, FName(*NewName));
            }
            else 
            {
                // Manual swap for variables since Store might not have RenameBool/Int
                if (PreviewStateStore->GetBoolVars().Contains(OldKey)) {
                    bool Val = PreviewStateStore->GetBoolVars()[OldKey];
                    PreviewStateStore->RemoveBool(OldKey);
                    // Ensure NewName is FName
                    PreviewStateStore->SetBool(FName(*NewName), Val); 
                }
                else if (PreviewStateStore->GetIntVars().Contains(OldKey)) {
                    int32 Val = PreviewStateStore->GetIntVars()[OldKey];
                    PreviewStateStore->RemoveInt(OldKey);
                    PreviewStateStore->SetInt(FName(*NewName), Val);
                }
                else if (PreviewStateStore->GetStrVars().Contains(OldKey)) {
                    FString Val = PreviewStateStore->GetStrVars()[OldKey];
                    PreviewStateStore->RemoveString(OldKey);
                    PreviewStateStore->SetStr(FName(*NewName), Val);
                }
            }
            
            // 4. Refresh UI
            RebuildStatePanel();
        }
    };

    // =========================================================
    // 1. GLOBAL TOOLBAR (Clear Button)
    // =========================================================
    StateListContainer->AddSlot().AutoHeight().Padding(2)
    [
        SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)
        [
            SNew(SButton)
            .ButtonStyle(FAppStyle::Get(), "SimpleButton")
            .ToolTipText(FText::FromString("Clear all variables and quests from the preview store."))
            .OnClicked_Lambda([this]()
            {
                EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, FText::FromString("Clear all state data? This cannot be undone."));
                if (Result == EAppReturnType::Yes && PreviewStateStore)
                {
                    PreviewStateStore->ResetAllState();
                    RebuildStatePanel();
                    
                }
                return FReply::Handled();
            })
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                [
                    SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1, 0.5, 0.5)))
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0).VAlign(VAlign_Center)
                [
                    SNew(STextBlock).Text(FText::FromString("Clear State"))
                ]
            ]
        ]
    ];

    // =========================================================
    // 2. MANUAL INJECTION AREA
    // =========================================================
    StateListContainer->AddSlot().AutoHeight().Padding(0, 0, 0, 5)
    [
        SNew(SExpandableArea)
        .AreaTitle(FText::FromString("Quick Add / Start"))
        .BodyContent()
        [
            SNew(SVerticalBox)
            
            // Add Boolean
            + SVerticalBox::Slot().AutoHeight().Padding(2)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(0.6f)
                [
                    SNew(SEditableTextBox).HintText(FText::FromString("Var Name (e.g. IsNight)"))
                    .OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type Commit) {
                        if (Commit == ETextCommit::OnEnter && !Text.IsEmpty()) {
                            PreviewStateStore->SetBool(FName(*Text.ToString()), false);
                            RebuildStatePanel(); 
                        }
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0).VAlign(VAlign_Center)
                [ SNew(STextBlock).Text(FText::FromString("<- Add Bool")) ]
            ]

            // Start Quest
            + SVerticalBox::Slot().AutoHeight().Padding(2)
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot().FillWidth(0.6f)
                [
                    SNew(SEditableTextBox)
                    .HintText(FText::FromString("Quest ID"))
                    .OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type Commit)
                    {
                        if (Commit == ETextCommit::OnEnter && !Text.IsEmpty())
                        {
                            // CLEANUP: Trim whitespace before using as a Key
                            FString CleanKey = Text.ToString().TrimStartAndEnd();
                            PreviewStateStore->StartQuest(FName(*CleanKey));
                            RebuildStatePanel(); 
                        }
                    })
                ]
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0).VAlign(VAlign_Center)
                [ SNew(STextBlock).Text(FText::FromString("<- Start Quest")) ]
            ]
        ]
    ];

    // =========================================================
    // 3. BOOLEANS
    // =========================================================
    AddSectionHeader("Booleans");
    
    if (PreviewStateStore->GetBoolVars().Num() == 0)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(10, 2)
        [
            SNew(SButton).Text(FText::FromString("+ Add Boolean"))
            .OnClicked_Lambda([this](){ PreviewStateStore->SetBool("NewBool", false); RebuildStatePanel(); return FReply::Handled(); })
        ];
    }
    else
    {
        for (auto& Pair : PreviewStateStore->GetBoolVars())
        {
            FName Key = Pair.Key;
            bool bVal = Pair.Value;

            StateListContainer->AddSlot().AutoHeight().Padding(5, 2)
            [
                SNew(SHorizontalBox)
                // Name (Rename)
                + SHorizontalBox::Slot().FillWidth(0.6f)
                [
                    SNew(SEditableTextBox).Text(FText::FromName(Key))
                    .OnTextCommitted_Lambda([HandleRename, Key](const FText& T, ETextCommit::Type C) { 
                        if(C == ETextCommit::OnEnter || C == ETextCommit::OnUserMovedFocus) HandleRename(Key, T, false); 
                    })
                ]
                // Value (Checkbox)
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0)
                [
                    SNew(SCheckBox)
                    .IsChecked(bVal ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
                    .OnCheckStateChanged_Lambda([this, Key](ECheckBoxState NewState) {
                        PreviewStateStore->SetBool(Key, NewState == ECheckBoxState::Checked); 
                        
                    })
                ]
                // Delete
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0)
                [
                    SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(FMargin(2))
                    .OnClicked_Lambda([this, Key]() { PreviewStateStore->RemoveBool(Key); RebuildStatePanel();  return FReply::Handled(); })
                    [ SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1,0.5,0.5))) ]
                ]
            ];
        }
    }

    // =========================================================
    // 4. INTEGERS
    // =========================================================
    AddSectionHeader("Integers");

    if (PreviewStateStore->GetIntVars().Num() == 0)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(10, 2)
        [
            SNew(SButton).Text(FText::FromString("+ Add Integer"))
            .OnClicked_Lambda([this](){ PreviewStateStore->SetInt("NewInt", 0); RebuildStatePanel(); return FReply::Handled(); })
        ];
    }
    else
    {
        for (auto& Pair : PreviewStateStore->GetIntVars())
        {
            FName Key = Pair.Key;
            int32 Val = Pair.Value;

            StateListContainer->AddSlot().AutoHeight().Padding(5, 2)
            [
                SNew(SHorizontalBox)
                // Name (Rename)
                + SHorizontalBox::Slot().FillWidth(0.5f)
                [
                    SNew(SEditableTextBox).Text(FText::FromName(Key))
                    .OnTextCommitted_Lambda([HandleRename, Key](const FText& T, ETextCommit::Type C) { 
                        if(C == ETextCommit::OnEnter || C == ETextCommit::OnUserMovedFocus) HandleRename(Key, T, false); 
                    })
                ]
                // Value (Numeric Edit)
                + SHorizontalBox::Slot().FillWidth(0.5f).Padding(5, 0)
                [
                    SNew(SEditableTextBox).Text(FText::AsNumber(Val))
                    .OnTextCommitted_Lambda([this, Key](const FText& T, ETextCommit::Type) {
                        if (T.IsNumeric()) {
                            PreviewStateStore->SetInt(Key, FCString::Atoi(*T.ToString()));
                            
                        }
                    })
                ]
                // Delete
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0)
                [
                    SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(FMargin(2))
                    .OnClicked_Lambda([this, Key]() { PreviewStateStore->RemoveInt(Key); RebuildStatePanel();  return FReply::Handled(); })
                    [ SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1,0.5,0.5))) ]
                ]
            ];
        }
    }

    // =========================================================
    // 5. STRINGS
    // =========================================================
    AddSectionHeader("Strings");

    if (PreviewStateStore->GetStrVars().Num() == 0)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(10, 2)
        [
            SNew(SButton).Text(FText::FromString("+ Add String"))
            .OnClicked_Lambda([this](){ PreviewStateStore->SetStr("NewStr", "Value"); RebuildStatePanel(); return FReply::Handled(); })
        ];
    }
    else
    {
        for (auto& Pair : PreviewStateStore->GetStrVars())
        {
            FName Key = Pair.Key;
            FString Val = Pair.Value;

            StateListContainer->AddSlot().AutoHeight().Padding(5, 2)
            [
                SNew(SHorizontalBox)
                // Name (Rename)
                + SHorizontalBox::Slot().FillWidth(0.4f)
                [
                    SNew(SEditableTextBox).Text(FText::FromName(Key))
                    .OnTextCommitted_Lambda([HandleRename, Key](const FText& T, ETextCommit::Type C) { 
                        if(C == ETextCommit::OnEnter || C == ETextCommit::OnUserMovedFocus) HandleRename(Key, T, false); 
                    })
                ]
                // Value (Text Edit)
                + SHorizontalBox::Slot().FillWidth(0.6f).Padding(5, 0)
                [
                    SNew(SEditableTextBox).Text(FText::FromString(Val))
                    .OnTextCommitted_Lambda([this, Key](const FText& T, ETextCommit::Type) {
                        PreviewStateStore->SetStr(Key, T.ToString());
                        
                    })
                ]
                // Delete
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0)
                [
                    SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(FMargin(2))
                    .OnClicked_Lambda([this, Key]() { PreviewStateStore->RemoveString(Key); RebuildStatePanel();  return FReply::Handled(); })
                    [ SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1,0.5,0.5))) ]
                ]
            ];
        }
    }

    // =========================================================
    // 6. QUESTS
    // =========================================================
    AddSectionHeader("Quests");

    if (PreviewStateStore->GetQuestStates().Num() == 0)
    {
        StateListContainer->AddSlot().AutoHeight().Padding(10, 2)
        [
            SNew(SButton).Text(FText::FromString("+ Start Quest"))
            .OnClicked_Lambda([this](){ PreviewStateStore->StartQuest("NewQuest"); RebuildStatePanel(); return FReply::Handled(); })
        ];
    }
    else
    {
        // ... Inside the Quests Loop in RebuildStatePanel ...
        for (auto& Pair : PreviewStateStore->GetQuestStates())
        {
            FName Key = Pair.Key;
            FQuestRuntimeState QState = Pair.Value;

            // 1. Determine Current String
            FString CurrentStateStr;
            switch(QState.State) {
                case EQuestStageState::None:      CurrentStateStr="None"; break;
                case EQuestStageState::Started:   CurrentStateStr="Started"; break;
                case EQuestStageState::Completed: CurrentStateStr="Completed"; break;
                case EQuestStageState::Failed:    CurrentStateStr="Failed"; break;
                case EQuestStageState::Abandoned: CurrentStateStr="Abandoned"; break;
            }

            // 2. Find matching pointer for initial selection
            TSharedPtr<FString> SelectedItem;
            for (auto& Opt : QuestStateOptions)
            {
                if (*Opt == CurrentStateStr) 
                {
                    SelectedItem = Opt;
                    break;
                }
            }
            if (!SelectedItem.IsValid()) SelectedItem = QuestStateOptions[0]; // Default None

            StateListContainer->AddSlot().AutoHeight().Padding(5, 2)
            [
                SNew(SHorizontalBox)
                // KEY
                + SHorizontalBox::Slot().FillWidth(0.4f)
                [
                    SNew(SEditableTextBox).Text(FText::FromName(Key))
                    .OnTextCommitted_Lambda([HandleRename, Key](const FText& T, ETextCommit::Type C) { 
                        if(C == ETextCommit::OnEnter || C == ETextCommit::OnUserMovedFocus) HandleRename(Key, T, true); 
                    })
                ]
                // VALUE (COMBOBOX)
                + SHorizontalBox::Slot().FillWidth(0.6f).Padding(5, 0)
                [
                    SNew(SComboBox<TSharedPtr<FString>>)
                    .OptionsSource(&QuestStateOptions)
                    .InitiallySelectedItem(SelectedItem)
                    .OnGenerateWidget_Lambda([](TSharedPtr<FString> Item) { 
                        return SNew(STextBlock).Text(FText::FromString(*Item)); 
                    })
                    .OnSelectionChanged_Lambda([this, Key](TSharedPtr<FString> NewSelection, ESelectInfo::Type)
                    {
                        if (NewSelection.IsValid() && PreviewStateStore)
                        {
                            // Update Store based on selection
                            if      (*NewSelection == "Started")   PreviewStateStore->StartQuest(Key);
                            else if (*NewSelection == "Completed") PreviewStateStore->CompleteQuest(Key);
                            else if (*NewSelection == "Failed")    PreviewStateStore->FailQuest(Key);
                            else if (*NewSelection == "Abandoned") PreviewStateStore->AbandonQuest(Key);
                            // Note: If you want to support setting back to "None", you need a ResetQuest method.
                            
                            RebuildStatePanel();
                            
                        }
                    })
                    [
                        SNew(STextBlock).Text(FText::FromString(*SelectedItem))
                    ]
                ]
                // DELETE
                + SHorizontalBox::Slot().AutoWidth().Padding(5, 0)
                [
                    SNew(SButton).ButtonStyle(FAppStyle::Get(), "SimpleButton").ContentPadding(FMargin(2))
                    .OnClicked_Lambda([this, Key]() { 
                        PreviewStateStore->RemoveQuest(Key); 
                        RebuildStatePanel(); 
                         
                        return FReply::Handled(); 
                    })
                    [ SNew(SImage).Image(FAppStyle::Get().GetBrush("Icons.Delete")).ColorAndOpacity(FSlateColor(FLinearColor(1,0.5,0.5))) ]
                ]
            ];
        }
    }
}



void FConversationAssetEditor::PerformSmartRename(UConversationGraphNode* NodeToRename, FName NewName)
{
    if (!NodeToRename || NodeToRename->PageId == NewName) return;

    FString OldNameStr = NodeToRename->PageId.ToString();
    FString NewNameStr = NewName.ToString();

    // 1. Collision Check (If new name exists, move other node)
    for (UEdGraphNode* GraphNode : ConversationGraph->Nodes)
    {
        if (auto* Other = Cast<UConversationGraphNode>(GraphNode))
        {
            if (Other != NodeToRename && Other->PageId == NewName)
            {
                Other->Modify();
                // Record the pre-rename id so the sync can carry this node's page
                // across instead of rebuilding it and losing Lines[1..N].
                if (Other->PreviousPageId.IsNone())
                {
                    Other->PreviousPageId = Other->PageId;
                }
                Other->PageId = FName(*FString::Printf(TEXT("Page_%s"), *FGuid::NewGuid().ToString().Left(8)));
            }
        }
    }

    // 2. Rename Target
    NodeToRename->Modify();
    // Same reason as above: the asset page is still filed under the old id.
    if (NodeToRename->PreviousPageId.IsNone())
    {
        NodeToRename->PreviousPageId = NodeToRename->PageId;
    }
    NodeToRename->PageId = NewName;

    // 3. Update Asset Pointer (if renaming TO or FROM "Start")
    if (NewName == FName("Start"))
    {
        Conversation->Modify();
        Conversation->StartPageId = FName("Start");
    }

    // 4. FIX REFERENCES (The Key)
    // Scan all nodes. If a choice points to OldName, point it to NewName.
    for (UEdGraphNode* GraphNode : ConversationGraph->Nodes)
    {
        if (auto* Other = Cast<UConversationGraphNode>(GraphNode))
        {
            // Skip self
            if (Other == NodeToRename) continue;

            bool bModified = false;
            for (auto& Choice : Other->Choices)
            {
                if (const FString* Val = Choice.Tags.Find("goto"))
                {
                    if (*Val == OldNameStr)
                    {
                        if (!bModified) { Other->Modify(); bModified = true; }
                        Choice.Tags.Add("goto", NewNameStr);
                    }
                }
            }
        }
    }

    SyncGraphBackToConversation();
    ConversationGraph->NotifyGraphChanged();
}


FActionMenuContent FConversationAssetEditor::OnCreateGraphContextMenu(UEdGraph* InGraph, const UEdGraphNode* InNode, const UEdGraphPin* InPin, FMenuBuilder* MenuBuilder, bool bIsDebugging)
{
    // Check if we right-clicked a Conversation Node
    if (const UConversationGraphNode* ConvNode = Cast<const UConversationGraphNode>(InNode))
    {
        MenuBuilder->BeginSection("ConversationNodeActions", FText::FromString("Conversation Node"));
        {
            // 1. SET START PAGE
            MenuBuilder->AddMenuEntry(
                FText::FromString("Set as Start Page"),
                FText::FromString("Renames this node to 'Start' and updates all references."),
                FSlateIcon(),
                FUIAction(
                    FExecuteAction::CreateLambda([this, ConvNode]()
                    {
                        // We need to cast away const to modify the node
                        if (UConversationGraphNode* MutableNode = const_cast<UConversationGraphNode*>(ConvNode))
                        {
                            PerformSmartRename(MutableNode, FName("Start"));
                        }
                    }),
                    FCanExecuteAction()
                )
            );

            // Separator
            MenuBuilder->AddMenuSeparator();

            // 2. ALIGNMENT SUBMENU
            MenuBuilder->AddSubMenu(
                FText::FromString("Alignment"),
                FText::FromString("Arrange selected nodes."),
                FNewMenuDelegate::CreateLambda([this](FMenuBuilder& SubMenu)
                {
                    SubMenu.AddMenuEntry(
                        FText::FromString("Horizontal (H)"),
                        FText::FromString("Align nodes in a row."),
                        FSlateIcon(),
                        FUIAction(FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Horizontal))
                    );

                    SubMenu.AddMenuEntry(
                        FText::FromString("Vertical (V)"),
                        FText::FromString("Align nodes in a column."),
                        FSlateIcon(),
                        FUIAction(FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Vertical))
                    );

                    SubMenu.AddMenuEntry(
                        FText::FromString("Grid (G)"),
                        FText::FromString("Arrange nodes in a box."),
                        FSlateIcon(),
                        FUIAction(FExecuteAction::CreateSP(this, &FConversationAssetEditor::ArrangeSelectedNodes, ENodeLayoutType::Grid))
                    );
                })
            );
        }
        MenuBuilder->EndSection();
    }

    return FActionMenuContent(MenuBuilder->MakeWidget());
}



void FConversationAssetEditor::ArrangeSelectedNodes(ENodeLayoutType LayoutType)
{
    if (!GraphEditorWidget.IsValid()) return;

    const FGraphPanelSelectionSet SelectedNodes = GraphEditorWidget->GetSelectedNodes();
    if (SelectedNodes.Num() < 2) return; // Need at least 2 to arrange

    const FScopedTransaction Transaction(FText::FromString("Arrange Nodes"));
    
    // 1. Cast and Collect
    TArray<UEdGraphNode*> NodesToArrange;
    for (UObject* Obj : SelectedNodes)
    {
        if (UEdGraphNode* Node = Cast<UEdGraphNode>(Obj))
        {
            NodesToArrange.Add(Node);
            Node->Modify(); // Save for Undo
        }
    }

    // 2. Sort Logic (Keep relative order)
    if (LayoutType == ENodeLayoutType::Horizontal)
    {
        NodesToArrange.Sort([](const UEdGraphNode& A, const UEdGraphNode& B) {
            return A.NodePosX < B.NodePosX;
        });
    }
    else // Vertical or Grid
    {
        // Sort mainly by Y, but if Y is close, sort by X
        NodesToArrange.Sort([](const UEdGraphNode& A, const UEdGraphNode& B) {
            return A.NodePosY < B.NodePosY;
        });
    }

    // 3. Calculate Start Position (Top-Left of selection)
    int32 StartX = NodesToArrange[0]->NodePosX;
    int32 StartY = NodesToArrange[0]->NodePosY;

    // Constants for Spacing (Approximate node size + padding)
    const int32 WidthStep = 400; 
    const int32 HeightStep = 200;

    // 4. Apply Layout
    if (LayoutType == ENodeLayoutType::Horizontal)
    {
        for (int32 i = 0; i < NodesToArrange.Num(); i++)
        {
            NodesToArrange[i]->NodePosX = StartX + (i * WidthStep);
            NodesToArrange[i]->NodePosY = StartY; // Align tops
        }
    }
    else if (LayoutType == ENodeLayoutType::Vertical)
    {
        for (int32 i = 0; i < NodesToArrange.Num(); i++)
        {
            NodesToArrange[i]->NodePosX = StartX; // Align lefts
            NodesToArrange[i]->NodePosY = StartY + (i * HeightStep);
        }
    }
    else if (LayoutType == ENodeLayoutType::Grid)
    {
        int32 Columns = FMath::CeilToInt(FMath::Sqrt((float)NodesToArrange.Num()));
        if (Columns < 2) Columns = 2;

        for (int32 i = 0; i < NodesToArrange.Num(); i++)
        {
            int32 Row = i / Columns;
            int32 Col = i % Columns;

            NodesToArrange[i]->NodePosX = StartX + (Col * WidthStep);
            NodesToArrange[i]->NodePosY = StartY + (Row * HeightStep);
        }
    }

    // 5. Update
    SyncGraphBackToConversation(); // Update GraphPosition in asset
    ConversationGraph->NotifyGraphChanged();
}

void FConversationAssetEditor::DeleteSelectedNodes()
{
    if (!GraphEditorWidget.IsValid())
    {
        return;
    }

    const FGraphPanelSelectionSet SelectedNodes = GraphEditorWidget->GetSelectedNodes();
    if (SelectedNodes.Num() == 0)
    {
        return;
    }

    const FScopedTransaction Transaction(NSLOCTEXT("ConversationEditor", "DeleteNodes", "Delete Conversation Nodes"));

    UEdGraph* Graph = GraphEditorWidget->GetCurrentGraph();
    Graph->Modify();

    for (UObject* Obj : SelectedNodes)
    {
        if (UEdGraphNode* Node = Cast<UEdGraphNode>(Obj))
        {
            if (Node->CanUserDeleteNode())
            {
                // Remember the page this node stood for. Otherwise the next sync sees an
                // unclaimed page, assumes it was authored in the Craft tab, and rescues
                // it -- silently resurrecting the node the user just deleted.
                if (const UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
                {
                    if (!ConvNode->PageId.IsNone())
                    {
                        DeletedPageIds.Add(ConvNode->PageId);
                    }
                    if (!ConvNode->PreviousPageId.IsNone())
                    {
                        DeletedPageIds.Add(ConvNode->PreviousPageId);
                    }
                }

                Node->Modify();
                Node->DestroyNode();
            }
        }
    }

    GraphEditorWidget->ClearSelectionSet();
    GraphEditorWidget->NotifyGraphChanged();
}


// ============================================================================
// GRAPH BUILDING
// ============================================================================
void FConversationAssetEditor::BuildGraphFromConversation()
{
    // 1. ONE-TIME LOCK
    // This ensures we only load from the Asset ONCE when the window opens.
    // Afterward, the Graph is the "Master" and writes to the Asset.
    if (bGraphBuilt)
    {
        return;
    }
    
    // 2. RECURSION GUARD
    if (bIsSyncing)
    {
        return;
    }
    
    // Debug Log
    UE_LOG(LogTemp, Warning, TEXT("BuildGraphFromConversation Called! (Initial Load)"));

    if (!ConversationGraph || !Conversation)
        return;

    // Lock
    bIsSyncing = true;
    ConversationGraph->Modify();

    // 3. CLEANUP (CRITICAL: Must be uncommented)
    ConversationGraph->Nodes.Empty();

    TMap<FName, UConversationGraphNode*> NodeMap;

    int32 AutoX = 0;
    const int32 AutoY = 0;
    const int32 Spacing = 400;

    // --- PHASE 1: Create Nodes ---
    for (const auto& Page : Conversation->Pages)
    {
        auto* Node = NewObject<UConversationGraphNode>(ConversationGraph);
        ConversationGraph->AddNode(Node, true, false);

        Node->PageId = Page.PageId;

        // Restore Text
        if (Page.Lines.Num() > 0)
        {
            Node->Speaker = Page.Lines[0].Speaker;
            Node->DialogueText = Page.Lines[0].Text.ToString();
        }
        else
        {
            Node->DialogueText = NarrativeBridge::EmptyPagePlaceholder;
        }

        // Restore Tags
        Node->Tags.Empty();
        // NEW CORRECT BLOCK
        // Since both are TMaps, we just pass the Key and Value directly.
        for (const auto& Pair : Page.Tags)
        {
            Node->Tags.Add(Pair.Key, Pair.Value);
        }

        // Restore Sound
        Node->Sound = Page.Sound;

        // Restore Cinematic
        Node->CameraTag        = Page.Cinematic.CameraTag;
        Node->CameraBlendTime  = Page.Cinematic.BlendTime;
        Node->CameraShake      = Page.Cinematic.CameraShake;
        Node->CameraShakeScale = Page.Cinematic.CameraShakeScale;
        Node->ShowActorTags    = Page.Cinematic.ShowActorTags;
        Node->HideActorTags    = Page.Cinematic.HideActorTags;

        // Restore Choices (CRITICAL for Method 1 Branching)
        Node->Choices = Page.Choices;

        // Init Node
        Node->CreateNewGuid();
        Node->AllocateDefaultPins();

        // Restore Position
        if (Page.GraphPosition != FVector2D::ZeroVector)
        {
            Node->NodePosX = Page.GraphPosition.X;
            Node->NodePosY = Page.GraphPosition.Y;
        }
        else
        {
            Node->NodePosX = AutoX;
            Node->NodePosY = AutoY;
            AutoX += Spacing;
        }

        NodeMap.Add(Node->PageId, Node);
    }

    // --- PHASE 2: Connect Wires (Visualizing the Gotos) ---
    for (const auto& Page : Conversation->Pages)
    {
        UConversationGraphNode* FromNode = NodeMap.FindRef(Page.PageId);
        if (!FromNode) continue;

        for (const auto& Choice : Page.Choices)
        {
            FString TargetPageName;
            
            // Check Tag "goto"
            if (const FString* GotoVal = Choice.Tags.Find("goto"))
            {
                TargetPageName = *GotoVal;
            }

            if (!TargetPageName.IsEmpty())
            {
                const FName TargetFName(*TargetPageName);
                UConversationGraphNode* ToNode = NodeMap.FindRef(TargetFName);

                if (ToNode)
                {
                    UEdGraphPin* OutPin = FromNode->FindPin(TEXT("Out"));
                    UEdGraphPin* InPin  = ToNode->FindPin(TEXT("In"));

                    if (OutPin && InPin)
                    {
                        // Note: If you have 2 choices pointing to different nodes,
                        // this will draw 2 wires from the same "Out" pin.
                        // This is valid, but visually overlaps.
                        OutPin->MakeLinkTo(InPin);
                    }
                }
            }
        }
    }

    ConversationGraph->NotifyGraphChanged();

    // Unlock
    bIsSyncing = false;
    
    // 4. SET THE LOCK (CRITICAL: Prevents re-running)
    bGraphBuilt = true; 
}


// ============================================================================
// SYNC GRAPH → ASSET
// ============================================================================
void FConversationAssetEditor::SyncGraphBackToConversation()
{
    if (bIsSyncing) return;
    if (!Conversation || !ConversationGraph) return;

    bIsSyncing = true;
    Conversation->Modify();

    // ------------------------------------------------------------------------
    // Merge model.
    //
    // The graph is NOT the sole source of truth for the asset. Pages can also be
    // created and edited in the Craft tab, which does not create graph nodes, and
    // the graph node only ever carries a subset of a page (first line, speaker,
    // page tags, choices, cinematic). So this function merges the graph onto the
    // existing pages rather than rebuilding from the graph alone.
    //
    // Three failure modes this has to survive, all of which silently destroyed
    // user work in earlier revisions:
    //
    //   1. A page authored in the Craft tab has no graph node. It must survive
    //      the sync instead of being dropped on the floor. (Pages are matched and
    //      consumed below; anything left unconsumed is re-appended at the end.)
    //
    //   2. A node was renamed, so the node's PageId no longer matches its page.
    //      We fall back to Node->PreviousPageId, which the rename paths and
    //      PreEditChange() record for exactly this purpose.
    //
    //   3. Two nodes share a PageId (reachable via paste, duplicate, or a blanked
    //      title). Matching is one-shot per page, so the second node no longer
    //      cannibalises the first node's page; it is disambiguated with a fresh id
    //      and reported.
    // ------------------------------------------------------------------------

    TArray<FNB_DialoguePage> SourcePages = MoveTemp(Conversation->Pages);
    Conversation->Pages.Empty(SourcePages.Num());

    // PageId -> every index carrying that id, in declaration order. A TArray of
    // indices rather than a single index because SourcePages may itself already
    // contain duplicates from an asset saved by an older build.
    TMap<FName, TArray<int32>> PageIndicesById;
    for (int32 i = 0; i < SourcePages.Num(); ++i)
    {
        PageIndicesById.FindOrAdd(SourcePages[i].PageId).Add(i);
    }

    TBitArray<> Consumed(false, SourcePages.Num());

    // Claims the first unconsumed page carrying Id, or INDEX_NONE.
    auto ClaimPageById = [&PageIndicesById, &Consumed](const FName& Id) -> int32
    {
        if (Id.IsNone()) return INDEX_NONE;
        if (const TArray<int32>* Indices = PageIndicesById.Find(Id))
        {
            for (int32 Index : *Indices)
            {
                if (!Consumed[Index])
                {
                    Consumed[Index] = true;
                    return Index;
                }
            }
        }
        return INDEX_NONE;
    };

    TSet<FName> SeenNodeIds;
    TArray<FString> DuplicateReports;

    for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
    {
        UConversationGraphNode* Node = Cast<UConversationGraphNode>(RawNode);
        if (!Node) continue;

        // ---- Guard 3: never let two nodes resolve to the same PageId. ----
        if (Node->PageId.IsNone() || SeenNodeIds.Contains(Node->PageId))
        {
            const FName Original = Node->PageId;
            FName Unique;
            do
            {
                Unique = FName(*FString::Printf(TEXT("Page_%s"),
                    *FGuid::NewGuid().ToString().Left(8)));
            } while (SeenNodeIds.Contains(Unique) || PageIndicesById.Contains(Unique));

            Node->Modify();
            Node->PageId = Unique;
            Node->PreviousPageId = NAME_None; // genuinely a new page, not a rename

            // Deliberately NOT rewriting `goto` tags or StartPageId here.
            //
            // This branch only fires for a node with a blank title (nothing can
            // reference it by name) or for the SECOND node claiming a name the first
            // node already holds. In the duplicate case the first node keeps the name,
            // so every existing reference still resolves to it -- which is almost
            // certainly what the author meant. Repointing them at the freshly
            // disambiguated node would silently redirect the conversation instead.
            // The dialog below tells the author to check the references themselves.

            DuplicateReports.Add(FString::Printf(TEXT("  '%s'  ->  '%s'"),
                Original.IsNone() ? TEXT("(no title)") : *Original.ToString(),
                *Unique.ToString()));
        }
        SeenNodeIds.Add(Node->PageId);

        // ---- Guard 2: match by pre-rename id FIRST, then by current id. ----
        //
        // Order matters. If this node was renamed, its data lives on the page filed
        // under PreviousPageId; the page under the NEW id, if one exists, belongs to
        // some other node. Renaming onto an occupied name is explicitly supported
        // (see the collision branch in RequestRenameNode), so checking the current id
        // first would let a renamed node steal another node's page and leave that node
        // to be rebuilt from scratch -- losing exactly the lines this guard exists to
        // protect.
        int32 SourceIndex = INDEX_NONE;
        if (!Node->PreviousPageId.IsNone())
        {
            SourceIndex = ClaimPageById(Node->PreviousPageId);
        }
        if (SourceIndex == INDEX_NONE)
        {
            SourceIndex = ClaimPageById(Node->PageId);
        }
        Node->PreviousPageId = NAME_None; // consumed

        if (SourceIndex != INDEX_NONE)
        {
            // Merge: update only the fields the graph owns, preserve the rest
            FNB_DialoguePage& PageData =
                Conversation->Pages.Add_GetRef(MoveTemp(SourcePages[SourceIndex]));
            PageData.PageId = Node->PageId;

            // Position
            PageData.GraphPosition.X = Node->NodePosX;
            PageData.GraphPosition.Y = Node->NodePosY;

            // First line speaker & text (graph only knows the first line).
            //
            // A page with no lines is legitimate -- a choice-only hub, for instance --
            // and the node displays EmptyPagePlaceholder for it. Materialising that
            // placeholder as a real line would put the literal string "(Empty page)"
            // in front of the player, so leave genuinely empty pages empty.
            //
            // The placeholder check is deliberately independent of whether the page has
            // lines. A node's cached DialogueText goes stale as soon as the Craft tab
            // edits the page (BuildGraphFromConversation is latched by bGraphBuilt and
            // never re-runs), so a node still showing the placeholder can be sitting
            // over a page that now has real dialogue. Writing back in that case would
            // replace the author's line with the literal "(Empty page)".
            const bool bNodeTextIsPlaceholder =
                Node->DialogueText.Equals(NarrativeBridge::EmptyPagePlaceholder, ESearchCase::CaseSensitive);
            const bool bNodeHasNothingToSay = bNodeTextIsPlaceholder || Node->DialogueText.IsEmpty();

            if (PageData.Lines.Num() == 0 && bNodeHasNothingToSay && Node->Speaker.IsNone())
            {
                // Genuinely empty page, e.g. a choice-only hub. Leave it empty.
            }
            else
            {
                if (PageData.Lines.Num() == 0) PageData.Lines.AddDefaulted();
                PageData.Lines[0].Speaker = Node->Speaker;
                if (!bNodeTextIsPlaceholder)
                {
                    PageData.Lines[0].Text = FText::FromString(Node->DialogueText);
                }
            }
            // Sound, LocalizationKey, and line-level Tags on Lines[0] are preserved.
            // Lines[1..N] are fully preserved.

            // Sound
            PageData.Sound = Node->Sound;

            // Cinematic
            PageData.Cinematic.CameraTag        = Node->CameraTag;
            PageData.Cinematic.BlendTime         = Node->CameraBlendTime;
            PageData.Cinematic.CameraShake       = Node->CameraShake;
            PageData.Cinematic.CameraShakeScale  = Node->CameraShakeScale;
            PageData.Cinematic.ShowActorTags     = Node->ShowActorTags;
            PageData.Cinematic.HideActorTags     = Node->HideActorTags;

            // Page-level tags
            PageData.Tags.Empty();
            for (const auto& Pair : Node->Tags)
            {
                PageData.Tags.Add(Pair.Key, Pair.Value);
            }

            // Choices
            PageData.Choices = Node->Choices;
        }
        else
        {
            // Brand-new node with no prior asset data — create fresh
            FNB_DialoguePage& PageData = Conversation->Pages.AddDefaulted_GetRef();
            PageData.PageId = Node->PageId;

            PageData.GraphPosition.X = Node->NodePosX;
            PageData.GraphPosition.Y = Node->NodePosY;

            // Same placeholder guard as the merge branch above.
            if (!Node->DialogueText.Equals(NarrativeBridge::EmptyPagePlaceholder, ESearchCase::CaseSensitive)
                || !Node->Speaker.IsNone())
            {
                PageData.Lines.AddDefaulted();
                PageData.Lines[0].Speaker = Node->Speaker;
                if (!Node->DialogueText.Equals(NarrativeBridge::EmptyPagePlaceholder, ESearchCase::CaseSensitive))
                {
                    PageData.Lines[0].Text = FText::FromString(Node->DialogueText);
                }
            }

            PageData.Sound = Node->Sound;

            // Cinematic
            PageData.Cinematic.CameraTag        = Node->CameraTag;
            PageData.Cinematic.BlendTime         = Node->CameraBlendTime;
            PageData.Cinematic.CameraShake       = Node->CameraShake;
            PageData.Cinematic.CameraShakeScale  = Node->CameraShakeScale;
            PageData.Cinematic.ShowActorTags     = Node->ShowActorTags;
            PageData.Cinematic.HideActorTags     = Node->HideActorTags;

            for (const auto& Pair : Node->Tags)
            {
                PageData.Tags.Add(Pair.Key, Pair.Value);
            }

            PageData.Choices = Node->Choices;
        }

        // NOTE: We intentionally do NOT inject a synthetic "Next" choice here.
        // Pages with no author-defined choices are terminal — PreviewAdvance()
        // calls StopPreview() for them, and the Preview tab's own Next button
        // calls PreviewAdvance() directly. Injecting a goto here caused terminal
        // pages to appear non-terminal, keeping bActive=true and CurrentChoices
        // populated, which triggered reactive choice re-renders on state changes.
    }

    // ------------------------------------------------------------------------
    // Guard 1: rescue pages that no graph node claimed.
    //
    // These are almost always pages authored in the Craft tab, which does not
    // create graph nodes. Before this block they were dropped -- meaning Ctrl+S
    // deleted them -- so anything unconsumed is appended back here, and a node is
    // created for it so the graph and the asset agree from now on.
    // ------------------------------------------------------------------------
    int32 RescuedCount = 0;
    int32 DroppedCount = 0;

    // Rescued nodes are laid out to the right of everything already placed, rather than
    // all landing on top of each other at the origin (Craft-tab pages have no position).
    float NextRescueX = 0.f;
    float NextRescueY = 0.f;
    for (const FNB_DialoguePage& Placed : Conversation->Pages)
    {
        NextRescueX = FMath::Max(NextRescueX, static_cast<float>(Placed.GraphPosition.X));
    }
    NextRescueX += 400.f;

    for (int32 i = 0; i < SourcePages.Num(); ++i)
    {
        if (Consumed[i]) continue;

        // An unclaimed page whose node the user just deleted is not an orphan to rescue
        // -- it is a deletion to honour. Without this the next save would undo the
        // delete and put the node back.
        if (DeletedPageIds.Contains(SourcePages[i].PageId))
        {
            ++DroppedCount;
            continue;
        }

        FNB_DialoguePage& Rescued = Conversation->Pages.Add_GetRef(MoveTemp(SourcePages[i]));

        // Guarantee a usable, unique id before it goes back into the asset.
        if (Rescued.PageId.IsNone() || SeenNodeIds.Contains(Rescued.PageId))
        {
            FName Unique;
            do
            {
                Unique = FName(*FString::Printf(TEXT("Page_%s"),
                    *FGuid::NewGuid().ToString().Left(8)));
            } while (SeenNodeIds.Contains(Unique));
            Rescued.PageId = Unique;
        }
        SeenNodeIds.Add(Rescued.PageId);
        ++RescuedCount;

        // Give it a node so it is visible and editable in the graph, and so the
        // next sync round-trips it through the normal merge path.
        if (ConversationGraph)
        {
            ConversationGraph->Modify();
            UConversationGraphNode* NewNode = NewObject<UConversationGraphNode>(ConversationGraph);
            NewNode->CreateNewGuid();
            NewNode->PageId = Rescued.PageId;

            // (0,0) means "never been placed" -- auto-lay-out instead of stacking every
            // rescued node on top of whatever already sits at the origin.
            if (Rescued.GraphPosition.IsNearlyZero())
            {
                Rescued.GraphPosition.X = NextRescueX;
                Rescued.GraphPosition.Y = NextRescueY;
                NextRescueY += 250.f;
            }
            NewNode->NodePosX = Rescued.GraphPosition.X;
            NewNode->NodePosY = Rescued.GraphPosition.Y;

            if (Rescued.Lines.Num() > 0)
            {
                NewNode->Speaker = Rescued.Lines[0].Speaker;
                NewNode->DialogueText = Rescued.Lines[0].Text.ToString();
            }
            else
            {
                NewNode->DialogueText = NarrativeBridge::EmptyPagePlaceholder;
            }

            for (const auto& Pair : Rescued.Tags)
            {
                NewNode->Tags.Add(Pair.Key, Pair.Value);
            }
            NewNode->Choices           = Rescued.Choices;
            NewNode->Sound             = Rescued.Sound;
            NewNode->CameraTag         = Rescued.Cinematic.CameraTag;
            NewNode->CameraBlendTime   = Rescued.Cinematic.BlendTime;
            NewNode->CameraShake       = Rescued.Cinematic.CameraShake;
            NewNode->CameraShakeScale  = Rescued.Cinematic.CameraShakeScale;
            NewNode->ShowActorTags     = Rescued.Cinematic.ShowActorTags;
            NewNode->HideActorTags     = Rescued.Cinematic.HideActorTags;

            NewNode->AllocateDefaultPins();
            ConversationGraph->AddNode(NewNode, /*bFromUI=*/false, /*bSelectNewNode=*/false);
        }
    }

    // Deletions have now been honoured for this round; start the next one clean.
    DeletedPageIds.Empty();

    if (RescuedCount > 0)
    {
        UE_LOG(LogTemp, Log,
            TEXT("[NarrativeBridge] Sync: adopted %d page(s) that had no graph node "
                 "(usually authored in the Craft tab). Nodes created for them."),
            RescuedCount);
    }

    if (DroppedCount > 0)
    {
        UE_LOG(LogTemp, Log,
            TEXT("[NarrativeBridge] Sync: removed %d page(s) whose node was deleted."),
            DroppedCount);
    }

    if (DuplicateReports.Num() > 0)
    {
        const FString Body = FString::Printf(
            TEXT("Narrative Bridge - Duplicate Page Names\n\n")
            TEXT("%d node(s) shared a page name with another node, or had no name.\n\n")
            TEXT("Duplicate page names cause pages to overwrite each other, so these were ")
            TEXT("given unique names:\n\n%s\n\n")
            TEXT("Rename them to something meaningful, and check that any 'goto' tags ")
            TEXT("pointing at the old name still go where you intended."),
            DuplicateReports.Num(),
            *FString::Join(DuplicateReports, TEXT("\n")));

        UE_LOG(LogTemp, Warning, TEXT("[NarrativeBridge] %s"), *Body);
        // Two-arg form on purpose: FMessageDialog::Open's const FText& title
        // overload only exists from UE 5.3, and the FText* form is deprecated in
        // later versions. Heading goes in the message body so this compiles on 5.2
        // and on every version after it.
        FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Body));
    }

    bIsSyncing = false;
}

// ============================================================================
// PREVIEW LOGIC
// ============================================================================
bool FConversationAssetEditor::PassesRequire(const TMap<FName, FString>& Tags) const
{
    // 1. If no requirement, show it.
    if (!Tags.Contains("require"))
    {
        return true;
    }

    // 2. If store missing, default to true (show it)
    if (!PreviewStateStore)
    {
        return true;
    }

    const FString& Requirement = Tags["require"];

    // 3. Check Logic
    bool bPassed = PreviewStateStore->CheckCondition(Requirement);

    // 4. LOGGING (Check Output Log to see why buttons hide)
    if (!bPassed)
    {
        UE_LOG(LogTemp, Warning, TEXT("Hiding Choice. Requirement Failed: [%s]"), *Requirement);
        
        // Debug: Print what the parser sees
        FString LHS, RHS;
        if (Requirement.Split("==", &LHS, &RHS))
        {
             // Optional: Print current values here if you want deeper debugging
        }
    }

    return bPassed;
}

void FConversationAssetEditor::ApplySetOrEvent(const TMap<FName, FString>& Tags)
{
    if (!PreviewStateStore)
        return;

    // Variables
    if (const FString* Set = Tags.Find("set"))
    {
        FString LHS, RHS;
        if (Set->Split(TEXT("="), &LHS, &RHS))
        {
            LHS.TrimStartAndEndInline();
            RHS.TrimStartAndEndInline();

            if      (RHS.Equals("true",  ESearchCase::IgnoreCase))  PreviewStateStore->SetBool(*LHS, true);
            else if (RHS.Equals("false", ESearchCase::IgnoreCase))  PreviewStateStore->SetBool(*LHS, false);
            else if (RHS.IsNumeric())                               PreviewStateStore->SetInt (*LHS, FCString::Atoi(*RHS));
            else                                                    PreviewStateStore->SetStr (*LHS, RHS);
        }
    }

    // Quest events
    for (const auto& KVP : Tags)
    {
        const FName& Key = KVP.Key;
        const FName QuestName(*KVP.Value);

        if      (Key == "QuestStart")    PreviewStateStore->StartQuest(QuestName);
        else if (Key == "QuestComplete") PreviewStateStore->CompleteQuest(QuestName);
        else if (Key == "QuestFail")     PreviewStateStore->FailQuest(QuestName);
        else if (Key == "QuestAbandon")  PreviewStateStore->AbandonQuest(QuestName);
    }

    // Tag summary
    CurrentTagSummary.Reset();
    for (const auto& Pair : Tags)
        CurrentTagSummary += FString::Printf(TEXT("%s=%s; "), *Pair.Key.ToString(), *Pair.Value);
}

void FConversationAssetEditor::StartPreviewFromStart()
{
    if (!Conversation) return;

    // Reset dialogue cursor only — preserve State & Tags so that
    // "Start From Beginning" runs the conversation from page 1 with
    // whatever world state is currently set in the State panel.
    // Use the Clear State button to wipe variables manually.
    StopPreview(false);
    SyncGraphBackToConversation();

    // Ensure store exists (first run)
    if (!PreviewStateStore)
        PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());

    // Always start from the literal first page (StartPageId), not smart start.
    // Smart start is what Test Current State does.
    PreviewState.CurrentPageId = Conversation->StartPageId;
    PreviewState.LineIndex = 0;
    PreviewState.bActive = true;

    CurrentTagSummary.Reset();
    ChatEntries.Reset();
    if (ChatListView.IsValid()) ChatListView->RequestListRefresh();

    RebuildStatePanel();
    PreviewAdvance();
}


void FConversationAssetEditor::StartPreviewFromSelection()
{
    if (!GraphEditorWidget.IsValid() || !Conversation)
        return;

    SyncGraphBackToConversation();
    
    const auto Selection = GraphEditorWidget->GetSelectedNodes();

    for (auto* Obj : Selection)
    {
        if (auto* Node = Cast<UConversationGraphNode>(Obj))
        {
            PreviewState.CurrentPageId = Node->PageId;
            PreviewState.LineIndex = 0;
            PreviewState.bActive = true;
            PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());
            PreviewAdvance();
            return;
        }
    }

    StartPreviewFromStart();
}

void FConversationAssetEditor::StartSmartPreview()
{
    if (!Conversation) return;

    // 1. Sync Graph (Safe, doesn't touch Store)
    SyncGraphBackToConversation();

    // 2. Stop UI logic, but PASS 'FALSE' to preserve the Store data!
    StopPreview(false); 

    // 3. Store Safety Check
    if (!PreviewStateStore)
    {
        // This should rarely happen if Init works, but if it does, we lose data.
        PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());
    }

    // 4. FIND BEST NODE
    FName BestNodeID = Conversation->StartPageId;
    int32 BestScore = -1;

    for (const auto& Page : Conversation->Pages)
    {
        // CRITICAL: PassesRequire uses the Store. If Store was wiped, this returns default (true).
        // Since we passed 'false' to StopPreview, Store data is preserved.
        if (PassesRequire(Page.Tags))
        {
            int32 Score = Page.Tags.Contains("require") ? 1 : 0;
            if (Score > BestScore)
            {
                BestScore = Score;
                BestNodeID = Page.PageId;
            }
        }
    }

    // 5. Start
    PreviewState.CurrentPageId = BestNodeID;
    PreviewState.LineIndex = 0;
    PreviewState.bActive = true;

    UE_LOG(LogTemp, Log, TEXT("Smart Start jumping to: %s"), *BestNodeID.ToString());

    // 6. Advance & Refresh UI
    PreviewAdvance();
    RebuildStatePanel(); // Ensure UI reflects the (preserved) store
}


void FConversationAssetEditor::StopPreview(bool bClearState)
{
    PreviewState = FPreviewState();
    
    CurrentChoices.Reset();
    ChatEntries.Reset();
    
    if (ChoiceContainer.IsValid()) ChoiceContainer->ClearChildren();
    if (ChatListView.IsValid()) ChatListView->RequestListRefresh();

    UpdateActiveNode(NAME_None);
    CurrentTagSummary = TEXT("");

    // Only wipe data if requested, but NEVER destroy the object instance
    if (bClearState && PreviewStateStore)
    {
        PreviewStateStore->ResetAllState(); // Ensure this function exists in Store .h
    }

    RebuildStatePanel();
}


// ============================================================================
// DIALOGUE EDIT METHODS
// ============================================================================
void FConversationAssetEditor::AppendPreviewLine(const FNB_DialogueLine& Line)
{
    auto Entry = MakeShared<FConversationPreviewEntry>();
    Entry->Speaker = FText::FromName(Line.Speaker);
    Entry->Text = Line.Text;

    // Store origin for editing
    Entry->PageId = PreviewState.CurrentPageId;
    Entry->LineIndex = PreviewState.LineIndex - 1; // -1 because index incremented in loop

    ChatEntries.Add(Entry);
    if (ChatListView.IsValid())
    {
        ChatListView->RequestListRefresh();
        ChatListView->RequestScrollIntoView(Entry);
    }

    // Play voice audio in the editor preview
    if (Line.Sound && GEditor)
    {
        UAudioComponent* PreviewComp = GEditor->ResetPreviewAudioComponent(Line.Sound);
        if (PreviewComp)
        {
            PreviewComp->Play();
        }
    }
}

void FConversationAssetEditor::RefreshChoiceButtons(const TArray<FNB_DialogueChoice>& Choices)
{
    CurrentChoices = Choices;

    if (!ChoiceContainer.IsValid()) return;
    ChoiceContainer->ClearChildren();

    int32 Index = 0;

    for (const auto& Choice : CurrentChoices)
    {
        if (!PassesRequire(Choice.Tags))
        {
            Index++;
            continue;
        }

        TSharedPtr<SInlineEditableTextBlock> EditableTextWidget;

        ChoiceContainer->AddSlot()
        .AutoHeight()
        .Padding(2.0f)
        [
            SNew(SBorder)
            .Padding(2.0f)
            .BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
            [
                SNew(SHorizontalBox)

                // 1. PLAY BUTTON (Advances Dialogue)
                + SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 4, 0)
                [
                    SNew(SButton)
                    .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                    .ToolTipText(FText::FromString("Select this choice"))
                    .ContentPadding(FMargin(2, 2))
                    .OnClicked_Lambda([this, Index]()
                    {
                        PreviewChoose(Index);
                        return FReply::Handled();
                    })
                    [
                        SNew(SImage)
                        .Image(FAppStyle::Get().GetBrush("Icons.CircleArrowRight"))
                        .ColorAndOpacity(FSlateColor(FLinearColor(0.4f, 1.0f, 0.4f))) // Green Arrow
                    ]
                ]

                // 2. TEXT (Editable, fills space)
                + SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
                [
                    SAssignNew(EditableTextWidget, SInlineEditableTextBlock)
                    .Text(Choice.Text)
                    .Style(FAppStyle::Get(), "Graph.Node.NodeTitleInlineEditableText")
                    .OnTextCommitted_Lambda([this, Index](const FText& NewText, ETextCommit::Type CommitType)
                    {
                        if (!Conversation || !PreviewState.bActive) return;
                        
                        // Find Node and Update
                        for (UEdGraphNode* GNode : ConversationGraph->Nodes)
                        {
                            if (auto* CNode = Cast<UConversationGraphNode>(GNode))
                            {
                                if (CNode->PageId == PreviewState.CurrentPageId)
                                {
                                    CNode->Modify();
                                    if (CNode->Choices.IsValidIndex(Index))
                                    {
                                        CNode->Choices[Index].Text = NewText;
                                    }
                                    
                                    SyncGraphBackToConversation();
                                    ConversationGraph->NotifyGraphChanged();
                                    // Refresh UI
                                    RefreshChoiceButtons(CNode->Choices); 
                                    break;
                                }
                            }
                        }
                    })
                ]

                // 3. PENCIL (Triggers Edit Mode)
                /*+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0, 0, 0)
                [
                    SNew(SButton)
                                 .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                                 .ToolTipText(FText::FromString("Edit Text"))
                                 .ContentPadding(FMargin(2))
                                 .IsFocusable(false) // <--- CRITICAL FIX
                                 .OnClicked_Lambda([EditableTextWidget]()
                                 {
                                     if (EditableTextWidget.IsValid())
                                     {
                                         EditableTextWidget->EnterEditingMode();
                                         FSlateApplication::Get().SetUserFocus(
                                             0, EditableTextWidget, EFocusCause::SetDirectly);
                                     }
                                     return FReply::Handled();
                                 })
                    [
                        SNew(SImage)
                        .Image(FAppStyle::Get().GetBrush("Icons.Edit"))
                        .ColorAndOpacity(FSlateColor::UseForeground())
                    ]
                ]*/


                // 4. DELETE (X)
                + SHorizontalBox::Slot().AutoWidth().Padding(2, 0, 0, 0)
                [
                    SNew(SButton)
                    .ButtonStyle(FAppStyle::Get(), "SimpleButton")
                    .ToolTipText(FText::FromString("Remove Choice"))
                    .ContentPadding(FMargin(2))
                    .OnClicked_Lambda([this, Index]()
                    {
                        EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, FText::FromString("Delete this choice?"));
                        if (Result == EAppReturnType::Yes)
                        {
                            for (UEdGraphNode* GNode : ConversationGraph->Nodes)
                            {
                                if (auto* CNode = Cast<UConversationGraphNode>(GNode))
                                {
                                    if (CNode->PageId == PreviewState.CurrentPageId)
                                    {
                                        CNode->Modify();
                                        if (CNode->Choices.IsValidIndex(Index))
                                        {
                                            CNode->Choices.RemoveAt(Index);
                                        }
                                        SyncGraphBackToConversation();
                                        ConversationGraph->NotifyGraphChanged();
                                        RefreshChoiceButtons(CNode->Choices);
                                        break;
                                    }
                                }
                            }
                        }
                        return FReply::Handled();
                    })
                    [
                        SNew(SImage)
                        .Image(FAppStyle::Get().GetBrush("Icons.Delete"))
                        .ColorAndOpacity(FSlateColor(FLinearColor(1,0.5f,0.5f,0.5f)))
                    ]
                ]
            ]
        ];

        ++Index;
    }
}


void FConversationAssetEditor::PreviewAdvance()
{
    if (!PreviewState.bActive || !Conversation) return;

    const auto* Page = Conversation->FindPage(PreviewState.CurrentPageId);
    if (!Page)
    {
        StopPreview();
        return;
    }

    // Make sure any require tags on the node are satisfied before showing it.
    if (!PassesRequire(Page->Tags))
    {
        UE_LOG(LogTemp, Warning, TEXT("Preview Stopped. Node [%s] failed requirement check."), *Page->PageId.ToString());
        StopPreview();
        return;
    }

    UpdateActiveNode(Page->PageId);
    ApplySetOrEvent(Page->Tags);
    
    // UPDATE UI NOW (So we see state changes immediately)
    RebuildStatePanel();

    while (PreviewState.LineIndex < Page->Lines.Num())
    {
        const auto& Line = Page->Lines[PreviewState.LineIndex++];
        
        // Skip lines that fail requirements (if lines have tags)
        if (!PassesRequire(Line.Tags)) continue;

        AppendPreviewLine(Line);

        // If we just showed the last line, AND there are choices, show them now.
        if (PreviewState.LineIndex == Page->Lines.Num() && Page->Choices.Num() > 0)
        {
            RefreshChoiceButtons(Page->Choices);
        }

        // CRITICAL: Return here to wait for user input (Next button or Choice click).
        // Do NOT fall through to StopPreview.
        return; 
    }

    // If we ran out of lines, show choices
    if (Page->Choices.Num() > 0)
    {
        RefreshChoiceButtons(Page->Choices);
        return;
    }

    // Only stop if there are NO lines left and NO choices.
    StopPreview(false); // keep state alive
}

void FConversationAssetEditor::PreviewChoose(int32 ChoiceIndex)
{
    if (!Conversation || !PreviewState.bActive) return;

    const auto* Page = Conversation->FindPage(PreviewState.CurrentPageId);
    if (!Page || !Page->Choices.IsValidIndex(ChoiceIndex)) return;

    const auto& Choice = Page->Choices[ChoiceIndex];

    // 1. Execute Logic
    ApplySetOrEvent(Choice.Tags);

    // 2. CLEAR UI (The Fix)
    // Remove buttons immediately so they don't linger while the next page loads
    if (ChoiceContainer.IsValid())
    {
        ChoiceContainer->ClearChildren();
    }

    // 3. Navigate
    if (const FString* Goto = Choice.Tags.Find("goto"))
    {
        PreviewState.CurrentPageId = FName(**Goto);
        PreviewState.LineIndex = 0;
        PreviewAdvance();
    }
    else
    {
        StopPreview(false);
    }
}


// ============================================================================
// NODE SELECTION HIGHLIGHT
// ============================================================================
void FConversationAssetEditor::UpdateActiveNode(const FName& PageId)
{
    if (!ConversationGraph || !GraphEditorWidget.IsValid())
        return;

    GraphEditorWidget->ClearSelectionSet();

    for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
    {
        if (auto* Node = Cast<UConversationGraphNode>(RawNode))
        {
            Node->bIsActiveNode = (Node->PageId == PageId);

            if (Node->bIsActiveNode)
            {
                GraphEditorWidget->SetNodeSelection(Node, true);
                GraphEditorWidget->JumpToNode(Node);
            }
        }
    }

    ConversationGraph->NotifyGraphChanged();
}


// ============================================================================
// UI Helpers
// ============================================================================
TSharedRef<ITableRow> FConversationAssetEditor::GenerateChatRow(TSharedPtr<FConversationPreviewEntry> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
    // Holder for the inline text block so the button can talk to it
    TSharedPtr<SInlineEditableTextBlock> EditableTextWidget;

    return SNew(STableRow<TSharedPtr<FConversationPreviewEntry>>, OwnerTable)
    [
        SNew(SHorizontalBox)
        
        // 1. Speaker Name
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,5,0)
        [
            SNew(STextBlock)
            .Text(FText::Format(FText::FromString("{0}:"), InItem->Speaker))
            .ColorAndOpacity(FLinearColor::Gray)
        ]

        // 2. Editable Dialogue
        + SHorizontalBox::Slot().FillWidth(1.0f)
        [
            SNew(SBorder)
            .BorderImage(FAppStyle::GetBrush("NoBorder"))
            .Padding(0)
            .OnMouseButtonDown_Lambda([EditableTextWidget](const FGeometry&, const FPointerEvent& Event)
            {
                if (Event.GetEffectingButton() == EKeys::LeftMouseButton && EditableTextWidget.IsValid())
                {
                    // If already editing, clicking does nothing (keeps focus)
                    if (!EditableTextWidget->IsInEditMode())
                    {
                        EditableTextWidget->EnterEditingMode();
                        FSlateApplication::Get().SetUserFocus(0, EditableTextWidget, EFocusCause::SetDirectly);
                    }
                    return FReply::Handled();
                }
                return FReply::Unhandled();
            })
            [
                SAssignNew(EditableTextWidget, SInlineEditableTextBlock)
                .Text(InItem->Text)
                .OnTextCommitted_Lambda([this, InItem](const FText& NewText, ETextCommit::Type)
                {
                    if (Conversation)
                    {
                        for (auto& Page : Conversation->Pages)
                        {
                            if (Page.PageId == InItem->PageId)
                            {
                                if (Page.Lines.IsValidIndex(InItem->LineIndex))
                                {
                                    Conversation->Modify();
                                    Page.Lines[InItem->LineIndex].Text = NewText;
                                    InItem->Text = NewText;
                                    
                                    for(UEdGraphNode* GNode : ConversationGraph->Nodes)
                                    {
                                        if(auto* CNode = Cast<UConversationGraphNode>(GNode))
                                        {
                                            if(CNode->PageId == InItem->PageId)
                                            {
                                                CNode->Modify();
                                                CNode->DialogueText = NewText.ToString();
                                                ConversationGraph->NotifyGraphChanged();
                                                break;
                                            }
                                        }
                                    }
                                }
                                break;
                            }
                        }
                    }
                })
            ]
        ]

        // 3. EDIT / COMMIT BUTTON (The Logic Change)
        + SHorizontalBox::Slot().AutoWidth().Padding(4, 0, 0, 0)
        [
            SNew(SButton)
            .ButtonStyle(FAppStyle::Get(), "SimpleButton")
            // Dynamic Tooltip: Edit vs Save
            .ToolTipText_Lambda([EditableTextWidget]() 
            {
                if (EditableTextWidget.IsValid() && EditableTextWidget->IsInEditMode())
                    return FText::FromString("Save Changes (Commit)");
                return FText::FromString("Edit Line");
            })
            .ContentPadding(FMargin(1))
            .IsFocusable(false) // Keeps focus on the text box
            .OnClicked_Lambda([EditableTextWidget]()
            {
                if (EditableTextWidget.IsValid())
                {
                    if (EditableTextWidget->IsInEditMode())
                    {
                        // If showing Checkmark, clicking means "Commit"
                        EditableTextWidget->ExitEditingMode();
                    }
                    else
                    {
                        // If showing Pencil, clicking means "Edit"
                        EditableTextWidget->EnterEditingMode();
                        FSlateApplication::Get().SetUserFocus(0, EditableTextWidget, EFocusCause::SetDirectly);
                    }
                }
                return FReply::Handled();
            })
            [
                SNew(SImage)
                // Dynamic Icon: Check vs Pencil
                .Image_Lambda([EditableTextWidget]() -> const FSlateBrush*
                {
                    if (EditableTextWidget.IsValid() && EditableTextWidget->IsInEditMode())
                    {
                        return FAppStyle::Get().GetBrush("Icons.Check"); // Checkmark
                    }
                    return FAppStyle::Get().GetBrush("Icons.Edit"); // Pencil
                })
                // Dynamic Color: Green vs Subtle Gray
                .ColorAndOpacity_Lambda([EditableTextWidget]() -> FSlateColor
                {
                    if (EditableTextWidget.IsValid() && EditableTextWidget->IsInEditMode())
                    {
                        return FLinearColor(0.2f, 1.0f, 0.2f); // Bright Green
                    }
                    return FLinearColor(1, 1, 1, 0.5f); // Subtle Gray
                })
            ]
        ]

        // 4. DELETE BUTTON
        + SHorizontalBox::Slot().AutoWidth().Padding(2, 0, 0, 0)
        [
            SNew(SButton)
            .ButtonStyle(FAppStyle::Get(), "SimpleButton")
            .ToolTipText(FText::FromString("Delete Line"))
            .ContentPadding(FMargin(1))
            .IsFocusable(false)
            .OnClicked_Lambda([this, InItem]()
            {
                EAppReturnType::Type Result = FMessageDialog::Open(EAppMsgType::YesNo, FText::FromString("Delete this dialogue line?"));
                if (Result == EAppReturnType::Yes && Conversation)
                {
                    for (auto& Page : Conversation->Pages)
                    {
                        if (Page.PageId == InItem->PageId)
                        {
                            if (Page.Lines.IsValidIndex(InItem->LineIndex))
                            {
                                Conversation->Modify();
                                Page.Lines.RemoveAt(InItem->LineIndex);
                                
                                for(UEdGraphNode* GNode : ConversationGraph->Nodes)
                                {
                                    if(auto* CNode = Cast<UConversationGraphNode>(GNode))
                                    {
                                        if(CNode->PageId == InItem->PageId)
                                        {
                                            CNode->Modify();
                                            CNode->DialogueText = (Page.Lines.Num() > 0) ? Page.Lines[0].Text.ToString() : TEXT("(Empty)");
                                            break;
                                        }
                                    }
                                }
                                ChatEntries.Remove(InItem);
                                if(ChatListView.IsValid()) ChatListView->RequestListRefresh();
                            }
                            break;
                        }
                    }
                }
                return FReply::Handled();
            })
            [
                SNew(SImage)
                .Image(FAppStyle::Get().GetBrush("Icons.Delete"))
                .ColorAndOpacity(FSlateColor(FLinearColor(1,0.5f,0.5f,0.5f)))
            ]
        ]
    ];
}




FText FConversationAssetEditor::GetTagSummaryText() const
{
    if (CurrentTagSummary.IsEmpty())
        return FText::FromString("Tags: (none)");

    return FText::FromString("Tags: " + CurrentTagSummary);
}


FText FConversationAssetEditor::GetBoolStateText() const
{
    if (!PreviewStateStore) return FText::FromString("(Preview Not Started)");

    FString Out;
    for (const auto& Pair : PreviewStateStore->GetBoolVars())
    {
        Out += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), Pair.Value ? TEXT("true") : TEXT("false"));
    }

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetIntStateText() const
{
    if (!PreviewStateStore) return FText::FromString("(Preview Not Started)");

    FString Out;
    for (const auto& Pair : PreviewStateStore->GetIntVars())
    {
        Out += FString::Printf(TEXT("%s = %d\n"), *Pair.Key.ToString(), Pair.Value);
    }

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetStrStateText() const
{
    if (!PreviewStateStore) return FText::FromString("(Preview Not Started)");

    FString Out;
    for (const auto& Pair : PreviewStateStore->GetStrVars())
    {
        Out += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), *Pair.Value);
    }

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetQuestStateText() const
{
    if (!PreviewStateStore) return FText::FromString("(Preview Not Started)");

    FString Out;
    for (const auto& Pair : PreviewStateStore->GetQuestStates())
    {
        FString StateStr;
        switch (Pair.Value.State)
        {
        case EQuestStageState::None:      StateStr = "None"; break;
        case EQuestStageState::Started:   StateStr = "Started"; break;
        case EQuestStageState::Completed: StateStr = "Completed"; break;
        case EQuestStageState::Failed:    StateStr = "Failed"; break;
        case EQuestStageState::Abandoned: StateStr = "Abandoned"; break;
        }
        
        Out += FString::Printf(TEXT("%s : %s (Stage %d)\n"), *Pair.Key.ToString(), *StateStr, Pair.Value.CurrentStage);
    }

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}


FString FConversationAssetEditor::GetSidecarJsonPath() const
{
    if (!Conversation) return FString();

    // Get the physical path of the uasset
    const FString PackagePath = Conversation->GetOutermost()->GetName();
    FString AbsPath = FPackageName::LongPackageNameToFilename(PackagePath, FPackageName::GetAssetPackageExtension());
    
    // Swap extension .uasset -> .json
    return FPaths::ChangeExtension(AbsPath, ".json");
}

void FConversationAssetEditor::SaveSidecarJson()
{
    if (!Conversation) return;

    FString JsonOutput;
    
    // This function IS static and handles the string conversion directly.
    if (FJsonObjectConverter::UStructToJsonObjectString(UConversationAsset::StaticClass(), Conversation, JsonOutput))
    {
        FString Path = GetSidecarJsonPath();
        if (FFileHelper::SaveStringToFile(JsonOutput, *Path))
        {
            // Optional: Log success to know it happened
             UE_LOG(LogTemp, Log, TEXT("Saved Sidecar: %s"), *Path);
        }
    }
}

void FConversationAssetEditor::LoadSidecarJson()
{
    if (!Conversation) return;

    FString Path = GetSidecarJsonPath();
    FString JsonContent;

    // 1. Load File from Disk
    if (FFileHelper::LoadFileToString(JsonContent, *Path))
    {
        // 2. Parse String -> FJsonObject
        TSharedPtr<FJsonObject> JsonObject;
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonContent);

        if (FJsonSerializer::Deserialize(Reader, JsonObject) && JsonObject.IsValid())
        {
            const FScopedTransaction Transaction(FText::FromString("Import JSON Sidecar"));
            Conversation->Modify();

            // 3. Convert FJsonObject -> UObject (The Asset)
            // Use 'JsonObjectToUStruct' (Note: NOT 'String')
            if (FJsonObjectConverter::JsonObjectToUStruct(JsonObject.ToSharedRef(), UConversationAsset::StaticClass(), Conversation))
            {
                UE_LOG(LogTemp, Log, TEXT("Loaded Sidecar JSON. Rebuilding Graph..."));
                
                // 4. Force Graph Rebuild
                bGraphBuilt = false; // Unlock guard
                BuildGraphFromConversation(); // Re-read asset into graph nodes
                
                // 5. Sync back to ensure UI consistency
                SyncGraphBackToConversation();
                ConversationGraph->NotifyGraphChanged();

                // 6. Refresh the Craft tab so it reflects the new pages
                if (CrafterWidget.IsValid())
                    CrafterWidget->RefreshFromAsset();
            }
            else
            {
                FMessageDialog::Open(EAppMsgType::Ok, FText::FromString("Failed to convert JSON to Conversation Asset. Structure mismatch?"));
            }
        }
        else
        {
            FMessageDialog::Open(EAppMsgType::Ok, FText::FromString("Failed to parse JSON file. Check syntax (commas, brackets)."));
        }
    }
    else
    {
        FMessageDialog::Open(EAppMsgType::Ok, FText::FromString("JSON Sidecar file not found. Save the asset first to create one."));
    }
}


// ============================================================================
// Refresh all views after external data change (AI Apply, etc.)
// ============================================================================
void FConversationAssetEditor::RefreshAllViews()
{
    if (!Conversation) return;

    bGraphBuilt = false;
    BuildGraphFromConversation();
    SyncGraphBackToConversation();

    if (ConversationGraph)
        ConversationGraph->NotifyGraphChanged();

    if (CrafterWidget.IsValid())
        CrafterWidget->RefreshFromAsset();

    Conversation->MarkPackageDirty();
}

// ============================================================================
// SAVE
// ============================================================================
void FConversationAssetEditor::SaveAsset_Execute()
{
    // 1. Sync Graph -> Asset
    SyncGraphBackToConversation();
    
    // 2. Save Asset -> Disk (.uasset)
    FAssetEditorToolkit::SaveAsset_Execute();

    // 3. Save Asset -> JSON (.json)
    SaveSidecarJson();
}


#define LOCTEXT_NAMESPACE "ConversationAssetEditor"

void FConversationCommands::RegisterCommands()
{
    UI_COMMAND(AlignHorizontal, "Horizontal Align", "Align selected nodes in a row.", EUserInterfaceActionType::Button, FInputChord(EKeys::H));
    UI_COMMAND(AlignVertical, "Vertical Align", "Align selected nodes in a column.", EUserInterfaceActionType::Button, FInputChord(EKeys::V));
    UI_COMMAND(AlignGrid, "Grid Align", "Align selected nodes in a grid.", EUserInterfaceActionType::Button, FInputChord(EKeys::G));
}

#undef LOCTEXT_NAMESPACE