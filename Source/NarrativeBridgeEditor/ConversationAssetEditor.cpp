#include "ConversationAssetEditor.h"

#include "AssetEditorModeManager.h"
#include "ConversationGraph.h"
#include "ConversationGraphNode.h"
#include "ConversationGraphSchema.h"
#include "DialogueRunnerComponent.h"
#include "EdGraph/EdGraph.h"
#include "Editor.h"
#include "EditorStyleSet.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "NarrativeQuestSubsystem.h"
#include "NarrativeStateStore.h"
#include "ScopedTransaction.h"
#include "SGraphEditor.h"
#include "Styling/AppStyle.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Views/SListView.h"

const FName FConversationAssetEditor::GraphTabId(TEXT("ConversationEditor_Graph"));
const FName FConversationAssetEditor::PreviewTabId(TEXT("ConversationEditor_Preview"));
const FName FConversationAssetEditor::StateTabId(TEXT("ConversationEditor_State"));

FConversationAssetEditor::FConversationAssetEditor()
{
        PreviewStateStore = NewObject<UNarrativeStateStore>(GetTransientPackage());
        PreviewQuestSubsystem = NewObject<UNarrativeQuestSubsystem>(GetTransientPackage());
}

FConversationAssetEditor::~FConversationAssetEditor()
{
}

void FConversationAssetEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
        Collector.AddReferencedObject(Conversation);
        Collector.AddReferencedObject(ConversationGraph);
        Collector.AddReferencedObject(PreviewStateStore);
        Collector.AddReferencedObject(PreviewQuestSubsystem);
}

FText FConversationAssetEditor::GetBaseToolkitName() const
{
        return FText::FromString(TEXT("Conversation Editor"));
}

void FConversationAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
        WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(GetBaseToolkitName());

        FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

        InTabManager->RegisterTabSpawner(GraphTabId, FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnGraphTab))
                .SetDisplayName(FText::FromString(TEXT("Graph")))
                .SetGroup(WorkspaceMenuCategory.ToSharedRef())
                .SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "GraphEditor.EventGraph_16x"));

        InTabManager->RegisterTabSpawner(PreviewTabId, FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnPreviewTab))
                .SetDisplayName(FText::FromString(TEXT("Preview")))
                .SetGroup(WorkspaceMenuCategory.ToSharedRef());

        InTabManager->RegisterTabSpawner(StateTabId, FOnSpawnTab::CreateSP(this, &FConversationAssetEditor::SpawnStateTab))
                .SetDisplayName(FText::FromString(TEXT("State & Quests")))
                .SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FConversationAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
        FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
        InTabManager->UnregisterTabSpawner(GraphTabId);
        InTabManager->UnregisterTabSpawner(PreviewTabId);
        InTabManager->UnregisterTabSpawner(StateTabId);
}

void FConversationAssetEditor::InitConversationEditor(UConversationMock* InConversation, const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& InitToolkitHost)
{
        Conversation = InConversation;

        ConversationGraph = NewObject<UConversationGraph>(Conversation, TEXT("ConversationGraph"), RF_Transactional);
        ConversationGraph->Schema = UConversationGraphSchema::StaticClass();

        BuildGraphFromConversation();

        BindGraphEvents();

        const TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout("ConversationEditor_Layout")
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
                                ->Split(FTabManager::NewStack()->AddTab(PreviewTabId, ETabState::OpenedTab)->SetHideTabWell(true))
                                ->Split(FTabManager::NewStack()->AddTab(StateTabId, ETabState::OpenedTab)->SetHideTabWell(true))
                        )
                );

        const bool bCreateDefaultStandaloneMenu = true;
        const bool bCreateDefaultToolbar = true;
        InitAssetEditor(Mode, InitToolkitHost, FName("ConversationEditor"), Layout, bCreateDefaultStandaloneMenu, bCreateDefaultToolbar, Conversation);
}

