#include "ConversationAssetEditor.h"

#include "ConversationGraph.h"
#include "ConversationGraphSchema.h"
#include "ConversationGraphNode.h"

#include "DialogueRunnerComponent.h"
#include "NarrativePreviewQuestStore.h"
#include "NarrativeQuestSubsystem.h"

#include "AssetEditorModeManager.h"
#include "EdGraph/EdGraph.h"
#include "Editor.h"

#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Commands/UICommandList.h"
#include "GraphEditorActions.h"
#include "ScopedTransaction.h"
#include "Framework/Commands/GenericCommands.h"

#include "Styling/AppStyle.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SListView.h"


const FName FConversationAssetEditor::GraphTabId(TEXT("ConversationEditor_Graph"));
const FName FConversationAssetEditor::PreviewTabId(TEXT("ConversationEditor_Preview"));
const FName FConversationAssetEditor::StateTabId(TEXT("ConversationEditor_State"));


// ============================================================================
// Constructor
// ============================================================================
FConversationAssetEditor::FConversationAssetEditor()
{
    // Nothing required here now
}

FConversationAssetEditor::~FConversationAssetEditor()
{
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
void FConversationAssetEditor::InitConversationEditor(
    UConversationMock* InConversation,
    const EToolkitMode::Type Mode,
    const TSharedPtr<IToolkitHost>& InitToolkitHost)
{
    Conversation = InConversation;

    // Build EdGraph
    ConversationGraph = NewObject<UConversationGraph>(
        Conversation,
        TEXT("ConversationGraph"),
        RF_Transactional
    );
    ConversationGraph->Schema = UConversationGraphSchema::StaticClass();

    BuildGraphFromConversation();

    // Prepare graph commands (Delete etc.)
    BindGraphEvents();

    // Build tabs UI
    const auto Layout = FTabManager::NewLayout("ConversationEditor_Layout")
        ->AddArea(
            FTabManager::NewPrimaryArea()
            ->SetOrientation(Orient_Vertical)
            ->Split(
                FTabManager::NewStack()
                ->AddTab(GraphTabId, ETabState::OpenedTab)
                ->SetHideTabWell(true)
                ->SetSizeCoefficient(0.65f)
            )
            ->Split(
                FTabManager::NewSplitter()
                ->SetOrientation(Orient_Horizontal)
                ->Split(FTabManager::NewStack()->AddTab(PreviewTabId, ETabState::OpenedTab))
                ->Split(FTabManager::NewStack()->AddTab(StateTabId, ETabState::OpenedTab))
            )
        );

    InitAssetEditor(
        Mode,
        InitToolkitHost,
        FName("ConversationEditor"),
        Layout,
        true,
        true,
        Conversation
    );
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
        .SetDisplayName(FText::FromString("State & Quests"))
        .SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FConversationAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
    InTabManager->UnregisterTabSpawner(GraphTabId);
    InTabManager->UnregisterTabSpawner(PreviewTabId);
    InTabManager->UnregisterTabSpawner(StateTabId);
}


// ============================================================================
// GRAPH TAB
// ============================================================================
TSharedRef<SDockTab> FConversationAssetEditor::SpawnGraphTab(const FSpawnTabArgs& Args)
{
    check(Args.GetTabId() == GraphTabId);

    // Correct UE5 graph editor events container
    SGraphEditor::FGraphEditorEvents GraphEvents;

    // Updated UE5 selection callback signature
    GraphEvents.OnSelectionChanged = SGraphEditor::FOnSelectionChanged::CreateSP(
        this,
        &FConversationAssetEditor::OnGraphSelectionChanged
    );

    // Create the graph editor widget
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
                        StopPreview();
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

            // Tag Summary
            + SVerticalBox::Slot().AutoHeight()
            [
                SAssignNew(TagSummaryTextBlock, STextBlock)
                .Text(this, &FConversationAssetEditor::GetTagSummaryText)
            ]
        ];
}


// ============================================================================
// STATE TAB
// ============================================================================
TSharedRef<SDockTab> FConversationAssetEditor::SpawnStateTab(const FSpawnTabArgs& Args)
{
    check(Args.GetTabId() == StateTabId);

    return SNew(SDockTab)
        .Label(FText::FromString("State & Tags"))
        [
            SNew(SScrollBox)

            + SScrollBox::Slot()
            [
                SNew(SVerticalBox)

                // Bool vars
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString("Bool Variables"))
                    .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock).Text(this, &FConversationAssetEditor::GetBoolStateText)
                ]

                + SVerticalBox::Slot().AutoHeight().Padding(4.f)[SNew(SSeparator)]

                // Int vars
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString("Int Variables"))
                    .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock).Text(this, &FConversationAssetEditor::GetIntStateText)
                ]

                + SVerticalBox::Slot().AutoHeight().Padding(4.f)[SNew(SSeparator)]

                // Strings
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString("String Variables"))
                    .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock).Text(this, &FConversationAssetEditor::GetStrStateText)
                ]

                + SVerticalBox::Slot().AutoHeight().Padding(4.f)[SNew(SSeparator)]

                // Quest State
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock)
                    .Text(FText::FromString("Quest States"))
                    .TextStyle(FAppStyle::Get(), "Graph.Node.NodeTitle")
                ]
                + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                [
                    SNew(STextBlock).Text(this, &FConversationAssetEditor::GetQuestStateText)
                ]
            ]
        ];
}


