// Copyright Jacob Siler. All rights reserved.

#include "SBarkAIWidget.h"
#include "BarkSetEditor.h"
#include "BarkSet.h"
#include "NarrativeBridgeSettings.h"
#include "ISettingsModule.h"
#include "NarrativeVariableRegistry.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

// ── Form State Persistence ───────────────────────────────────────────────────

FString SBarkAIWidget::GetAssetConfigSection() const
{
	auto Ed = EditorPtr.Pin();
	if (Ed)
	{
		if (UBarkSet* Set = Ed->GetBarkSet())
			return FString::Printf(TEXT("NarrativeBridge.BarkAIWidget.%s"), *Set->GetName());
	}
	return TEXT("NarrativeBridge.BarkAIWidget._default");
}

void SBarkAIWidget::SaveFormState() const
{
	const FString Section = GetAssetConfigSection();
	GConfig->SetString(*Section, TEXT("CharacterName"),  *CharacterName,  GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("Personality"),     *Personality,     GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("BarkSituation"),  *BarkSituation,  GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("Tone"),           *Tone,           GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("ExtraNotes"),     *ExtraNotes,     GEditorPerProjectIni);
	GConfig->SetInt   (*Section, TEXT("NumEntries"),     NumEntries,      GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}

void SBarkAIWidget::LoadFormState()
{
	const FString Section = GetAssetConfigSection();
	GConfig->GetString(*Section, TEXT("CharacterName"),  CharacterName,  GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("Personality"),     Personality,     GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("BarkSituation"),  BarkSituation,  GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("Tone"),           Tone,           GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("ExtraNotes"),     ExtraNotes,     GEditorPerProjectIni);
	GConfig->GetInt   (*Section, TEXT("NumEntries"),     NumEntries,     GEditorPerProjectIni);
	if (Tone.IsEmpty()) Tone = TEXT("Neutral");
	if (NumEntries < 3 || NumEntries > 12) NumEntries = 6;
}

// ── Construction ─────────────────────────────────────────────────────────────

void SBarkAIWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;

	LoadFormState();

	// Tone options
	ToneOptions.Empty();
	for (const FString& T : { TEXT("Neutral"), TEXT("Serious"), TEXT("Comedic"),
		TEXT("Tense"), TEXT("Mysterious"), TEXT("Warm"), TEXT("Hostile") })
	{
		ToneOptions.Add(MakeShared<FString>(T));
	}
	Tone = TEXT("Neutral");

	// Scan for game contexts
	{
		FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		TArray<FAssetData> Assets;
		ARM.Get().GetAssetsByClass(UNarrativeGameContext::StaticClass()->GetClassPathName(), Assets, true);
		ContextOptions.Empty();
		ContextAssets.Empty();
		for (const FAssetData& AD : Assets)
		{
			if (UNarrativeGameContext* Ctx = Cast<UNarrativeGameContext>(AD.GetAsset()))
			{
				ContextAssets.Add(Ctx);
				ContextOptions.Add(MakeShared<FString>(
					Ctx->GameTitle.IsEmpty() ? AD.AssetName.ToString() : Ctx->GameTitle));
				if (Ctx->bIsGlobal && !ActiveContext.IsValid())
					ActiveContext = Ctx;
			}
		}
		if (!ActiveContext.IsValid() && ContextAssets.Num() > 0)
			ActiveContext = ContextAssets[0];
	}

	// Build character name options from active context
	CharacterNameOptions.Empty();
	if (ActiveContext.IsValid())
	{
		for (const FNB_CharacterEntry& C : ActiveContext->Characters)
			CharacterNameOptions.Add(MakeShared<FString>(C.Name.ToString()));
	}

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(8)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[ BuildForm() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
			[ SNew(SSeparator) ]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[ BuildResultPanel() ]
		]
	];
}

// ── Form ─────────────────────────────────────────────────────────────────────