void FConversationAssetEditor::BuildGraphFromConversation()
{
        if (!ConversationGraph || !Conversation)
        {
                return;
        }

        ConversationGraph->Nodes.Reset();

        int32 NodeOffsetX = 0;
        const int32 NodeOffsetY = 0;
        const int32 NodeSpacingX = 400;

        for (const FNB_DialoguePage& Page : Conversation->Pages)
        {
                UConversationGraphNode* Node = NewObject<UConversationGraphNode>(ConversationGraph);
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

                FString TagSummary;
                for (const auto& Tag : Page.Tags)
                {
                        TagSummary += FString::Printf(TEXT("%s=%s; "), *Tag.Key.ToString(), *Tag.Value);
                }
                Node->TagSummary = TagSummary;
                Node->AllocateDefaultPins();
                Node->NodePosX = NodeOffsetX;
                Node->NodePosY = NodeOffsetY;
                NodeOffsetX += NodeSpacingX;
                ConversationGraph->AddNode(Node, true, false);
        }

        // Hook up goto connections between nodes based on choices
        for (const FNB_DialoguePage& Page : Conversation->Pages)
        {
                UConversationGraphNode* FromNode = nullptr;
                for (UEdGraphNode* Node : ConversationGraph->Nodes)
                {
                        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
                        {
                                if (ConvNode->PageId == Page.PageId)
                                {
                                        FromNode = ConvNode;
                                        break;
                                }
                        }
                }

                if (!FromNode)
                {
                        continue;
                }

                for (const FNB_DialogueChoice& Choice : Page.Choices)
                {
                        if (const FString* Goto = Choice.Tags.Find("goto"))
                        {
                                const FName TargetName(*Goto);
                                for (UEdGraphNode* Node : ConversationGraph->Nodes)
                                {
                                        if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
                                        {
                                                if (ConvNode->PageId == TargetName)
                                                {
                                                        UEdGraphPin* FromPin = FromNode->FindPin(TEXT("Out"));
                                                        UEdGraphPin* ToPin = ConvNode->FindPin(TEXT("In"));
                                                        if (FromPin && ToPin)
                                                        {
                                                                FromPin->MakeLinkTo(ToPin);
                                                        }
                                                }
                                        }
                                }
                        }
                }
        }
}

void FConversationAssetEditor::SyncGraphBackToConversation()
{
        if (!ConversationGraph || !Conversation)
        {
                return;
        }

        for (UEdGraphNode* Node : ConversationGraph->Nodes)
        {
                if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
                {
                        for (FNB_DialoguePage& Page : Conversation->Pages)
                        {
                                if (Page.PageId == ConvNode->PageId)
                                {
                                        if (Page.Lines.Num() == 0)
                                        {
                                                FNB_DialogueLine& NewLine = Page.Lines.AddDefaulted_GetRef();
                                                NewLine.Speaker = ConvNode->Speaker;
                                                NewLine.Text = FText::FromString(ConvNode->DialogueText);
                                        }
                                        else
                                        {
                                                Page.Lines[0].Speaker = ConvNode->Speaker;
                                                Page.Lines[0].Text = FText::FromString(ConvNode->DialogueText);
                                        }
                                }
                        }
                }
        }
}

void FConversationAssetEditor::BindGraphEvents()
{
        const FGraphEditorEvents GraphEvents;
        GraphEditorWidget = SNew(SGraphEditor)
                .AdditionalCommands(MakeShared<FUICommandList>())
                .GraphToEdit(ConversationGraph)
                .GraphEvents(GraphEvents);
}