// ============================================================================
// GRAPH COMMAND BINDING (Delete etc.)
// ============================================================================
void FConversationAssetEditor::BindGraphEvents()
{
    if (!ConversationGraph)
    {
        return;
    }

    // Create our command list used by the graph editor
    GraphEditorCommands = MakeShareable(new FUICommandList);

    // Map DELETE to our custom delete handler
    GraphEditorCommands->MapAction(
        FGenericCommands::Get().Delete,
        FExecuteAction::CreateRaw(this, &FConversationAssetEditor::DeleteSelectedNodes),
        FCanExecuteAction::CreateRaw(this, &FConversationAssetEditor::CanDeleteSelectedNodes)
    );

    // Basic graph events (we can hook more later if we want)
    SGraphEditor::FGraphEditorEvents GraphEvents;

    FGraphAppearanceInfo AppearanceInfo;
    AppearanceInfo.CornerText = FText::FromString(TEXT("Conversation"));

    GraphEditorWidget = SNew(SGraphEditor)
        .AdditionalCommands(GraphEditorCommands)
        .GraphToEdit(ConversationGraph)
        .Appearance(AppearanceInfo)
        .GraphEvents(GraphEvents)
        .IsEditable(true);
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
    if (!ConversationGraph || !Conversation)
        return;

    ConversationGraph->Nodes.Reset();

    int32 NodeX = 0;
    const int32 NodeY = 0;
    const int32 Spacing = 400;

    for (const auto& Page : Conversation->Pages)
    {
        auto* Node = NewObject<UConversationGraphNode>(ConversationGraph);
        Node->PageId = Page.PageId;

        if (Page.Lines.Num() > 0)
        {
            Node->Speaker = Page.Lines[0].Speaker;
            Node->DialogueText = Page.Lines[0].Text.ToString();
        }
        else
        {
            Node->DialogueText = TEXT("(Empty page)");
        }

        Node->AllocateDefaultPins();
        Node->NodePosX = NodeX;
        Node->NodePosY = NodeY;
        NodeX += Spacing;

        ConversationGraph->AddNode(Node, true, false);
    }

    // Connect nodes by "goto" tags
    for (const auto& Page : Conversation->Pages)
    {
        UConversationGraphNode* FromNode = nullptr;

        for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
        {
            if (auto* C = Cast<UConversationGraphNode>(RawNode))
            {
                if (C->PageId == Page.PageId)
                {
                    FromNode = C;
                    break;
                }
            }
        }

        if (!FromNode)
            continue;

        for (const auto& Choice : Page.Choices)
        {
            if (const FString* Goto = Choice.Tags.Find("goto"))
            {
                const FName Target = FName(**Goto);

                for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
                {
                    if (auto* TargetNode = Cast<UConversationGraphNode>(RawNode))
                    {
                        if (TargetNode->PageId == Target)
                        {
                            UEdGraphPin* Out = FromNode->FindPin(TEXT("Out"));
                            UEdGraphPin* In = TargetNode->FindPin(TEXT("In"));

                            if (Out && In)
                                Out->MakeLinkTo(In);
                        }
                    }
                }
            }
        }
    }

    ConversationGraph->GetSchema()->CreateDefaultNodesForGraph(*ConversationGraph);
    ConversationGraph->NotifyGraphChanged();
}


// ============================================================================
// SYNC GRAPH → ASSET
// ============================================================================
void FConversationAssetEditor::SyncGraphBackToConversation()
{
    if (!Conversation || !ConversationGraph)
        return;

    for (UEdGraphNode* RawNode : ConversationGraph->Nodes)
    {
        if (auto* Node = Cast<UConversationGraphNode>(RawNode))
        {
            for (auto& Page : Conversation->Pages)
            {
                if (Page.PageId == Node->PageId)
                {
                    if (Page.Lines.Num() == 0)
                    {
                        auto& NewLine = Page.Lines.AddDefaulted_GetRef();
                        NewLine.Speaker = Node->Speaker;
                        NewLine.Text = FText::FromString(Node->DialogueText);
                    }
                    else
                    {
                        Page.Lines[0].Speaker = Node->Speaker;
                        Page.Lines[0].Text = FText::FromString(Node->DialogueText);
                    }
                }
            }
        }
    }
}


// ============================================================================
// PREVIEW LOGIC
// ============================================================================
bool FConversationAssetEditor::PassesRequire(const TMap<FName, FString>& Tags) const
{
    if (const FString* Require = Tags.Find("require"))
    {
        if (PreviewStateStore)
        {
            PreviewStateStore->Evaluate(*Require);
        }
    }
    return true;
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

    PreviewState.CurrentPageId = Conversation->StartPageId;
    PreviewState.LineIndex = 0;
    PreviewState.bActive = true;

    PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(Conversation);

    PreviewBoolVars.Empty();
    PreviewIntVars.Empty();
    PreviewStrVars.Empty();
    PreviewQuestStates.Empty();
    CurrentTagSummary.Reset();
    ChatEntries.Reset();

    if (ChatListView.IsValid()) ChatListView->RequestListRefresh();

    PreviewAdvance();
}

