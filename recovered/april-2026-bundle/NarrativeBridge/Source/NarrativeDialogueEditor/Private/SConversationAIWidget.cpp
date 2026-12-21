#include "SConversationAIWidget.h"
#include "ConversationAssetEditor.h"
#include "NarrativeVariableRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "HAL/PlatformApplicationMisc.h"

// ============================================================================
// System Prompt
// ============================================================================
FString SConversationAIWidget::GetSystemPrompt()
{
	// Note: Using string concatenation to avoid raw string literal length limits
	FString Prompt;
	Prompt += TEXT("You are a dialogue writer working on a specific game with its own world, ");
	Prompt += TEXT("characters, and vocabulary. The game context will be provided. ");
	Prompt += TEXT("You MUST write dialogue that feels like it belongs in THAT world specifically — ");
	Prompt += TEXT("use the world's own terms, names, and speech patterns. ");
	Prompt += TEXT("Do NOT use generic fantasy or sci-fi language. ");
	Prompt += TEXT("If a character's voice is described, match it precisely.\n\n");
	Prompt += TEXT("Generate conversation trees in JSON for the NarrativeBridge UE5 plugin.\n\n");
	Prompt += TEXT("CRITICAL RULES:\n");
	Prompt += TEXT("- Return ONLY valid JSON. No markdown, no backticks, no explanation.\n");
	Prompt += TEXT("- Every pageId must be unique PascalCase, no spaces.\n");
	Prompt += TEXT("- Entry pages must have a page-level require tag.\n");
	Prompt += TEXT("- Terminal pages have empty choices [].\n");
	Prompt += TEXT("- Every non-terminal choice must have a goto tag pointing to a valid pageId.\n");
	Prompt += TEXT("- Quest tags: QuestStart, QuestComplete, QuestFail, QuestAbandon.\n");
	Prompt += TEXT("- Variable writes: set = VarName=value, setdefault = VarName=value.\n");
	Prompt += TEXT("- Lines: 1-2 sentences max. Natural in-character dialogue.\n");
	Prompt += TEXT("- Generate 4-6 pages maximum to stay within output limits.\n");
	Prompt += TEXT("- The JSON MUST be complete and valid. Stop adding pages before truncating.\n\n");
	Prompt += TEXT("OUTPUT FORMAT:\n");
	Prompt += TEXT("{\"startPageId\": \"FirstPage\", \"pages\": [...], \"nativeClass\": \"None\"}");
	return Prompt;
}

// ============================================================================
// Construct
// ============================================================================
void SConversationAIWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;
	Tone = TEXT("Neutral");

	LoadFormState();

	ChildSlot
	[
		SNew(SVerticalBox)

		// ── Form ──────────────────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.FillHeight(0.45f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[ BuildForm() ]
		]

		+ SVerticalBox::Slot().AutoHeight()
		[ SNew(SSeparator) ]

		// ── Result preview ────────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.FillHeight(0.45f)
		[
			BuildResultPanel()
		]

		+ SVerticalBox::Slot().AutoHeight()
		[ BuildStatusBar() ]
	];
}