TSharedRef<SDockTab> FConversationAssetEditor::SpawnGraphTab(const FSpawnTabArgs& Args)
{
        check(Args.GetTabId() == GraphTabId);

        return SNew(SDockTab)
        .Label(FText::FromString(TEXT("Conversation Graph")))
        [
                GraphEditorWidget.ToSharedRef()
        ];
}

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
        .Label(FText::FromString(TEXT("Preview")))
        [
                SNew(SVerticalBox)
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                        [
                                SNew(SButton)
                                .Text(FText::FromString("Start from Beginning"))
                                .OnClicked_Lambda([this]()
                                {
                                        StartPreviewFromStart();
                                        return FReply::Handled();
                                })
                        ]
                        + SHorizontalBox::Slot().AutoWidth().Padding(2.f)
                        [
                                SNew(SButton)
                                .Text(FText::FromString("Start from Selected"))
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
                + SVerticalBox::Slot()
                .FillHeight(1.f)
                [
                        SNew(SBorder)
                        .Padding(4.f)
                        [
                                ChatListView.ToSharedRef()
                        ]
                ]
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                        SNew(SBorder)
                        .Padding(4.f)
                        [
                                ChoiceContainer.ToSharedRef()
                        ]
                ]
                + SVerticalBox::Slot()
                .AutoHeight()
                [
                        SAssignNew(TagSummaryTextBlock, STextBlock)
                        .Text(this, &FConversationAssetEditor::GetTagSummaryText)
                ]
        ];
}

