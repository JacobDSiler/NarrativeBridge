#include "NarrativeGameContextEditor.h"
#include "Async/TaskGraphInterfaces.h"
#include "Async/Async.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "NarrativeGameContextWidget.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Misc/FileHelper.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const FName FNarrativeGameContextEditor::OverviewTabId  ("NarrativeContext_Overview");
const FName FNarrativeGameContextEditor::CharactersTabId("NarrativeContext_Characters");
const FName FNarrativeGameContextEditor::FactionsTabId  ("NarrativeContext_Factions");
const FName FNarrativeGameContextEditor::GlossaryTabId  ("NarrativeContext_Glossary");

void FNarrativeGameContextEditor::InitEditor(
	const EToolkitMode::Type Mode,
	const TSharedPtr<IToolkitHost>& InitToolkitHost,
	UNarrativeGameContext* InContext)
{
	Context = InContext;

	const TSharedRef<FTabManager::FLayout> Layout =
		FTabManager::NewLayout("NarrativeGameContextEditor_v1")
		->AddArea(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Horizontal)
			->Split(
				FTabManager::NewStack()
				->AddTab(OverviewTabId,   ETabState::OpenedTab)
				->AddTab(CharactersTabId, ETabState::OpenedTab)
				->AddTab(FactionsTabId,   ETabState::OpenedTab)
				->AddTab(GlossaryTabId,   ETabState::OpenedTab)
				->SetForegroundTab(OverviewTabId)
			)
		);

	InitAssetEditor(Mode, InitToolkitHost,
		FName("NarrativeGameContextEditorApp"),
		Layout, true, true, InContext);
}

void FNarrativeGameContextEditor::RegisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

	InTabManager->RegisterTabSpawner(OverviewTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnOverviewTab))
		.SetDisplayName(FText::FromString("Overview"));

	InTabManager->RegisterTabSpawner(CharactersTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnCharactersTab))
		.SetDisplayName(FText::FromString("Characters"));

	InTabManager->RegisterTabSpawner(FactionsTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnFactionsTab))
		.SetDisplayName(FText::FromString("Factions"));

	InTabManager->RegisterTabSpawner(GlossaryTabId,
		FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnGlossaryTab))
		.SetDisplayName(FText::FromString("Glossary"));
}

void FNarrativeGameContextEditor::UnregisterTabSpawners(
	const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(OverviewTabId);
	InTabManager->UnregisterTabSpawner(CharactersTabId);
	InTabManager->UnregisterTabSpawner(FactionsTabId);
	InTabManager->UnregisterTabSpawner(GlossaryTabId);
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnOverviewTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).TabRole(ETabRole::PanelTab)
	[
		SNew(SNarrativeGameContextWidget)
		.Editor(SharedThis(this))
		.Tab(ENarrativeContextTab::Overview)
	];
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnCharactersTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).TabRole(ETabRole::PanelTab)
	[
		SNew(SNarrativeGameContextWidget)
		.Editor(SharedThis(this))
		.Tab(ENarrativeContextTab::Characters)
	];
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnFactionsTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).TabRole(ETabRole::PanelTab)
	[
		SNew(SNarrativeGameContextWidget)
		.Editor(SharedThis(this))
		.Tab(ENarrativeContextTab::Factions)
	];
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnGlossaryTab(
	const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).TabRole(ETabRole::PanelTab)
	[
		SNew(SNarrativeGameContextWidget)
		.Editor(SharedThis(this))
		.Tab(ENarrativeContextTab::Glossary)
	];
}

void FNarrativeGameContextEditor::OnContextModified()
{
	if (Context) Context->MarkPackageDirty();
}