TSharedRef<SWidget> SBarkAIWidget::BuildForm()
{
	auto MakeLabel = [](const FString& Label) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock)
			.Text(FText::FromString(Label))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10));
	};

	return SNew(SVerticalBox)

		// Game Context
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ MakeLabel("Game Context") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&ContextOptions)
			.InitiallySelectedItem(ContextOptions.Num() > 0 ? ContextOptions[0] : nullptr)
			.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
			{
				return SNew(STextBlock).Text(FText::FromString(*Item));
			})
			.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Selected, ESelectInfo::Type)
			{
				if (!Selected.IsValid()) return;
				const int32 Idx = ContextOptions.IndexOfByPredicate(
					[&](const TSharedPtr<FString>& O) { return *O == *Selected; });
				if (ContextAssets.IsValidIndex(Idx))
				{
					ActiveContext = ContextAssets[Idx];
					CharacterNameOptions.Empty();
					for (const FNB_CharacterEntry& C : ActiveContext->Characters)
						CharacterNameOptions.Add(MakeShared<FString>(C.Name.ToString()));
				}
			})
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return FText::FromString(ActiveContext.IsValid()
						? (ActiveContext->GameTitle.IsEmpty()
							? ActiveContext->GetName() : ActiveContext->GameTitle)
						: TEXT("(none)"));
				})
			]
		]

		// Character Name
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ MakeLabel("Character Name") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(CharacterName))
			.HintText(FText::FromString("Type a character name (fuzzy-matches context)"))
			.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
			{
				CharacterName = Text.ToString();
				OnCharacterSelected(CharacterName);
				SaveFormState();
			})
		]

		// Personality (auto-filled)
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ MakeLabel("Personality") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(40)
			[
				SNew(SMultiLineEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(Personality); })
				.HintText(FText::FromString("Auto-filled from Game Context"))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					Personality = Text.ToString();
					SaveFormState();
				})
			]
		]

		// Bark Situation
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ MakeLabel("Bark Situation") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(80)
			[
				SNew(SMultiLineEditableTextBox)
				.HintText(FText::FromString("Describe what the character should bark about, under what conditions..."))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					BarkSituation = Text.ToString();
					SaveFormState();
				})
			]
		]

		// Tone + Num Entries (side by side)
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Tone") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&ToneOptions)
					.InitiallySelectedItem(ToneOptions.Num() > 0 ? ToneOptions[0] : nullptr)
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
					{
						return SNew(STextBlock).Text(FText::FromString(*Item));
					})
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Selected, ESelectInfo::Type)
					{
						if (Selected.IsValid()) { Tone = *Selected; SaveFormState(); }
					})
					[
						SNew(STextBlock).Text_Lambda([this]()
						{
							return FText::FromString(Tone);
						})
					]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Number of Entries") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(NumEntries)
					.MinValue(3).MaxValue(12)
					.OnValueCommitted_Lambda([this](int32 Val, ETextCommit::Type)
					{
						NumEntries = Val; SaveFormState();
					})
				]
			]
		]

		// Extra Notes
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ MakeLabel("Extra Notes") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(40)
			[
				SNew(SMultiLineEditableTextBox)
				.HintText(FText::FromString("Any additional instructions for the AI..."))
				.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
				{
					ExtraNotes = Text.ToString(); SaveFormState();
				})
			]
		]

		// Generate button
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SAssignNew(GenerateButton, SButton)
			.HAlign(HAlign_Center)
			.IsEnabled_Lambda([this]() { return !bIsGenerating; })
			.OnClicked(this, &SBarkAIWidget::OnGenerate)
			[
				SNew(STextBlock)
				.Text_Lambda([this]()
				{
					return FText::FromString(bIsGenerating
						? TEXT("Generating...") : TEXT("Generate Bark Set"));
				})
				.Justification(ETextJustify::Center)
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4, 2)
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.HAlign(HAlign_Center)
			.OnClicked_Lambda([]() -> FReply
			{
				if (ISettingsModule* S = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
					S->ShowViewer("Project", "Plugins", "NarrativeBridge");
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString("AI Settings..."))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
			]
		];
}

// ── Result Panel ─────────────────────────────────────────────────────────────

TSharedRef<SWidget> SBarkAIWidget::BuildResultPanel()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SAssignNew(StatusText, STextBlock)
			.Text_Lambda([this]() { return FText::FromString(StatusMessage); })
		]

		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(2)
		[
			SAssignNew(ResultTextBox, SMultiLineEditableTextBox)
			.IsReadOnly(true)
			.Text_Lambda([this]() { return FText::FromString(LastGeneratedJSON); })
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SAssignNew(ApplyButton, SButton)
			.HAlign(HAlign_Center)
			.IsEnabled_Lambda([this]() { return bHasResult; })
			.OnClicked(this, &SBarkAIWidget::OnApplyToAsset)
			[
				SNew(STextBlock)
				.Text(FText::FromString("Apply to Bark Set"))
				.Justification(ETextJustify::Center)
			]
		];
}

