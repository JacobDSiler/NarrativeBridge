// Copyright Jacob Siler. All rights reserved.

#include "NarrativeRegistryEditor.h"
#include "NarrativeRegistryEditorWidget.h"
#include "NarrativeSidecarUtils.h"
#include "NarrativeLocalizationManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "DesktopPlatformModule.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Framework/Notifications/NotificationManager.h"

const FName FNarrativeVariableRegistryEditor::VariablesTabId("NarrativeRegistry_Variables");
const FName FNarrativeVariableRegistryEditor::QuestsTabId("NarrativeRegistry_Quests");
const FName FNarrativeVariableRegistryEditor::SpeakersTabId("NarrativeRegistry_Speakers");
const FName FNarrativeVariableRegistryEditor::LocalizationTabId("NarrativeRegistry_Localization");

void FNarrativeVariableRegistryEditor::InitEditor(
	const EToolkitMode::Type Mode,
	const TSharedPtr<IToolkitHost>& InitToolkitHost,
	UNarrativeVariableRegistry* InRegistry)
{
	Registry = InRegistry;

	const TSharedRef<FTabManager::FLayout> Layout =
		FTabManager::NewLayout("NarrativeVariableRegistryEditor_v3")
		->AddArea
		(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Horizontal)
			->Split
			(
				FTabManager::NewStack()
				->AddTab(VariablesTabId,     ETabState::OpenedTab)
				->AddTab(QuestsTabId,        ETabState::OpenedTab)
				->AddTab(SpeakersTabId,      ETabState::OpenedTab)
				->AddTab(LocalizationTabId,  ETabState::OpenedTab)
				->SetForegroundTab(VariablesTabId)
			)
		);

	InitAssetEditor(Mode, InitToolkitHost,
		FName("NarrativeVariableRegistryEditorApp"),
		Layout, /*bCreateDefaultStandaloneMenu=*/true,
		/*bCreateDefaultToolbar=*/true, InRegistry);

	TSharedPtr<FExtender> ToolbarExtender = MakeShared<FExtender>();
	ToolbarExtender->AddToolBarExtension("Asset", EExtensionHook::After, nullptr,
		FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
		{
			Builder.AddToolBarButton(
				FUIAction(FExecuteAction::CreateSP(this, &FNarrativeVariableRegistryEditor::SyncFromJson)),
				NAME_None,
				FText::FromString("Sync JSON"),
				FText::FromString("Reload from .json sidecar file"),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Refresh"));
		}));
	AddToolbarExtender(ToolbarExtender);
	RegenerateMenusAndToolbars();
}

void FNarrativeVariableRegistryEditor::RegisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

	InTabManager->RegisterTabSpawner(VariablesTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnVariablesTab))
		.SetDisplayName(FText::FromString("Variables"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.UserDefinedStruct"));

	InTabManager->RegisterTabSpawner(QuestsTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnQuestsTab))
		.SetDisplayName(FText::FromString("Quests"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.DataTable"));

	InTabManager->RegisterTabSpawner(SpeakersTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnSpeakersTab))
		.SetDisplayName(FText::FromString("Speakers"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.SoundBase"));

	InTabManager->RegisterTabSpawner(LocalizationTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeVariableRegistryEditor::SpawnLocalizationTab))
		.SetDisplayName(FText::FromString("Localization"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.StringTable"));
}

void FNarrativeVariableRegistryEditor::UnregisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(VariablesTabId);
	InTabManager->UnregisterTabSpawner(QuestsTabId);
	InTabManager->UnregisterTabSpawner(SpeakersTabId);
	InTabManager->UnregisterTabSpawner(LocalizationTabId);
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnVariablesTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SAssignNew(VariablesWidget, SNarrativeRegistryEditorWidget)
			.Editor(SharedThis(this))
			.Mode(ENarrativeRegistryMode::Variables)
		];
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnQuestsTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SAssignNew(QuestsWidget, SNarrativeRegistryEditorWidget)
			.Editor(SharedThis(this))
			.Mode(ENarrativeRegistryMode::Quests)
		];
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnSpeakersTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SAssignNew(SpeakersWidget, SNarrativeRegistryEditorWidget)
			.Editor(SharedThis(this))
			.Mode(ENarrativeRegistryMode::Speakers)
		];
}

// ============================================================================
// Localization Tab
// ============================================================================

/** Helper: post an editor notification toast. */
static void ShowLocNotification(const FString& Msg, SNotificationItem::ECompletionState State)
{
	FNotificationInfo Info(FText::FromString(Msg));
	Info.ExpireDuration = 6.0f;
	if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
	{
		Item->SetCompletionState(State);
	}
}