void FConversationAssetEditor::StartPreviewFromSelection()
{
    if (!GraphEditorWidget.IsValid() || !Conversation)
        return;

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

void FConversationAssetEditor::StopPreview()
{
    PreviewState = FPreviewState();
    CurrentChoices.Reset();
    UpdateActiveNode(NAME_None);
    RefreshChoiceButtons(CurrentChoices);
}

void FConversationAssetEditor::AppendPreviewLine(const FNB_DialogueLine& Line)
{
    auto Entry = MakeShared<FConversationPreviewEntry>();
    Entry->Speaker = FText::FromName(Line.Speaker);
    Entry->Text = Line.Text;

    ChatEntries.Add(Entry);

    if (ChatListView.IsValid())
    {
        ChatListView->RequestListRefresh();
        ChatListView->RequestScrollIntoView(Entry);
    }
}

void FConversationAssetEditor::RefreshChoiceButtons(const TArray<FNB_DialogueChoice>& Choices)
{
    CurrentChoices = Choices;

    if (!ChoiceContainer.IsValid())
        return;

    ChoiceContainer->ClearChildren();

    int32 Index = 0;

    for (const auto& Choice : CurrentChoices)
    {
        if (!PassesRequire(Choice.Tags))
        {
            ++Index;
            continue;
        }

        ChoiceContainer->AddSlot()
        [
            SNew(SButton)
            .Text(Choice.Text)
            .OnClicked_Lambda([this, Index]()
            {
                PreviewChoose(Index);
                return FReply::Handled();
            })
        ];

        ++Index;
    }
}

void FConversationAssetEditor::PreviewAdvance()
{
    if (!PreviewState.bActive || !Conversation)
        return;

    const auto* Page = Conversation->FindPage(PreviewState.CurrentPageId);
    if (!Page)
    {
        StopPreview();
        return;
    }

    UpdateActiveNode(Page->PageId);
    ApplySetOrEvent(Page->Tags);

    while (PreviewState.LineIndex < Page->Lines.Num())
    {
        const auto& Line = Page->Lines[PreviewState.LineIndex++];
        if (!PassesRequire(Line.Tags))
            continue;

        AppendPreviewLine(Line);

        if (PreviewState.LineIndex == Page->Lines.Num() && Page->Choices.Num() > 0)
        {
            RefreshChoiceButtons(Page->Choices);
        }

        return;
    }

    if (Page->Choices.Num() > 0)
    {
        RefreshChoiceButtons(Page->Choices);
        return;
    }

    StopPreview();
}

void FConversationAssetEditor::PreviewChoose(int32 ChoiceIndex)
{
    if (!Conversation || !PreviewState.bActive)
        return;

    const auto* Page = Conversation->FindPage(PreviewState.CurrentPageId);
    if (!Page || !Page->Choices.IsValidIndex(ChoiceIndex))
        return;

    const auto& Choice = Page->Choices[ChoiceIndex];

    ApplySetOrEvent(Choice.Tags);

    if (const FString* Goto = Choice.Tags.Find("goto"))
    {
        PreviewState.CurrentPageId = FName(**Goto);
        PreviewState.LineIndex = 0;
        PreviewAdvance();
    }
    else
    {
        StopPreview();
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
TSharedRef<ITableRow> FConversationAssetEditor::GenerateChatRow(
    TSharedPtr<FConversationPreviewEntry> InItem,
    const TSharedRef<STableViewBase>& OwnerTable)
{
    return SNew(STableRow<TSharedPtr<FConversationPreviewEntry>>, OwnerTable)
    [
        SNew(STextBlock)
        .Text(
            FText::Format(
                FText::FromString("{0}: {1}"),
                InItem->Speaker,
                InItem->Text
            )
        )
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
    FString Out;
    for (const auto& Pair : PreviewBoolVars)
        Out += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), Pair.Value ? TEXT("true") : TEXT("false"));

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetIntStateText() const
{
    FString Out;
    for (const auto& Pair : PreviewIntVars)
        Out += FString::Printf(TEXT("%s = %d\n"), *Pair.Key.ToString(), Pair.Value);

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetStrStateText() const
{
    FString Out;
    for (const auto& Pair : PreviewStrVars)
        Out += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), *Pair.Value);

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}

FText FConversationAssetEditor::GetQuestStateText() const
{
    FString Out;
    for (const auto& Pair : PreviewQuestStates)
        Out += FString::Printf(TEXT("%s = %d\n"), *Pair.Key.ToString(), (int32)Pair.Value.State);

    if (Out.IsEmpty()) Out = "(none)";
    return FText::FromString(Out);
}


// ============================================================================
// SAVE
// ============================================================================
void FConversationAssetEditor::SaveAsset_Execute()
{
    const FScopedTransaction Transaction(FText::FromString("Save Conversation"));
    SyncGraphBackToConversation();
    FAssetEditorToolkit::SaveAsset_Execute();
}