// ── Character Matching ───────────────────────────────────────────────────────

void SBarkAIWidget::OnCharacterSelected(const FString& SelectedName)
{
	if (!ActiveContext.IsValid()) return;

	const FNB_CharacterEntry* Match = nullptr;
	const FString Lower = SelectedName.ToLower();

	// Exact match
	for (const auto& C : ActiveContext->Characters)
	{
		if (C.Name.ToString() == SelectedName) { Match = &C; break; }
	}
	// Case-insensitive
	if (!Match)
	{
		for (const auto& C : ActiveContext->Characters)
		{
			if (C.Name.ToString().ToLower() == Lower) { Match = &C; break; }
		}
	}
	// Partial substring
	if (!Match)
	{
		for (const auto& C : ActiveContext->Characters)
		{
			if (C.Name.ToString().ToLower().Contains(Lower) || Lower.Contains(C.Name.ToString().ToLower()))
			{
				Match = &C;
				break;
			}
		}
	}

	if (Match)
	{
		if (Personality.IsEmpty())
			Personality = Match->Personality;
		StatusMessage = FString::Printf(TEXT("Matched character: %s"), *Match->Name.ToString());
	}
	else
	{
		StatusMessage = FString::Printf(TEXT("No character match for '%s'. Consider adding to Game Context."), *SelectedName);
	}
}

UNarrativeGameContext* SBarkAIWidget::FindBestContext() const
{
	for (UNarrativeGameContext* Ctx : ContextAssets)
	{
		if (Ctx && Ctx->bIsGlobal) return Ctx;
	}
	return ContextAssets.Num() > 0 ? ContextAssets[0] : nullptr;
}

// ── System Prompt ────────────────────────────────────────────────────────────

FString SBarkAIWidget::GetSystemPrompt()
{
	return TEXT(
		"You are an ambient dialogue writer for a video game using the NarrativeBridge UE5 plugin.\n"
		"Generate bark sets in JSON format.\n\n"

		"WHAT ARE BARKS:\n"
		"- Short, one-line ambient dialogues NPCs say without player interaction.\n"
		"- Triggered by proximity, events, or manual calls. NOT conversations.\n"
		"- Each bark has a condition that must pass for it to be eligible.\n"
		"- Selected by priority (highest first), then weighted random among equal priority.\n\n"

		"CONDITION SYNTAX:\n"
		"- QuestState_<QuestId>==<State> where State is: None, Started, Completed, Failed, Abandoned\n"
		"- <BoolVar>==true or <BoolVar>==false\n"
		"- <IntVar>>5, <IntVar><=10, <IntVar>==3\n"
		"- <StringVar>==SomeValue\n"
		"- tag:Story.Act1.Done (gameplay tag presence check)\n"
		"- Compound: cond1 && cond2 (AND), cond1 || cond2 (OR)\n"
		"- Empty condition = always eligible (good for idle fallback barks)\n\n"

		"PRIORITY & WEIGHT:\n"
		"- Higher priority entries are chosen FIRST (e.g., priority 20 beats priority 10).\n"
		"- Among equal priority, entries are chosen randomly weighted by their weight value.\n"
		"- Use high priority for quest-critical barks, low priority for idle chatter.\n"
		"- Use weight to vary selection among equally important barks.\n\n"

		"COOLDOWN & MAX PLAYS:\n"
		"- cooldownSeconds: minimum time between repeats (0 = no cooldown).\n"
		"- maxPlays: maximum total fires (0 = unlimited). Use 1 for one-shot barks.\n\n"

		"CRITICAL RULES:\n"
		"- Return ONLY valid JSON. No markdown, no backticks, no explanation.\n"
		"- Each entry text must be 1 sentence, spoken naturally in-character.\n"
		"- Use the character's personality and speaking style.\n"
		"- Group related barks by condition — several entries per quest/state.\n"
		"- ONLY use the registered variables and quests listed in the prompt. Do NOT invent new ones.\n"
		"- Vary priority: quest-relevant barks > idle chatter.\n"
		"- Include 1-2 low-priority idle barks with empty condition as fallbacks.\n"
		"- The JSON MUST be complete and valid.\n\n"

		"OUTPUT FORMAT:\n"
		"{\n"
		"  \"contextTags\": [],\n"
		"  \"triggerEventKey\": \"\",\n"
		"  \"entries\": [\n"
		"    {\n"
		"      \"text\": \"What the NPC says. One natural sentence.\",\n"
		"      \"priority\": 10,\n"
		"      \"weight\": 1,\n"
		"      \"cooldownSeconds\": 15.0,\n"
		"      \"maxPlays\": 0,\n"
		"      \"condition\": \"QuestState_FindRing==Started\",\n"
		"      \"tags\": {}\n"
		"    }\n"
		"  ]\n"
		"}\n"
	);
}