// ============================================================================
// Game Context Helpers
// ============================================================================
UNarrativeGameContext* SConversationAIWidget::FindBestContext() const
{
	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(
		UNarrativeGameContext::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");
	TArray<FAssetData> Assets;
	AR.Get().GetAssets(Filter, Assets);

	if (Assets.Num() == 0) return nullptr;
	if (Assets.Num() == 1)
		return Cast<UNarrativeGameContext>(Assets[0].GetAsset());

	// Multiple — prefer global, then most recently modified
	for (const FAssetData& A : Assets)
		if (UNarrativeGameContext* C = Cast<UNarrativeGameContext>(A.GetAsset()))
			if (C->bIsGlobal) return C;

	return Cast<UNarrativeGameContext>(Assets[0].GetAsset());
}

TArray<FName> SConversationAIWidget::GetContextSpeakerNames() const
{
	TArray<FName> Names;
	if (UNarrativeGameContext* Ctx = ActiveContext.Get())
		Names = Ctx->GetAllCharacterNames();
	return Names;
}

// ============================================================================
// Form
// ============================================================================
TSharedRef<SWidget> SConversationAIWidget::BuildForm()
{
	// Load game context assets
	ContextOptions.Empty();
	ContextAssets.Empty();
	ContextOptions.Add(MakeShared<FString>("(no context)"));
	ContextAssets.Add(nullptr);
	{
		FAssetRegistryModule& AR =
			FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		FARFilter CtxFilter;
		CtxFilter.ClassPaths.Add(
			UNarrativeGameContext::StaticClass()->GetClassPathName());
		CtxFilter.bRecursivePaths = true;
		CtxFilter.PackagePaths.Add("/Game");
		TArray<FAssetData> CtxAssets;
		AR.Get().GetAssets(CtxFilter, CtxAssets);
		for (const FAssetData& A : CtxAssets)
			if (UNarrativeGameContext* C =
				Cast<UNarrativeGameContext>(A.GetAsset()))
			{
				ContextOptions.Add(MakeShared<FString>(
					C->GameTitle.IsEmpty()
						? C->GetName() : C->GameTitle));
				ContextAssets.Add(C);
			}
		// Auto-select best context
		if (!ActiveContext.IsValid())
			ActiveContext = FindBestContext();
	}

	// Tone options — stored as member so Slate doesn't outlive the array
	ToneOptions.Empty();
	for (const FString& T : {FString("Neutral"), FString("Serious"),
		FString("Comedic"), FString("Tense"), FString("Mysterious"),
		FString("Warm"), FString("Hostile")})
		ToneOptions.Add(MakeShared<FString>(T));

	// Quest ID options — stored as member so Slate doesn't outlive the array
	QuestOptions.Empty();
	QuestOptions.Add(MakeShared<FString>("(none)"));
	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(
		UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");
	TArray<FAssetData> RegAssets;
	AR.Get().GetAssets(Filter, RegAssets);
	for (const FAssetData& A : RegAssets)
		if (UNarrativeVariableRegistry* R =
			Cast<UNarrativeVariableRegistry>(A.GetAsset()))
			for (const FNB_QuestEntry& Q : R->Quests)
				if (Q.IsValid())
					QuestOptions.Add(MakeShared<FString>(Q.QuestId.ToString()));

	auto FieldRow = [](const FString& Label, TSharedRef<SWidget> Field)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(0.25f)
			.VAlign(VAlign_Center)
			.Padding(8.f, 4.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.7f,0.7f,0.7f)))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(0.75f)
			.Padding(0.f, 4.f, 8.f, 4.f)
			[ Field ];
	};

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 12.f, 8.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString("AI Dialogue Generator"))
			.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f, 8.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"Describe your NPC and situation. The AI will generate a complete "
				"conversation tree you can apply and then refine in the Craft tab."))
			.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
			.AutoWrapText(true)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Game Context",
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&ContextOptions)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
				{
					return SNew(STextBlock)
						.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					if (!Val) return;
					const int32 Idx = ContextOptions.IndexOfByPredicate(
						[&](const TSharedPtr<FString>& S)
						{ return S.IsValid() && *S == *Val; });
					if (ContextAssets.IsValidIndex(Idx))
						ActiveContext = ContextAssets[Idx];
				})
				[
					SNew(STextBlock)
					.Text_Lambda([this]() -> FText
					{
						if (UNarrativeGameContext* C = ActiveContext.Get())
							return FText::FromString(
								C->GameTitle.IsEmpty() ? C->GetName() : C->GameTitle);
						return FText::FromString("(no context)");
					})
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("NPC Name",
				SNew(SEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(NPCName); })
				.HintText(FText::FromString("e.g. Aldric the Blacksmith"))
				.OnTextChanged_Lambda([this](const FText& T)
				{ NPCName = T.ToString(); SaveFormState(); })
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Personality",
				SNew(SEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(NPCPersonality); })
				.HintText(FText::FromString(
					"e.g. Gruff but kind, proud of his craft, distrusts strangers"))
				.OnTextChanged_Lambda([this](const FText& T)
				{ NPCPersonality = T.ToString(); SaveFormState(); })
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Situation",
				SNew(SMultiLineEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(Situation); })
				.HintText(FText::FromString(
					"e.g. Player arrives in the village looking for a sword repair. "
					"Aldric has the only forge but is reluctant to help outsiders."))
				.AutoWrapText(true)
				.OnTextChanged_Lambda([this](const FText& T)
				{ Situation = T.ToString(); SaveFormState(); })
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Quest (optional)",
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&QuestOptions)
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
				{
					return SNew(STextBlock)
						.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					QuestId = (Val && *Val != "(none)") ? *Val : TEXT("");
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString("(none)"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Tone",
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&ToneOptions)
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
				{
					return SNew(STextBlock)
						.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				.OnSelectionChanged_Lambda([this](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					if (Val) { Tone = *Val; SaveFormState(); }
				})
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{ return FText::FromString(Tone); })
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Choices per page",
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					SNew(SSlider)
					.MinValue(2.f).MaxValue(4.f)
					.Value_Lambda([this]() { return (float)NumChoices; })
					.OnValueChanged_Lambda([this](float V)
					{ NumChoices = FMath::RoundToInt(V); SaveFormState(); })
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f,0.f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{ return FText::AsNumber(NumChoices); })
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Extra notes",
				SNew(SMultiLineEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(ExtraNotes); })
				.HintText(FText::FromString(
					"e.g. Should have an outcome where the player bribes him, "
					"and one where they help him find his missing hammer first."))
				.AutoWrapText(true)
				.OnTextChanged_Lambda([this](const FText& T)
				{ ExtraNotes = T.ToString(); SaveFormState(); })
			)
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f)
		[
			SAssignNew(GenerateButton, SButton)
			.Text(FText::FromString("Generate Dialogue"))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.HAlign(HAlign_Center)
			.IsEnabled_Lambda([this]() { return !bIsGenerating; })
			.OnClicked(this, &SConversationAIWidget::OnGenerate)
		];
}