TSharedRef<SDockTab> FConversationAssetEditor::SpawnStateTab(const FSpawnTabArgs& Args)
{
        check(Args.GetTabId() == StateTabId);

        return SNew(SDockTab)
        .Label(FText::FromString(TEXT("State & Tags")))
        [
                SNew(SScrollBox)
                + SScrollBox::Slot()
                [
                        SNew(SVerticalBox)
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
                        + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                        [
                                SNew(SSeparator)
                        ]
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
                        + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                        [
                                SNew(SSeparator)
                        ]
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
                        + SVerticalBox::Slot().AutoHeight().Padding(4.f)
                        [
                                SNew(SSeparator)
                        ]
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

void FConversationAssetEditor::StartPreviewFromStart()
{
        if (!Conversation)
        {
                return;
        }

        PreviewState.CurrentPageId = Conversation->StartPageId;
        PreviewState.LineIndex = 0;
        PreviewState.bActive = true;
        PreviewStateStore = NewObject<UNarrativeStateStore>(GetTransientPackage());
        PreviewQuestSubsystem = NewObject<UNarrativeQuestSubsystem>(GetTransientPackage());
        PreviewBoolVars.Empty();
        PreviewIntVars.Empty();
        PreviewStrVars.Empty();
        PreviewQuestStates.Empty();
        CurrentTagSummary.Reset();
        ChatEntries.Reset();
        if (ChatListView.IsValid())
        {
                ChatListView->RequestListRefresh();
        }

        PreviewAdvance();
}

void FConversationAssetEditor::StartPreviewFromSelection()
{
        if (!GraphEditorWidget.IsValid() || !Conversation)
        {
                return;
        }

        const FGraphPanelSelectionSet Selection = GraphEditorWidget->GetSelectedNodes();
        for (UObject* Obj : Selection)
        {
                if (UConversationGraphNode* Node = Cast<UConversationGraphNode>(Obj))
                {
                        PreviewState.CurrentPageId = Node->PageId;
                        PreviewState.LineIndex = 0;
                        PreviewState.bActive = true;
                        PreviewStateStore = NewObject<UNarrativeStateStore>(GetTransientPackage());
                        PreviewQuestSubsystem = NewObject<UNarrativeQuestSubsystem>(GetTransientPackage());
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

bool FConversationAssetEditor::PassesRequire(const TMap<FName, FString>& Tags) const
{
        if (const FString* Require = Tags.Find("require"))
        {
                return PreviewStateStore ? PreviewStateStore->Evaluate(*Require) : true;
        }
        return true;
}

void FConversationAssetEditor::ApplySetOrEvent(const TMap<FName, FString>& Tags)
{
        if (!PreviewStateStore)
        {
                return;
        }

        if (const FString* Set = Tags.Find("set"))
        {
                FString LHS, RHS;
                if (Set->Split(TEXT("="), &LHS, &RHS))
                {
                        LHS.TrimStartAndEndInline();
                        RHS.TrimStartAndEndInline();

                        if      (RHS.Equals("true",  ESearchCase::IgnoreCase))  { PreviewStateStore->SetBool(*LHS, true);  PreviewBoolVars.FindOrAdd(*LHS) = true; }
                        else if (RHS.Equals("false", ESearchCase::IgnoreCase))  { PreviewStateStore->SetBool(*LHS, false); PreviewBoolVars.FindOrAdd(*LHS) = false; }
                        else if (RHS.IsNumeric())                               { PreviewStateStore->SetInt (*LHS, FCString::Atoi(*RHS)); PreviewIntVars.FindOrAdd(*LHS) = FCString::Atoi(*RHS); }
                        else                                                    { PreviewStateStore->SetStr (*LHS, RHS); PreviewStrVars.FindOrAdd(*LHS) = RHS; }
                }
        }

        if (PreviewQuestSubsystem)
        {
                for (const auto& KVP : Tags)
                {
                        const FName& Key = KVP.Key;
                        const FString& Value = KVP.Value;
                        const FName QuestName(*Value);

                        if (Key == "QuestStart")
                        {
                                PreviewQuestSubsystem->StartQuest(QuestName);
                                PreviewQuestStates.FindOrAdd(QuestName).State = EQuestStageState::Started;
                        }
                        else if (Key == "QuestComplete")
                        {
                                PreviewQuestSubsystem->CompleteQuest(QuestName);
                                PreviewQuestStates.FindOrAdd(QuestName).State = EQuestStageState::Completed;
                        }
                        else if (Key == "QuestFail")
                        {
                                PreviewQuestSubsystem->FailQuest(QuestName);
                                PreviewQuestStates.FindOrAdd(QuestName).State = EQuestStageState::Failed;
                        }
                        else if (Key == "QuestAbandon")
                        {
                                PreviewQuestSubsystem->AbandonQuest(QuestName);
                                PreviewQuestStates.FindOrAdd(QuestName).State = EQuestStageState::Abandoned;
                        }
                }
        }

        CurrentTagSummary.Reset();
        for (const auto& Pair : Tags)
        {
                CurrentTagSummary += FString::Printf(TEXT("%s=%s; "), *Pair.Key.ToString(), *Pair.Value);
        }
}

void FConversationAssetEditor::PreviewAdvance()
{
        if (!PreviewState.bActive || !Conversation)
        {
                return;
        }

        const FNB_DialoguePage* CurrentPage = Conversation->FindPage(PreviewState.CurrentPageId);
        if (!CurrentPage)
        {
                StopPreview();
                return;
        }

        UpdateActiveNode(CurrentPage->PageId);
        ApplySetOrEvent(CurrentPage->Tags);

        while (PreviewState.LineIndex < CurrentPage->Lines.Num())
        {
                const FNB_DialogueLine& Line = CurrentPage->Lines[PreviewState.LineIndex++];
                if (!PassesRequire(Line.Tags))
                {
                        continue;
                }

                AppendPreviewLine(Line);

                if (PreviewState.LineIndex == CurrentPage->Lines.Num() && CurrentPage->Choices.Num() > 0)
                {
                        RefreshChoiceButtons(CurrentPage->Choices);
                }
                return;
        }

        if (CurrentPage->Choices.Num() > 0)
        {
                RefreshChoiceButtons(CurrentPage->Choices);
                return;
        }

        StopPreview();
}

void FConversationAssetEditor::PreviewChoose(int32 ChoiceIndex)
{
        if (!Conversation || !PreviewState.bActive)
        {
                return;
        }

        const FNB_DialoguePage* CurrentPage = Conversation->FindPage(PreviewState.CurrentPageId);
        if (!CurrentPage || !CurrentPage->Choices.IsValidIndex(ChoiceIndex))
        {
                return;
        }

        const FNB_DialogueChoice& Choice = CurrentPage->Choices[ChoiceIndex];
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

void FConversationAssetEditor::AppendPreviewLine(const FNB_DialogueLine& Line)
{
        TSharedPtr<FConversationPreviewEntry> Entry = MakeShared<FConversationPreviewEntry>();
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
        {
                return;
        }

        ChoiceContainer->ClearChildren();

        int32 ChoiceIdx = 0;
        for (const FNB_DialogueChoice& Choice : CurrentChoices)
        {
                if (!PassesRequire(Choice.Tags))
                {
                        ++ChoiceIdx;
                        continue;
                }

                ChoiceContainer->AddSlot()
                [
                        SNew(SButton)
                        .Text(Choice.Text)
                        .OnClicked_Lambda([this, ChoiceIdx]()
                        {
                                PreviewChoose(ChoiceIdx);
                                return FReply::Handled();
                        })
                ];
                ++ChoiceIdx;
        }
}

void FConversationAssetEditor::UpdateActiveNode(const FName& PageId)
{
        if (!ConversationGraph || !GraphEditorWidget.IsValid())
        {
                return;
        }

        GraphEditorWidget->ClearSelectionSet();

        for (UEdGraphNode* Node : ConversationGraph->Nodes)
        {
                if (UConversationGraphNode* ConvNode = Cast<UConversationGraphNode>(Node))
                {
                        ConvNode->bIsActiveNode = (ConvNode->PageId == PageId);
                        if (ConvNode->bIsActiveNode)
                        {
                                GraphEditorWidget->SetNodeSelection(ConvNode, true);
                                GraphEditorWidget->JumpToNode(ConvNode);
                        }
                }
        }

        ConversationGraph->NotifyGraphChanged();
}

TSharedRef<ITableRow> FConversationAssetEditor::GenerateChatRow(TSharedPtr<FConversationPreviewEntry> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
        return SNew(STableRow<TSharedPtr<FConversationPreviewEntry>>, OwnerTable)
        [
                SNew(STextBlock).Text(FText::Format(FText::FromString("{0}: {1}"), InItem->Speaker, InItem->Text))
        ];
}

FText FConversationAssetEditor::GetTagSummaryText() const
{
        return FText::FromString(CurrentTagSummary.IsEmpty() ? TEXT("Tags: (none)") : FString::Printf(TEXT("Tags: %s"), *CurrentTagSummary));
}

FText FConversationAssetEditor::GetBoolStateText() const
{
        FString Output;
        for (const auto& Pair : PreviewBoolVars)
        {
                Output += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), Pair.Value ? TEXT("true") : TEXT("false"));
        }
        if (Output.IsEmpty())
        {
                Output = TEXT("(none)");
        }
        return FText::FromString(Output);
}

FText FConversationAssetEditor::GetIntStateText() const
{
        FString Output;
        for (const auto& Pair : PreviewIntVars)
        {
                Output += FString::Printf(TEXT("%s = %d\n"), *Pair.Key.ToString(), Pair.Value);
        }
        if (Output.IsEmpty())
        {
                Output = TEXT("(none)");
        }
        return FText::FromString(Output);
}

FText FConversationAssetEditor::GetStrStateText() const
{
        FString Output;
        for (const auto& Pair : PreviewStrVars)
        {
                Output += FString::Printf(TEXT("%s = %s\n"), *Pair.Key.ToString(), *Pair.Value);
        }
        if (Output.IsEmpty())
        {
                Output = TEXT("(none)");
        }
        return FText::FromString(Output);
}

FText FConversationAssetEditor::GetQuestStateText() const
{
        FString Output;
        for (const auto& Pair : PreviewQuestStates)
        {
                Output += FString::Printf(TEXT("%s = %d\n"), *Pair.Key.ToString(), static_cast<int32>(Pair.Value.State));
        }
        if (Output.IsEmpty())
        {
                Output = TEXT("(none)");
        }
        return FText::FromString(Output);
}

void FConversationAssetEditor::SaveAsset_Execute()
{
        const FScopedTransaction Transaction(FText::FromString(TEXT("Save Conversation")));
        SyncGraphBackToConversation();
        FAssetEditorToolkit::SaveAsset_Execute();
}