// ── Prompt Building ──────────────────────────────────────────────────────────

FString SBarkAIWidget::BuildPrompt() const
{
	FString Prompt;

	// Game context
	if (UNarrativeGameContext* Ctx = ActiveContext.Get())
	{
		const FString Summary = Ctx->ToPromptSummary();
		if (!Summary.IsEmpty())
			Prompt += FString::Printf(TEXT("GAME CONTEXT:\n%s\n---\n"), *Summary);
	}

	// Variables & quests from registries
	{
		FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		TArray<FAssetData> Assets;
		ARM.Get().GetAssetsByClass(UNarrativeVariableRegistry::StaticClass()->GetClassPathName(), Assets, true);

		TArray<FString> VarLines, QuestLines;
		for (const FAssetData& AD : Assets)
		{
			if (UNarrativeVariableRegistry* NVR = Cast<UNarrativeVariableRegistry>(AD.GetAsset()))
			{
				for (const FNB_VariableEntry& V : NVR->Variables)
				{
					FString TypeStr;
					switch (V.Type)
					{
					case ENB_VarType::Bool:   TypeStr = TEXT("Bool"); break;
					case ENB_VarType::Int:    TypeStr = TEXT("Int"); break;
					case ENB_VarType::Float:  TypeStr = TEXT("Float"); break;
					case ENB_VarType::String: TypeStr = TEXT("String"); break;
					}
					VarLines.Add(FString::Printf(TEXT("  %s (%s) — %s"),
						*V.Name.ToString(), *TypeStr,
						V.Description.IsEmpty() ? TEXT("no description") : *V.Description));
				}
				for (const FNB_QuestEntry& Q : NVR->Quests)
				{
					QuestLines.Add(FString::Printf(TEXT("  %s — %s"),
						*Q.QuestId.ToString(), *Q.DisplayName));
				}
			}
		}

		if (VarLines.Num() > 0)
		{
			Prompt += TEXT("REGISTERED VARIABLES (use ONLY these in conditions):\n");
			for (const FString& L : VarLines) Prompt += L + TEXT("\n");
			Prompt += TEXT("---\n");
		}

		if (QuestLines.Num() > 0)
		{
			Prompt += TEXT("REGISTERED QUESTS (use ONLY these in QuestState_ conditions):\n");
			for (const FString& L : QuestLines) Prompt += L + TEXT("\n");
			Prompt += TEXT("---\n");
		}
	}

	// User inputs
	Prompt += FString::Printf(TEXT("CHARACTER NAME: %s\n"), *CharacterName);
	Prompt += FString::Printf(TEXT("PERSONALITY: %s\n"),
		Personality.IsEmpty() ? TEXT("Not specified") : *Personality);
	Prompt += FString::Printf(TEXT("BARK SITUATION: %s\n"), *BarkSituation);
	Prompt += FString::Printf(TEXT("TONE: %s\n"), *Tone);
	Prompt += FString::Printf(TEXT("NUMBER OF ENTRIES: %d\n"), NumEntries);

	if (!ExtraNotes.IsEmpty())
		Prompt += FString::Printf(TEXT("EXTRA NOTES: %s\n"), *ExtraNotes);

	return Prompt;
}

// ── Generate Action ──────────────────────────────────────────────────────────

FReply SBarkAIWidget::OnGenerate()
{
	if (CharacterName.IsEmpty())
	{
		StatusMessage = TEXT("Please enter a character name.");
		return FReply::Handled();
	}
	if (BarkSituation.IsEmpty())
	{
		StatusMessage = TEXT("Please describe the bark situation.");
		return FReply::Handled();
	}

	bIsGenerating = true;
	bHasResult = false;
	StatusMessage = TEXT("Sending request to AI worker...");
	LastGeneratedJSON.Empty();

	SendRequest(BuildPrompt(), GetSystemPrompt());
	return FReply::Handled();
}