// ============================================================================
// Result Panel
// ============================================================================
TSharedRef<SWidget> SConversationAIWidget::BuildResultPanel()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f, 8.f, 4.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString("Generated Dialogue Preview"))
				.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString("Regenerate"))
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.IsEnabled_Lambda([this]() { return bHasResult && !bIsGenerating; })
				.OnClicked(this, &SConversationAIWidget::OnRegeneratePressed)
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.Text(FText::FromString("Copy JSON"))
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Copy generated JSON to clipboard"))
				.IsEnabled_Lambda([this]() { return !LastGeneratedJSON.IsEmpty(); })
				.OnClicked_Lambda([this]() -> FReply
				{
					FPlatformApplicationMisc::ClipboardCopy(*LastGeneratedJSON);
					if (StatusText.IsValid())
						StatusText->SetText(FText::FromString("JSON copied to clipboard."));
					return FReply::Handled();
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SAssignNew(ApplyButton, SButton)
				.Text(FText::FromString("Apply to Asset"))
				.ButtonStyle(FAppStyle::Get(), "FlatButton.Primary")
				.IsEnabled_Lambda([this]() { return !LastGeneratedJSON.IsEmpty() && !bIsGenerating; })
				.OnClicked(this, &SConversationAIWidget::OnApplyToAsset)
			]
		]

		+ SVerticalBox::Slot().FillHeight(1.f).Padding(8.f, 0.f, 8.f, 4.f)
		[
			SNew(SBorder)
			.BorderBackgroundColor(FLinearColor(0.05f, 0.05f, 0.05f, 1.f))
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(ResultTextBox, SMultiLineEditableTextBox)
					.Text(FText::FromString(
						"Generated dialogue will appear here.\n\nFill in the form above and click Generate."))
					.AutoWrapText(true)
					.BackgroundColor(FLinearColor(0.05f, 0.05f, 0.05f, 1.f))
					.OnTextChanged_Lambda([this](const FText& T)
					{
						// Allow manual edits to be applied
						LastGeneratedJSON = T.ToString();
					})
				]
			]
		];
}

TSharedRef<SWidget> SConversationAIWidget::BuildStatusBar()
{
	return SNew(SBorder)
		.BorderBackgroundColor(FLinearColor(0.08f, 0.08f, 0.08f, 1.f))
		.Padding(FMargin(8.f, 4.f))
		[
			SAssignNew(StatusText, STextBlock)
			.Text(FText::FromString("Ready."))
			.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f,0.5f,0.5f)))
		];
}