TSharedRef<SDockTab> FNarrativeVariableRegistryEditor::SpawnLocalizationTab(
	const FSpawnTabArgs& Args)
{
	// Shared state for the language input
	TSharedPtr<SEditableTextBox> LangInput;
	TSharedPtr<SEditableTextBox> CultureInput;
	TSharedPtr<STextBlock> StatusText;

	// Weak ref to self for lambdas
	TWeakPtr<FNarrativeVariableRegistryEditor> WeakSelf =
		StaticCastSharedRef<FNarrativeVariableRegistryEditor>(SharedThis(this));

	auto MakeStatusText = [](TSharedPtr<STextBlock>& OutBlock) -> TSharedRef<STextBlock>
	{
		return SAssignNew(OutBlock, STextBlock)
			.Text(FText::FromString("Ready."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f)));
	};

	// --- Build the UI ---
	return SNew(SDockTab)
		.TabRole(ETabRole::PanelTab)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			.Padding(12.f)
			[
				SNew(SVerticalBox)

				// ── Section: Assign Keys ────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Step 1 - Assign Localization Keys"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Generates stable, deterministic keys for every dialogue line, choice, and bark entry in the project."))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton)
					.Text(FText::FromString("Assign All Keys"))
					.OnClicked_Lambda([WeakSelf]() -> FReply
					{
						int32 Count = FNarrativeLocalizationManager::AssignAllLocalizationKeys();
						ShowLocNotification(
							FString::Printf(TEXT("Assigned %d localization keys."), Count),
							SNotificationItem::CS_Success);
						return FReply::Handled();
					})
				]

				// ── Separator ───────────────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[ SNew(SSeparator) ]

				// ── Section: Export CSV ──────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Step 2 - Export Source Text"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Gathers all dialogue, choice, and bark text and exports to a CSV file for translation."))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton)
					.Text(FText::FromString("Export to CSV..."))
					.OnClicked_Lambda([WeakSelf]() -> FReply
					{
						TArray<FNarrativeLocalizationManager::FLocRow> Rows =
							FNarrativeLocalizationManager::GatherAllText();

						if (Rows.Num() == 0)
						{
							ShowLocNotification("No localisable text found in the project.",
								SNotificationItem::CS_Fail);
							return FReply::Handled();
						}

						// File save dialog
						IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
						if (!Desktop) return FReply::Handled();

						TArray<FString> OutFiles;
						Desktop->SaveFileDialog(
							FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
							TEXT("Export Localization CSV"),
							FPaths::ProjectDir(),
							TEXT("NarrativeBridge_Loc.csv"),
							TEXT("CSV Files (*.csv)|*.csv"),
							0, OutFiles);

						if (OutFiles.Num() > 0)
						{
							if (FNarrativeLocalizationManager::ExportToCSV(Rows, OutFiles[0]))
							{
								ShowLocNotification(
									FString::Printf(TEXT("Exported %d rows to CSV."), Rows.Num()),
									SNotificationItem::CS_Success);
							}
							else
							{
								ShowLocNotification("Failed to write CSV file.",
									SNotificationItem::CS_Fail);
							}
						}
						return FReply::Handled();
					})
				]

				// ── Separator ───────────────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[ SNew(SSeparator) ]

				// ── Section: AI Translate ────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Step 3 - AI Auto-Translate"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock)
					.Text(FText::FromString(
						"Sends all source text through the AI endpoint for machine translation. "
						"Results are exported to a CSV for human review before import."))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
					[
						SNew(STextBlock).Text(FText::FromString("Target Language:"))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SAssignNew(LangInput, SEditableTextBox)
						.HintText(FText::FromString("e.g. French, Japanese, Spanish"))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton)
					.Text(FText::FromString("AI Translate & Export CSV..."))
					.OnClicked_Lambda([WeakSelf, LangInput]() -> FReply
					{
						FString TargetLang = LangInput.IsValid()
							? LangInput->GetText().ToString().TrimStartAndEnd()
							: FString();

						if (TargetLang.IsEmpty())
						{
							ShowLocNotification("Please enter a target language.",
								SNotificationItem::CS_Fail);
							return FReply::Handled();
						}

						TArray<FNarrativeLocalizationManager::FLocRow> Rows =
							FNarrativeLocalizationManager::GatherAllText();

						if (Rows.Num() == 0)
						{
							ShowLocNotification("No localisable text found.",
								SNotificationItem::CS_Fail);
							return FReply::Handled();
						}

						ShowLocNotification(
							FString::Printf(TEXT("Translating %d rows to %s..."), Rows.Num(), *TargetLang),
							SNotificationItem::CS_Pending);

						FNarrativeLocalizationManager::AITranslate(Rows, TargetLang,
							[WeakSelf](TArray<FNarrativeLocalizationManager::FLocRow> TranslatedRows)
							{
								// Prompt for save location on game thread
								IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
								if (!Desktop) return;

								TArray<FString> OutFiles;
								Desktop->SaveFileDialog(
									FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
									TEXT("Save Translated CSV"),
									FPaths::ProjectDir(),
									TEXT("NarrativeBridge_Translated.csv"),
									TEXT("CSV Files (*.csv)|*.csv"),
									0, OutFiles);

								if (OutFiles.Num() > 0)
								{
									if (FNarrativeLocalizationManager::ExportToCSV(TranslatedRows, OutFiles[0]))
									{
										ShowLocNotification(
											FString::Printf(TEXT("AI translation complete — %d rows saved. Review before importing."),
												TranslatedRows.Num()),
											SNotificationItem::CS_Success);
									}
									else
									{
										ShowLocNotification("Failed to write translated CSV.",
											SNotificationItem::CS_Fail);
									}
								}
							});

						return FReply::Handled();
					})
				]

				// ── Separator ───────────────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[ SNew(SSeparator) ]

				// ── Section: Import Translations ─────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Step 4 - Import Translations"))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock)
					.Text(FText::FromString(
						"Import a reviewed CSV and write translations into UE5 string tables. "
						"Enter the UE culture code for the target language."))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
					[
						SNew(STextBlock).Text(FText::FromString("Culture Code:"))
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SAssignNew(CultureInput, SEditableTextBox)
						.HintText(FText::FromString("e.g. fr, ja, es, de, zh-Hans"))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					SNew(SButton)
					.Text(FText::FromString("Import CSV & Apply..."))
					.OnClicked_Lambda([WeakSelf, CultureInput]() -> FReply
					{
						FString CultureId = CultureInput.IsValid()
							? CultureInput->GetText().ToString().TrimStartAndEnd()
							: FString();

						if (CultureId.IsEmpty())
						{
							ShowLocNotification("Please enter a culture code (e.g. fr, ja, es).",
								SNotificationItem::CS_Fail);
							return FReply::Handled();
						}

						IDesktopPlatform* Desktop = FDesktopPlatformModule::Get();
						if (!Desktop) return FReply::Handled();

						TArray<FString> OutFiles;
						Desktop->OpenFileDialog(
							FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
							TEXT("Import Translated CSV"),
							FPaths::ProjectDir(),
							TEXT(""),
							TEXT("CSV Files (*.csv)|*.csv"),
							0, OutFiles);

						if (OutFiles.Num() > 0)
						{
							TArray<FNarrativeLocalizationManager::FLocRow> Rows =
								FNarrativeLocalizationManager::ImportFromCSV(OutFiles[0]);

							if (Rows.Num() == 0)
							{
								ShowLocNotification("CSV was empty or could not be parsed.",
									SNotificationItem::CS_Fail);
								return FReply::Handled();
							}

							int32 Written = FNarrativeLocalizationManager::ApplyTranslations(Rows, CultureId);
							ShowLocNotification(
								FString::Printf(TEXT("Applied %d translations for culture '%s'."),
									Written, *CultureId),
								SNotificationItem::CS_Success);
						}
						return FReply::Handled();
					})
				]

				// ── Status ──────────────────────────────────────────
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12)
				[
					MakeStatusText(StatusText)
				]
			]
		];
}

void FNarrativeVariableRegistryEditor::SaveAsset_Execute()
{
	FAssetEditorToolkit::SaveAsset_Execute();
	NarrativeSidecarUtils::SaveSidecar(Registry);
}

void FNarrativeVariableRegistryEditor::SyncFromJson()
{
	// Confirms, wraps in an undo transaction, and leaves the asset untouched if the
	// sidecar is unreadable. MarkPackageDirty is handled inside.
	if (NarrativeSidecarUtils::ConfirmAndLoadSidecar(Registry, FText::FromString(TEXT("registry"))))
	{
		// Rebuild tab widgets to reflect new data
		if (VariablesWidget.IsValid()) VariablesWidget->Rebuild();
		if (QuestsWidget.IsValid()) QuestsWidget->Rebuild();
		if (SpeakersWidget.IsValid()) SpeakersWidget->Rebuild();
	}
}

void FNarrativeVariableRegistryEditor::OnRegistryModified()
{
	if (Registry)
	{
		Registry->MarkPackageDirty();
	}
}