// ── HTTP ─────────────────────────────────────────────────────────────────────

void SBarkAIWidget::SendRequest(const FString& Prompt, const FString& SystemInstruction)
{
	const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
	const FString Url = Settings->AIWorkerURL;
	// Keys live in per-user editor settings, not DefaultGame.ini.
	FString Key = UNarrativeBridgeUserSettings::GetEffectiveWorkerKey();

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("prompt"), Prompt);
	Root->SetStringField(TEXT("systemInstruction"), SystemInstruction);

	TSharedRef<FJsonObject> Config = MakeShared<FJsonObject>();
	Config->SetNumberField(TEXT("temperature"), Settings->AITemperature);
	Config->SetNumberField(TEXT("maxOutputTokens"), Settings->AIMaxOutputTokens);
	Root->SetObjectField(TEXT("config"), Config);

	FString Body;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
	FJsonSerializer::Serialize(Root, Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("X-NarrativeBridge-Key"), Key);
	Request->SetContentAsString(Body);
	Request->OnProcessRequestComplete().BindSP(this, &SBarkAIWidget::OnRequestComplete);
	Request->ProcessRequest();
}

void SBarkAIWidget::OnRequestComplete(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess)
{
	bIsGenerating = false;

	if (!bSuccess || !Response.IsValid())
	{
		StatusMessage = TEXT("Request failed. Check your network connection.");
		return;
	}

	const int32 Code = Response->GetResponseCode();
	if (Code != 200)
	{
		const FString Body = Response->GetContentAsString().Left(300);
		if (Code == 429)
			StatusMessage = TEXT("Rate limited. Wait a moment and try again.");
		else
			StatusMessage = FString::Printf(TEXT("Server error (%d): %s"), Code, *Body);
		UE_LOG(LogTemp, Warning, TEXT("BarkAI: HTTP %d — %s"), Code, *Response->GetContentAsString());
		return;
	}

	const FString ResponseBody = Response->GetContentAsString();

	TSharedPtr<FJsonObject> ResponseJson;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
	if (!FJsonSerializer::Deserialize(Reader, ResponseJson) || !ResponseJson.IsValid())
	{
		StatusMessage = TEXT("Failed to parse response JSON.");
		return;
	}

	FString GeneratedText;
	if (!ResponseJson->TryGetStringField(TEXT("text"), GeneratedText))
	{
		FString Error;
		if (ResponseJson->TryGetStringField(TEXT("error"), Error))
			StatusMessage = FString::Printf(TEXT("AI error: %s"), *Error);
		else
			StatusMessage = TEXT("Response missing 'text' field.");
		return;
	}

	// Strip markdown fences
	if (GeneratedText.StartsWith(TEXT("```")))
	{
		int32 FirstNewline = GeneratedText.Find(TEXT("\n"));
		if (FirstNewline != INDEX_NONE)
			GeneratedText = GeneratedText.Mid(FirstNewline + 1);
		if (GeneratedText.EndsWith(TEXT("```")))
			GeneratedText = GeneratedText.LeftChop(3);
		GeneratedText.TrimStartAndEndInline();
	}

	// Repair truncated JSON
	{
		int32 OpenBraces = 0, OpenBrackets = 0;
		for (const TCHAR C : GeneratedText)
		{
			if (C == '{') OpenBraces++;
			else if (C == '}') OpenBraces--;
			else if (C == '[') OpenBrackets++;
			else if (C == ']') OpenBrackets--;
		}
		while (OpenBrackets > 0) { GeneratedText += TEXT("]"); OpenBrackets--; }
		while (OpenBraces > 0)  { GeneratedText += TEXT("}"); OpenBraces--; }
	}

	LastGeneratedJSON = GeneratedText;

	// Validate
	TSharedPtr<FJsonObject> TestParse;
	TSharedRef<TJsonReader<>> TestReader = TJsonReaderFactory<>::Create(GeneratedText);
	if (FJsonSerializer::Deserialize(TestReader, TestParse) && TestParse.IsValid())
	{
		bHasResult = true;
		StatusMessage = TEXT("Generation complete! Review and click Apply.");
	}
	else
	{
		StatusMessage = TEXT("Generated JSON is invalid. Try regenerating.");
	}
}

// ── Apply to Asset ───────────────────────────────────────────────────────────