// ============================================================================
// Form State Persistence
// ============================================================================
void SConversationAIWidget::SaveFormState() const
{
	const FString Section = TEXT("NarrativeBridge.AIWidget");
	GConfig->SetString(*Section, TEXT("NPCName"),        *NPCName,        GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("NPCPersonality"), *NPCPersonality, GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("Situation"),      *Situation,      GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("Tone"),           *Tone,           GEditorPerProjectIni);
	GConfig->SetString(*Section, TEXT("ExtraNotes"),     *ExtraNotes,     GEditorPerProjectIni);
	GConfig->SetInt   (*Section, TEXT("NumChoices"),     NumChoices,      GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}

void SConversationAIWidget::LoadFormState()
{
	const FString Section = TEXT("NarrativeBridge.AIWidget");
	GConfig->GetString(*Section, TEXT("NPCName"),        NPCName,        GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("NPCPersonality"), NPCPersonality, GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("Situation"),      Situation,      GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("Tone"),           Tone,           GEditorPerProjectIni);
	GConfig->GetString(*Section, TEXT("ExtraNotes"),     ExtraNotes,     GEditorPerProjectIni);
	GConfig->GetInt   (*Section, TEXT("NumChoices"),     NumChoices,     GEditorPerProjectIni);
	if (Tone.IsEmpty()) Tone = TEXT("Neutral");
	if (NumChoices < 2 || NumChoices > 4) NumChoices = 3;
}

// ============================================================================
// Generate
// ============================================================================
FReply SConversationAIWidget::OnGenerate()
{
	if (NPCName.IsEmpty())
	{
		StatusMessage = TEXT("Please enter an NPC name.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return FReply::Handled();
	}
	if (Situation.IsEmpty())
	{
		StatusMessage = TEXT("Please describe the situation.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return FReply::Handled();
	}

	SendRequest(BuildPrompt(), GetSystemPrompt());
	return FReply::Handled();
}

FReply SConversationAIWidget::OnRegeneratePressed()
{
	SendRequest(BuildPrompt(), GetSystemPrompt());
	return FReply::Handled();
}

FString SConversationAIWidget::BuildPrompt() const
{
	FString Prompt;

	// Prepend game context if available
	if (UNarrativeGameContext* Ctx = ActiveContext.Get())
	{
		const FString CtxSummary = Ctx->ToPromptSummary();
		if (!CtxSummary.IsEmpty())
			Prompt += FString::Printf(
				TEXT("GAME CONTEXT:\n%s\n---\n"), *CtxSummary);
	}

	Prompt += FString::Printf(TEXT("NPC NAME: %s\n"), *NPCName);
	Prompt += FString::Printf(TEXT("PERSONALITY: %s\n"),
		NPCPersonality.IsEmpty() ? TEXT("Not specified") : *NPCPersonality);
	Prompt += FString::Printf(TEXT("SITUATION: %s\n"), *Situation);
	Prompt += FString::Printf(TEXT("TONE: %s\n"), *Tone);
	Prompt += FString::Printf(TEXT("CHOICES PER PAGE: %d\n"), NumChoices);

	if (!QuestId.IsEmpty())
		Prompt += FString::Printf(
			TEXT("QUEST TO ATTACH: %s (use QuestStart/QuestComplete tags)\n"),
			*QuestId);

	if (!ExtraNotes.IsEmpty())
		Prompt += FString::Printf(TEXT("EXTRA NOTES: %s\n"), *ExtraNotes);

	Prompt += TEXT("\nGenerate a complete branching conversation tree. Keep each line 1-2 sentences. Ensure JSON is complete and valid, do not truncate. Return ONLY the JSON object, nothing else.");

	return Prompt;
}

// ============================================================================
// HTTP
// ============================================================================
void SConversationAIWidget::SendRequest(const FString& Prompt,
	const FString& SystemInstruction)
{
	bIsGenerating = true;
	bHasResult    = false;
	StatusMessage = TEXT("Generating dialogue...");

	if (StatusText.IsValid())
		StatusText->SetText(FText::FromString(StatusMessage));
	if (ResultTextBox.IsValid())
		ResultTextBox->SetText(FText::FromString("Thinking..."));

	// Build request JSON
	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField("prompt", Prompt);
	Root->SetStringField("systemInstruction", SystemInstruction);

	TSharedPtr<FJsonObject> Config = MakeShared<FJsonObject>();
	Config->SetNumberField("temperature", 0.7);
	Config->SetNumberField("maxOutputTokens", 8192);
	Root->SetObjectField("config", Config);

	FString BodyStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyStr);
	FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
		FHttpModule::Get().CreateRequest();
	Request->SetURL(WorkerUrl);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("X-NarrativeBridge-Key"), PluginKey);
	Request->SetContentAsString(BodyStr);
	Request->OnProcessRequestComplete().BindSP(
		this, &SConversationAIWidget::OnRequestComplete);
	Request->ProcessRequest();
}

void SConversationAIWidget::OnRequestComplete(
	FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess)
{
	bIsGenerating = false;

	if (!bSuccess || !Response.IsValid())
	{
		StatusMessage = TEXT("Network error — could not reach the generation service.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return;
	}

	if (Response->GetResponseCode() != 200)
	{
		StatusMessage = FString::Printf(
			TEXT("Server error %d. Please try again."),
			Response->GetResponseCode());
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return;
	}

	// Parse { "text": "..." } wrapper
	const FString ResponseStr = Response->GetContentAsString();
	TSharedPtr<FJsonObject> ResponseJson;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseStr);
	if (!FJsonSerializer::Deserialize(Reader, ResponseJson) || !ResponseJson.IsValid())
	{
		StatusMessage = TEXT("Failed to parse response from server.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return;
	}

	FString GeneratedText;
	if (!ResponseJson->TryGetStringField(TEXT("text"), GeneratedText))
	{
		FString ErrorMsg;
		ResponseJson->TryGetStringField(TEXT("error"), ErrorMsg);
		StatusMessage = FString::Printf(TEXT("Generation failed: %s"),
			ErrorMsg.IsEmpty() ? TEXT("Unknown error") : *ErrorMsg);
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return;
	}

	// Strip any markdown fences if Gemini added them despite instructions
	GeneratedText.TrimStartAndEndInline();
	if (GeneratedText.StartsWith(TEXT("```")))
	{
		int32 FirstNewline = GeneratedText.Find(TEXT("\n"));
		if (FirstNewline != INDEX_NONE)
			GeneratedText = GeneratedText.Mid(FirstNewline + 1);
		if (GeneratedText.EndsWith(TEXT("```")))
			GeneratedText = GeneratedText.LeftChop(3);
		GeneratedText.TrimStartAndEndInline();
	}

	LastGeneratedJSON = GeneratedText;

	// Show pretty-printed preview
	if (ResultTextBox.IsValid())
		ResultTextBox->SetText(FText::FromString(GeneratedText));

	// Attempt to repair truncated JSON by closing open brackets
	if (!GeneratedText.IsEmpty())
	{
		int32 BraceDepth = 0, BracketDepth = 0;
		for (TCHAR C : GeneratedText)
		{
			if      (C == TCHAR('{')) BraceDepth++;
			else if (C == TCHAR('}')) BraceDepth--;
			else if (C == TCHAR('[')) BracketDepth++;
			else if (C == TCHAR(']')) BracketDepth--;
		}
		for (int32 i = 0; i < FMath::Max(0, BracketDepth); i++)
			GeneratedText += TEXT("]");
		for (int32 i = 0; i < FMath::Max(0, BraceDepth); i++)
			GeneratedText += TEXT("}");
	}

	// Validate the JSON
	TSharedPtr<FJsonObject> ConvJson;
	TSharedRef<TJsonReader<>> ConvReader =
		TJsonReaderFactory<>::Create(GeneratedText);
	if (FJsonSerializer::Deserialize(ConvReader, ConvJson) && ConvJson.IsValid())
	{
		bHasResult = true;
		const TArray<TSharedPtr<FJsonValue>>* Pages;
		int32 PageCount = 0;
		if (ConvJson->TryGetArrayField(TEXT("pages"), Pages))
			PageCount = Pages->Num();
		StatusMessage = FString::Printf(
			TEXT("Generated successfully — %d pages. Click 'Apply to Asset' to use."),
			PageCount);
	}
	else
	{
		bHasResult = false;
		StatusMessage = TEXT("Generated but JSON is malformed. Try regenerating.");
	}

	if (StatusText.IsValid())
		StatusText->SetText(FText::FromString(StatusMessage));
}

// ============================================================================
// Apply to Asset
// ============================================================================
FReply SConversationAIWidget::OnApplyToAsset()
{
	if (!bHasResult || LastGeneratedJSON.IsEmpty())
		return FReply::Handled();

	auto Ed = EditorPtr.Pin();
	if (!Ed) return FReply::Handled();
	UConversationMock* Conv = Ed->GetConversation();
	if (!Conv) return FReply::Handled();

	if (!ParseGeneratedJSON(LastGeneratedJSON))
	{
		StatusMessage = TEXT("Failed to apply — JSON could not be parsed into pages.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return FReply::Handled();
	}

	Conv->MarkPackageDirty();
	StatusMessage = TEXT("Applied to asset. Switch to Craft tab to review and refine. "
		"Use Sync JSON + Ctrl+S to save.");
	if (StatusText.IsValid())
		StatusText->SetText(FText::FromString(StatusMessage));

	// Refresh the crafter if it's open
	// (The editor will handle this via the tab system)
	UE_LOG(LogTemp, Log, TEXT("[NarrativeBridge AI] Applied %d pages to %s"),
		Conv->Pages.Num(), *Conv->GetName());

	return FReply::Handled();
}

bool SConversationAIWidget::ParseGeneratedJSON(const FString& JsonText)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return false;
	UConversationMock* Conv = Ed->GetConversation();
	if (!Conv) return false;

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
		return false;

	// Clear existing pages
	Conv->Pages.Empty();

	// Start page ID
	FString StartId;
	if (Root->TryGetStringField(TEXT("startPageId"), StartId))
		Conv->StartPageId = FName(*StartId);

	// Parse pages array
	const TArray<TSharedPtr<FJsonValue>>* PagesArr;
	if (!Root->TryGetArrayField(TEXT("pages"), PagesArr))
		return false;

	for (const TSharedPtr<FJsonValue>& PageVal : *PagesArr)
	{
		const TSharedPtr<FJsonObject>* PageObj;
		if (!PageVal->TryGetObject(PageObj)) continue;

		FNB_DialoguePage Page;

		FString PageId;
		(*PageObj)->TryGetStringField(TEXT("pageId"), PageId);
		Page.PageId = FName(*PageId);

		// Parse page-level tags
		const TSharedPtr<FJsonObject>* PageTags;
		if ((*PageObj)->TryGetObjectField(TEXT("tags"), PageTags))
		{
			for (const auto& KVP : (*PageTags)->Values)
			{
				FString Val;
				KVP.Value->TryGetString(Val);
				Page.Tags.Add(FName(*KVP.Key), Val);
			}
		}

		// Parse lines
		const TArray<TSharedPtr<FJsonValue>>* LinesArr;
		if ((*PageObj)->TryGetArrayField(TEXT("lines"), LinesArr))
		{
			for (const TSharedPtr<FJsonValue>& LineVal : *LinesArr)
			{
				const TSharedPtr<FJsonObject>* LineObj;
				if (!LineVal->TryGetObject(LineObj)) continue;

				FNB_DialogueLine Line;
				FString Speaker, Text;
				(*LineObj)->TryGetStringField(TEXT("speaker"), Speaker);
				(*LineObj)->TryGetStringField(TEXT("text"), Text);
				Line.Speaker = FName(*Speaker);
				Line.Text    = FText::FromString(Text);

				// Per-line tags
				const TSharedPtr<FJsonObject>* LineTags;
				if ((*LineObj)->TryGetObjectField(TEXT("tags"), LineTags))
				{
					for (const auto& KVP : (*LineTags)->Values)
					{
						FString Val;
						KVP.Value->TryGetString(Val);
						Line.Tags.Add(FName(*KVP.Key), Val);
					}
				}

				Page.Lines.Add(Line);
			}
		}

		// Parse choices
		const TArray<TSharedPtr<FJsonValue>>* ChoicesArr;
		if ((*PageObj)->TryGetArrayField(TEXT("choices"), ChoicesArr))
		{
			for (const TSharedPtr<FJsonValue>& ChoiceVal : *ChoicesArr)
			{
				const TSharedPtr<FJsonObject>* ChoiceObj;
				if (!ChoiceVal->TryGetObject(ChoiceObj)) continue;

				FNB_DialogueChoice Choice;
				FString ChoiceText;
				(*ChoiceObj)->TryGetStringField(TEXT("text"), ChoiceText);
				Choice.Text = FText::FromString(ChoiceText);

				// Choice tags
				const TSharedPtr<FJsonObject>* ChoiceTags;
				if ((*ChoiceObj)->TryGetObjectField(TEXT("tags"), ChoiceTags))
				{
					for (const auto& KVP : (*ChoiceTags)->Values)
					{
						FString Val;
						KVP.Value->TryGetString(Val);
						Choice.Tags.Add(FName(*KVP.Key), Val);
					}
				}

				Page.Choices.Add(Choice);
			}
		}

		Conv->Pages.Add(Page);
	}

	return Conv->Pages.Num() > 0;
}