void FNarrativeGameContextEditor::ImportFromPDF()
{
	// Open file picker
	IDesktopPlatform* Platform = FDesktopPlatformModule::Get();
	if (!Platform) return;

	TArray<FString> Files;
	const bool bPicked = Platform->OpenFileDialog(
		nullptr,
		TEXT("Import Story/Book Context"),
		FPaths::ProjectDir(),
		TEXT(""),
		TEXT("Text & PDF Files (*.txt;*.pdf;*.md)|*.txt;*.pdf;*.md"),
		EFileDialogFlags::None,
		Files);

	if (!bPicked || Files.Num() == 0) return;

	FString FileContent;
	if (!FFileHelper::LoadFileToString(FileContent, *Files[0]))
	{
		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString("Could not read file. For PDFs, please export as .txt first."));
		return;
	}

	// Cap content to avoid huge token bills
	const int32 MaxChars = 15000;
	if (FileContent.Len() > MaxChars)
	{
		FileContent = FileContent.Left(MaxChars);
		UE_LOG(LogTemp, Warning,
			TEXT("[NarrativeBridge] Import truncated to %d chars to limit token usage."),
			MaxChars);
	}

	// Build extraction prompt
	FString SystemPrompt =
		TEXT("You are a literary analyst preparing a creative bible for a game adaptation. ")
		TEXT("Extract world-building data from the provided text and return ONLY valid JSON. ")
		TEXT("No markdown, no backticks, no explanation.\n\n")
		TEXT("Return this exact structure:\n")
		TEXT("{\"gameTitle\":\"\",\"genre\":\"\",\"setting\":\"\",\"worldTone\":\"\",\"keyLore\":\"\",")
		TEXT("\"characters\":[{\"name\":\"\",\"role\":\"\",\"personality\":\"\",\"speakingStyle\":\"\",\"relationships\":\"\"}],")
		TEXT("\"factions\":[{\"name\":\"\",\"description\":\"\",\"alignment\":\"\"}],")
		TEXT("\"glossary\":[{\"term\":\"\",\"definition\":\"\"}]}\n\n")
		TEXT("CRITICAL RULES — write as if you are INSIDE the world, not observing it:\n")
		TEXT("- setting: Write in present tense, sensory and specific. Use the world's own vocabulary. ")
		TEXT("No generic labels like 'steampunk' or 'industrial era'. Describe what you would SEE, SMELL, HEAR. ")
		TEXT("e.g. 'Sterope sprawls under permanent coal-haze, its Sky Bridge punching through the cloudline...'\n")
		TEXT("- keyLore: State facts as the inhabitants would know them, not as an outsider describing them. ")
		TEXT("e.g. 'Cavorite lifts everything heavier than air when refined correctly. The Skylarks run the Inquiry Office from the brass building on Meridian Street.'\n")
		TEXT("- characters: personality and speakingStyle must quote or closely paraphrase actual dialogue from the text. ")
		TEXT("e.g. speakingStyle: 'Dry, formal. Says more with silence than words. Calls people by rank, not name.'\n")
		TEXT("- factions: description should read like something a local would say about them, not a neutral summary.\n")
		TEXT("- glossary: definitions should be brief and in-world. Not 'a fictional anti-gravity mineral' but 'refined ore that defeats gravity when processed correctly'.\n")
		TEXT("- worldTone: one of Neutral, DarkGritty, Hopeful, Comedic, Mystery, Horror, Political, Romantic.\n")
		TEXT("- gameTitle: use the actual title if present, otherwise infer.\n")
		TEXT("- genre: use the world's own terms if possible, not genre labels.\n")
		TEXT("- Extract ALL named characters, ALL organisations, ALL invented terms. No limit on array length.\n")
		TEXT("- Return ONLY the JSON object.");

	FString UserPrompt = FString::Printf(
		TEXT("Extract ALL world-building context from this text. ")
		TEXT("This may be a novel, chapter, script, or story document. ")
		TEXT("Find every named character, location, organisation, and invented term. ")
		TEXT("Infer genre, setting, and tone from the writing. ")
		TEXT("Be thorough — extract everything useful for a game developer adapting this story.\n\n")
		TEXT("TEXT TO ANALYSE:\n%s"), *FileContent);

	// Send to Worker
	TSharedPtr<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("prompt"), UserPrompt);
	Body->SetStringField(TEXT("systemInstruction"), SystemPrompt);

	TSharedPtr<FJsonObject> Config = MakeShared<FJsonObject>();
	Config->SetNumberField(TEXT("temperature"), 0.2);
	Config->SetNumberField(TEXT("maxOutputTokens"), 8192);
	Body->SetObjectField(TEXT("config"), Config);

	FString BodyStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyStr);
	FJsonSerializer::Serialize(Body.ToSharedRef(), Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req =
		FHttpModule::Get().CreateRequest();
	Req->SetURL(TEXT("https://twilight-dew-e570.jacobdsiler.workers.dev/gemini"));
	Req->SetVerb(TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetHeader(TEXT("X-NarrativeBridge-Key"), TEXT("NB_SHARED_KEY_REDACTED"));
	Req->SetContentAsString(BodyStr);

	// Capture context and this for the callback
	UNarrativeGameContext* CtxPtr = Context;
	Req->OnProcessRequestComplete().BindLambda(
		[CtxPtr](FHttpRequestPtr, FHttpResponsePtr Response, bool bSuccess)
		{
			if (!bSuccess || !Response.IsValid() || Response->GetResponseCode() != 200)
			{
				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString("Import failed — could not reach the AI service."));
				return;
			}

			TSharedPtr<FJsonObject> RespJson;
			TSharedRef<TJsonReader<>> Reader =
				TJsonReaderFactory<>::Create(Response->GetContentAsString());
			if (!FJsonSerializer::Deserialize(Reader, RespJson)) return;

			FString ExtractedText;
			if (!RespJson->TryGetStringField(TEXT("text"), ExtractedText))
			{
				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString("Import failed: server returned no text field."));
				return;
			}
			UE_LOG(LogTemp, Log, TEXT("[NarrativeBridge] Import raw response: %s"),
				*ExtractedText.Left(500));

			// Strip markdown fences
			ExtractedText.TrimStartAndEndInline();
			if (ExtractedText.StartsWith(TEXT("```")))
			{
				int32 NL = ExtractedText.Find(TEXT("\n"));
				if (NL != INDEX_NONE) ExtractedText = ExtractedText.Mid(NL + 1);
				if (ExtractedText.EndsWith(TEXT("```")))
					ExtractedText = ExtractedText.LeftChop(3);
				ExtractedText.TrimStartAndEndInline();
			}

			// Parse and apply to asset
			TSharedPtr<FJsonObject> Extracted;
			TSharedRef<TJsonReader<>> JReader =
				TJsonReaderFactory<>::Create(ExtractedText);
			if (!FJsonSerializer::Deserialize(JReader, Extracted) || !Extracted.IsValid())
			{
				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString("Import failed — AI returned malformed data."));
				return;
			}

			// All UObject modification must happen on the game thread
			// Capture the extracted JSON as a string to pass across threads safely
			FString ExtractedStr = ExtractedText;
			AsyncTask(ENamedThreads::GameThread, [CtxPtr, ExtractedStr]()
			{
				if (!CtxPtr || !IsValid(CtxPtr)) return;

				TSharedPtr<FJsonObject> Data;
				TSharedRef<TJsonReader<>> R =
					TJsonReaderFactory<>::Create(ExtractedStr);
				if (!FJsonSerializer::Deserialize(R, Data) || !Data.IsValid())
				{
					FMessageDialog::Open(EAppMsgType::Ok,
						FText::FromString("Import failed: could not parse extracted data."));
					return;
				}

				// ── Scalar fields: only fill if currently empty ──────────────
				FString Val;
				if (Data->TryGetStringField(TEXT("gameTitle"), Val)
					&& !Val.IsEmpty() && CtxPtr->GameTitle.IsEmpty())
					CtxPtr->GameTitle = Val;
				if (Data->TryGetStringField(TEXT("genre"), Val)
					&& !Val.IsEmpty() && CtxPtr->Genre.IsEmpty())
					CtxPtr->Genre = Val;
				if (Data->TryGetStringField(TEXT("setting"), Val)
					&& !Val.IsEmpty())
				{
					// Append setting details rather than replace
					if (CtxPtr->Setting.IsEmpty())
						CtxPtr->Setting = Val;
					else if (!CtxPtr->Setting.Contains(Val.Left(40)))
						CtxPtr->Setting += TEXT(" ") + Val;
				}
				if (Data->TryGetStringField(TEXT("keyLore"), Val)
					&& !Val.IsEmpty())
				{
					// Append lore rather than replace
					if (CtxPtr->KeyLore.IsEmpty())
						CtxPtr->KeyLore = Val;
					else if (!CtxPtr->KeyLore.Contains(Val.Left(40)))
						CtxPtr->KeyLore += TEXT(" ") + Val;
				}

				// ── Characters: merge by name ────────────────────────────────
				int32 NewChars = 0;
				const TArray<TSharedPtr<FJsonValue>>* CharsArr;
				if (Data->TryGetArrayField(TEXT("characters"), CharsArr))
				{
					for (const TSharedPtr<FJsonValue>& CV : *CharsArr)
					{
						const TSharedPtr<FJsonObject>* CO;
						if (!CV->TryGetObject(CO)) continue;
						FString N;
						(*CO)->TryGetStringField(TEXT("name"), N);
						if (N.IsEmpty()) continue;
						const FName CharName = FName(*N);

						// Check if already exists
						FNB_CharacterEntry* Existing = CtxPtr->Characters.FindByPredicate(
							[&](const FNB_CharacterEntry& E){ return E.Name == CharName; });

						if (Existing)
						{
							// Enrich existing entry with any new info
							FString V;
							if (Existing->Role.IsEmpty() &&
								(*CO)->TryGetStringField(TEXT("role"), V))
								Existing->Role = V;
							if (Existing->Personality.IsEmpty() &&
								(*CO)->TryGetStringField(TEXT("personality"), V))
								Existing->Personality = V;
							if (Existing->SpeakingStyle.IsEmpty() &&
								(*CO)->TryGetStringField(TEXT("speakingStyle"), V))
								Existing->SpeakingStyle = V;
							if (Existing->Relationships.IsEmpty() &&
								(*CO)->TryGetStringField(TEXT("relationships"), V))
								Existing->Relationships = V;
						}
						else
						{
							// New character — add
							FNB_CharacterEntry C;
							C.Name = CharName;
							(*CO)->TryGetStringField(TEXT("role"),          C.Role);
							(*CO)->TryGetStringField(TEXT("personality"),   C.Personality);
							(*CO)->TryGetStringField(TEXT("speakingStyle"), C.SpeakingStyle);
							(*CO)->TryGetStringField(TEXT("relationships"), C.Relationships);
							CtxPtr->Characters.Add(C);
							NewChars++;
						}
					}
				}

				// ── Factions: merge by name ──────────────────────────────────
				int32 NewFactions = 0;
				const TArray<TSharedPtr<FJsonValue>>* FactArr;
				if (Data->TryGetArrayField(TEXT("factions"), FactArr))
				{
					for (const TSharedPtr<FJsonValue>& FV : *FactArr)
					{
						const TSharedPtr<FJsonObject>* FO;
						if (!FV->TryGetObject(FO)) continue;
						FString N;
						(*FO)->TryGetStringField(TEXT("name"), N);
						if (N.IsEmpty()) continue;
						const FName FacName = FName(*N);

						FNB_FactionEntry* Existing = CtxPtr->Factions.FindByPredicate(
							[&](const FNB_FactionEntry& E){ return E.Name == FacName; });

						if (!Existing)
						{
							FNB_FactionEntry F;
							F.Name = FacName;
							(*FO)->TryGetStringField(TEXT("description"), F.Description);
							(*FO)->TryGetStringField(TEXT("alignment"),   F.Alignment);
							CtxPtr->Factions.Add(F);
							NewFactions++;
						}
					}
				}

				// ── Glossary: merge by term ──────────────────────────────────
				int32 NewTerms = 0;
				const TArray<TSharedPtr<FJsonValue>>* GlossArr;
				if (Data->TryGetArrayField(TEXT("glossary"), GlossArr))
				{
					for (const TSharedPtr<FJsonValue>& GV : *GlossArr)
					{
						const TSharedPtr<FJsonObject>* GO;
						if (!GV->TryGetObject(GO)) continue;
						FNB_GlossaryEntry G;
						(*GO)->TryGetStringField(TEXT("term"),       G.Term);
						(*GO)->TryGetStringField(TEXT("definition"), G.Definition);
						if (!G.IsValid()) continue;

						const bool bExists = CtxPtr->Glossary.ContainsByPredicate(
							[&](const FNB_GlossaryEntry& E)
							{ return E.Term.Equals(G.Term, ESearchCase::IgnoreCase); });

						if (!bExists)
						{
							CtxPtr->Glossary.Add(G);
							NewTerms++;
						}
					}
				}

				CtxPtr->MarkPackageDirty();

				// Notify all open editors to refresh
				FPropertyChangedEvent ChangeEvent(nullptr);
				CtxPtr->PostEditChange();
				CtxPtr->PostEditUndo();

				// Force all open asset editors showing this asset to refresh
				GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()
					->CloseAllEditorsForAsset(CtxPtr);
				GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()
					->OpenEditorForAsset(CtxPtr);

				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString(FString::Printf(
						TEXT("Merge complete!\n\n")
						TEXT("+%d new character(s) (%d total)\n")
						TEXT("+%d new faction(s) (%d total)\n")
						TEXT("+%d new glossary term(s) (%d total)\n\n")
						TEXT("Existing entries were preserved. Save with Ctrl+S."),
						NewChars,    CtxPtr->Characters.Num(),
						NewFactions, CtxPtr->Factions.Num(),
						NewTerms,    CtxPtr->Glossary.Num())));
			});
		});

	Req->ProcessRequest();
	UE_LOG(LogTemp, Log, TEXT("[NarrativeBridge] PDF/text import request sent. Results will appear in a dialog when complete."));
}