FReply SBarkAIWidget::OnApplyToAsset()
{
	if (!bHasResult || LastGeneratedJSON.IsEmpty())
		return FReply::Handled();

	if (ParseGeneratedJSON(LastGeneratedJSON))
	{
		auto Editor = EditorPtr.Pin();
		if (Editor.IsValid())
		{
			Editor->GetBarkSet()->MarkPackageDirty();
			Editor->RefreshAllViews();
		}
		StatusMessage = TEXT("Applied to Bark Set successfully!");
	}
	else
	{
		StatusMessage = TEXT("Failed to parse generated JSON into bark entries.");
	}
	return FReply::Handled();
}

bool SBarkAIWidget::ParseGeneratedJSON(const FString& JsonText)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor.IsValid()) return false;
	UBarkSet* Set = Editor->GetBarkSet();
	if (!Set) return false;

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		return false;

	// Parse contextTags
	Set->ContextTags = FGameplayTagContainer();
	const TArray<TSharedPtr<FJsonValue>>* CtxTagsArray;
	if (Root->TryGetArrayField(TEXT("contextTags"), CtxTagsArray))
	{
		for (const auto& Val : *CtxTagsArray)
		{
			FString TagStr;
			if (Val->TryGetString(TagStr))
			{
				FGameplayTag ParsedTag = FGameplayTag::RequestGameplayTag(FName(*TagStr), false);
				if (ParsedTag.IsValid())
					Set->ContextTags.AddTag(ParsedTag);
			}
		}
	}

	// Parse triggerEventKey
	FString TriggerKey;
	if (Root->TryGetStringField(TEXT("triggerEventKey"), TriggerKey) && !TriggerKey.IsEmpty())
		Set->TriggerEventKey = FName(*TriggerKey);
	else
		Set->TriggerEventKey = NAME_None;

	// Parse entries
	const TArray<TSharedPtr<FJsonValue>>* EntriesArray;
	if (!Root->TryGetArrayField(TEXT("entries"), EntriesArray))
	{
		UE_LOG(LogTemp, Warning, TEXT("[BarkAI] Missing 'entries' array in generated JSON — cannot build bark set."));
		return false;
	}

	Set->Entries.Empty();
	for (const auto& EntryVal : *EntriesArray)
	{
		const TSharedPtr<FJsonObject>* EntryObj;
		if (!EntryVal->TryGetObject(EntryObj)) continue;

		FNB_BarkEntry Entry;

		FString TextStr;
		if ((*EntryObj)->TryGetStringField(TEXT("text"), TextStr))
			Entry.Text = FText::FromString(TextStr);

		if (Entry.Text.IsEmpty())
		{
			UE_LOG(LogTemp, Warning, TEXT("[BarkAI] Skipping entry with empty text."));
			continue;
		}

		double PriorityVal, WeightVal, CooldownVal, MaxPlaysVal;
		if ((*EntryObj)->TryGetNumberField(TEXT("priority"), PriorityVal))
			Entry.Priority = static_cast<int32>(PriorityVal);
		if ((*EntryObj)->TryGetNumberField(TEXT("weight"), WeightVal))
			Entry.Weight = static_cast<int32>(WeightVal);
		if ((*EntryObj)->TryGetNumberField(TEXT("cooldownSeconds"), CooldownVal))
			Entry.CooldownSeconds = static_cast<float>(CooldownVal);
		if ((*EntryObj)->TryGetNumberField(TEXT("maxPlays"), MaxPlaysVal))
			Entry.MaxPlays = static_cast<int32>(MaxPlaysVal);

		FString Condition;
		if ((*EntryObj)->TryGetStringField(TEXT("condition"), Condition) && !Condition.IsEmpty())
			Entry.Tags.Add(FName("require"), Condition);

		// Extra tags
		const TSharedPtr<FJsonObject>* TagsObj;
		if ((*EntryObj)->TryGetObjectField(TEXT("tags"), TagsObj))
		{
			for (const auto& Pair : (*TagsObj)->Values)
			{
				FString Val;
				if (Pair.Value->TryGetString(Val))
					Entry.Tags.Add(FName(*Pair.Key), Val);
			}
		}

		Set->Entries.Add(Entry);
	}

	UE_LOG(LogTemp, Log, TEXT("SBarkAIWidget: Parsed %d bark entries."), Set->Entries.Num());
	return Set->Entries.Num() > 0;
}
