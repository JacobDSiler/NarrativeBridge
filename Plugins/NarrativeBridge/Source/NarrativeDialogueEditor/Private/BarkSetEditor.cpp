// Copyright Jacob Siler. All rights reserved.

#include "BarkSetEditor.h"
#include "NarrativePreviewQuestStore.h"
#include "NarrativeSidecarUtils.h"
#include "SBarkCrafterWidget.h"
#include "SBarkAIWidget.h"
#include "SBarkPreviewWidget.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "ToolMenus.h"

const FName FBarkSetEditor::CraftTabId(TEXT("BarkEditor_Craft"));
const FName FBarkSetEditor::AITabId(TEXT("BarkEditor_AI"));
const FName FBarkSetEditor::PreviewTabId(TEXT("BarkEditor_Preview"));

void FBarkSetEditor::InitBarkEditor(UBarkSet* InBarkSet, const EToolkitMode::Type Mode,
	const TSharedPtr<IToolkitHost>& InitToolkitHost)
{
	BarkSet = InBarkSet;
	PreviewStateStore = NewObject<UNarrativePreviewQuestStore>(GetTransientPackage());

	const auto Layout = FTabManager::NewLayout("BarkSetEditor_Layout_v2")
		->AddArea(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Vertical)
			->Split(
				FTabManager::NewStack()
				->AddTab(CraftTabId, ETabState::OpenedTab)
				->AddTab(AITabId, ETabState::OpenedTab)
				->SetForegroundTab(CraftTabId)
				->SetSizeCoefficient(0.65f)
			)
			->Split(
				FTabManager::NewStack()
				->AddTab(PreviewTabId, ETabState::OpenedTab)
				->SetSizeCoefficient(0.35f)
			)
		);

	const bool bCreateDefaultStandaloneMenu = true;
	const bool bCreateDefaultToolbar = true;

	InitAssetEditor(Mode, InitToolkitHost, FName("BarkSetEditorApp"), Layout,
		bCreateDefaultStandaloneMenu, bCreateDefaultToolbar, BarkSet);

	// Add "Sync JSON" toolbar button
	TSharedPtr<FExtender> ToolbarExtender = MakeShared<FExtender>();
	ToolbarExtender->AddToolBarExtension("Asset", EExtensionHook::After, nullptr,
		FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
		{
			Builder.AddToolBarButton(
				FUIAction(FExecuteAction::CreateSP(this, &FBarkSetEditor::SyncFromJson)),
				NAME_None,
				FText::FromString("Sync JSON"),
				FText::FromString("Reload from .json sidecar file"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"));
		}));
	AddToolbarExtender(ToolbarExtender);
	RegenerateMenusAndToolbars();
}

void FBarkSetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(
		FText::FromString("Bark Set Editor"));

	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

	InTabManager->RegisterTabSpawner(CraftTabId,
		FOnSpawnTab::CreateSP(this, &FBarkSetEditor::SpawnCraftTab))
		.SetDisplayName(FText::FromString("Craft"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());

	InTabManager->RegisterTabSpawner(AITabId,
		FOnSpawnTab::CreateSP(this, &FBarkSetEditor::SpawnAITab))
		.SetDisplayName(FText::FromString("AI Generate"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());

	InTabManager->RegisterTabSpawner(PreviewTabId,
		FOnSpawnTab::CreateSP(this, &FBarkSetEditor::SpawnPreviewTab))
		.SetDisplayName(FText::FromString("Preview"))
		.SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FBarkSetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(CraftTabId);
	InTabManager->UnregisterTabSpawner(AITabId);
	InTabManager->UnregisterTabSpawner(PreviewTabId);
}

void FBarkSetEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObject(BarkSet);
	Collector.AddReferencedObject(PreviewStateStore);
}

TSharedRef<SDockTab> FBarkSetEditor::SpawnCraftTab(const FSpawnTabArgs& Args)
{
	TSharedPtr<FBarkSetEditor> EditorPtr = SharedThis(this);

	SAssignNew(CrafterWidget, SBarkCrafterWidget)
		.Editor(EditorPtr);

	return SNew(SDockTab)
		.Label(FText::FromString("Craft"))
		[CrafterWidget.ToSharedRef()];
}

TSharedRef<SDockTab> FBarkSetEditor::SpawnAITab(const FSpawnTabArgs& Args)
{
	TSharedPtr<FBarkSetEditor> EditorPtr = SharedThis(this);

	SAssignNew(AIWidget, SBarkAIWidget)
		.Editor(EditorPtr);

	return SNew(SDockTab)
		.Label(FText::FromString("AI Generate"))
		[AIWidget.ToSharedRef()];
}

TSharedRef<SDockTab> FBarkSetEditor::SpawnPreviewTab(const FSpawnTabArgs& Args)
{
	TSharedPtr<FBarkSetEditor> EditorPtr = SharedThis(this);

	SAssignNew(PreviewWidget, SBarkPreviewWidget)
		.Editor(EditorPtr);

	return SNew(SDockTab)
		.Label(FText::FromString("Preview"))
		[PreviewWidget.ToSharedRef()];
}

void FBarkSetEditor::RefreshAllViews()
{
	if (CrafterWidget.IsValid()) CrafterWidget->RefreshFromAsset();
	if (PreviewWidget.IsValid()) PreviewWidget->RefreshFromAsset();
}

void FBarkSetEditor::SaveAsset_Execute()
{
	FAssetEditorToolkit::SaveAsset_Execute();
	NarrativeSidecarUtils::SaveSidecar(BarkSet);
}

void FBarkSetEditor::SyncFromJson()
{
	// Confirms, wraps in an undo transaction, and leaves the asset untouched if the
	// sidecar is unreadable. MarkPackageDirty is handled inside.
	if (NarrativeSidecarUtils::ConfirmAndLoadSidecar(BarkSet, FText::FromString(TEXT("bark set"))))
	{
		RefreshAllViews();
	}
}
