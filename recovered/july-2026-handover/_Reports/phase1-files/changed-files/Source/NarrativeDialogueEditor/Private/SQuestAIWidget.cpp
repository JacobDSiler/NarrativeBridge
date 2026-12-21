// Copyright Jacob Siler. All rights reserved.

#include "SQuestAIWidget.h"
#include "QuestEditor.h"
#include "QuestAsset.h"
#include "NarrativeBridgeSettings.h"
#include "ISettingsModule.h"
#include "NarrativeVariableRegistry.h"
#include "HttpModule.h"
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

// ── Persistence ──────────────────────────────────────────────────────────────

FString SQuestAIWidget::GetAssetConfigSection() const
{
	auto Ed = EditorPtr.Pin();
	if (Ed)
		if (UQuestAsset* Q = Ed->GetQuest())
			return FString::Printf(TEXT("NarrativeBridge.QuestAIWidget.%s"), *Q->GetName());
	return TEXT("NarrativeBridge.QuestAIWidget._default");
}

void SQuestAIWidget::SaveFormState() const
{
	const FString S = GetAssetConfigSection();
	GConfig->SetString(*S, TEXT("QuestGiver"),    *QuestGiverName,  GEditorPerProjectIni);
	GConfig->SetString(*S, TEXT("QuestDesc"),     *QuestDescription, GEditorPerProjectIni);
	GConfig->SetString(*S, TEXT("Tone"),          *Tone,            GEditorPerProjectIni);
	GConfig->SetString(*S, TEXT("ExtraNotes"),    *ExtraNotes,      GEditorPerProjectIni);
	GConfig->SetInt   (*S, TEXT("NumObjectives"), NumObjectives,    GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}

void SQuestAIWidget::LoadFormState()
{
	const FString S = GetAssetConfigSection();
	GConfig->GetString(*S, TEXT("QuestGiver"),    QuestGiverName,  GEditorPerProjectIni);
	GConfig->GetString(*S, TEXT("QuestDesc"),     QuestDescription, GEditorPerProjectIni);
	GConfig->GetString(*S, TEXT("Tone"),          Tone,            GEditorPerProjectIni);
	GConfig->GetString(*S, TEXT("ExtraNotes"),    ExtraNotes,      GEditorPerProjectIni);
	GConfig->GetInt   (*S, TEXT("NumObjectives"), NumObjectives,   GEditorPerProjectIni);
	if (Tone.IsEmpty()) Tone = TEXT("Neutral");
	if (NumObjectives < 2 || NumObjectives > 8) NumObjectives = 4;
}

// ── Construct ────────────────────────────────────────────────────────────────

void SQuestAIWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;
	LoadFormState();

	for (const FString& T : { TEXT("Neutral"), TEXT("Serious"), TEXT("Comedic"),
		TEXT("Tense"), TEXT("Mysterious"), TEXT("Warm"), TEXT("Hostile") })
		ToneOptions.Add(MakeShared<FString>(T));

	// Scan game contexts
	FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Assets;
	ARM.Get().GetAssetsByClass(UNarrativeGameContext::StaticClass()->GetClassPathName(), Assets, true);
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

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot().Padding(8)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight() [ BuildForm() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8) [ SNew(SSeparator) ]
			+ SVerticalBox::Slot().FillHeight(1.0f) [ BuildResultPanel() ]
		]
	];
}

// ── Form ─────────────────────────────────────────────────────────────────────

TSharedRef<SWidget> SQuestAIWidget::BuildForm()
{
	auto MakeLabel = [](const FString& L) -> TSharedRef<SWidget>
	{
		return SNew(STextBlock).Text(FText::FromString(L))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10));
	};

	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(2) [ MakeLabel("Game Context") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&ContextOptions)
			.InitiallySelectedItem(ContextOptions.Num() > 0 ? ContextOptions[0] : nullptr)
			.OnGenerateWidget_Lambda([](TSharedPtr<FString> Item)
			{ return SNew(STextBlock).Text(FText::FromString(*Item)); })
			.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Sel, ESelectInfo::Type)
			{
				if (!Sel.IsValid()) return;
				const int32 Idx = ContextOptions.IndexOfByPredicate(
					[&](const TSharedPtr<FString>& O) { return *O == *Sel; });
				if (ContextAssets.IsValidIndex(Idx)) ActiveContext = ContextAssets[Idx];
			})
			[ SNew(STextBlock).Text_Lambda([this]()
			{
				return FText::FromString(ActiveContext.IsValid()
					? (ActiveContext->GameTitle.IsEmpty() ? ActiveContext->GetName() : ActiveContext->GameTitle)
					: TEXT("(none)"));
			}) ]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(2) [ MakeLabel("Quest Giver") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SEditableTextBox)
			.Text(FText::FromString(QuestGiverName))
			.HintText(FText::FromString("NPC who gives this quest"))
			.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
			{ QuestGiverName = T.ToString(); OnQuestGiverSelected(QuestGiverName); SaveFormState(); })
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(2) [ MakeLabel("Quest Description") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(80)
			[
				SNew(SMultiLineEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(QuestDescription); })
				.HintText(FText::FromString("Describe what happens in this quest..."))
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{ QuestDescription = T.ToString(); SaveFormState(); })
			]
		]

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
					{ return SNew(STextBlock).Text(FText::FromString(*Item)); })
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Sel, ESelectInfo::Type)
					{ if (Sel.IsValid()) { Tone = *Sel; SaveFormState(); } })
					[ SNew(STextBlock).Text_Lambda([this]() { return FText::FromString(Tone); }) ]
				]
			]
			+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(2)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ MakeLabel("Number of Objectives") ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SSpinBox<int32>)
					.Value(NumObjectives).MinValue(2).MaxValue(8)
					.OnValueCommitted_Lambda([this](int32 V, ETextCommit::Type)
					{ NumObjectives = V; SaveFormState(); })
				]
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(2) [ MakeLabel("Extra Notes") ]
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[
			SNew(SBox).MinDesiredHeight(40)
			[
				SNew(SMultiLineEditableTextBox)
				.HintText(FText::FromString("Additional instructions..."))
				.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
				{ ExtraNotes = T.ToString(); SaveFormState(); })
			]
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SButton).HAlign(HAlign_Center)
			.IsEnabled_Lambda([this]() { return !bIsGenerating; })
			.OnClicked(this, &SQuestAIWidget::OnGenerate)
			[ SNew(STextBlock).Text_Lambda([this]()
			{
				return FText::FromString(bIsGenerating ? TEXT("Generating...") : TEXT("Generate Quest"));
			}).Justification(ETextJustify::Center) ]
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

TSharedRef<SWidget> SQuestAIWidget::BuildResultPanel()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2)
		[ SAssignNew(StatusText, STextBlock).Text_Lambda([this]() { return FText::FromString(StatusMessage); }) ]
		+ SVerticalBox::Slot().FillHeight(1.0f).Padding(2)
		[ SAssignNew(ResultTextBox, SMultiLineEditableTextBox).IsReadOnly(true)
			.Text_Lambda([this]() { return FText::FromString(LastGeneratedJSON); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(4)
		[
			SNew(SButton).HAlign(HAlign_Center)
			.IsEnabled_Lambda([this]() { return bHasResult; })
			.OnClicked(this, &SQuestAIWidget::OnApplyToAsset)
			[ SNew(STextBlock).Text(FText::FromString("Apply to Quest")).Justification(ETextJustify::Center) ]
		];
}

// ── Character Matching ───────────────────────────────────────────────────────

void SQuestAIWidget::OnQuestGiverSelected(const FString& Name)
{
	if (!ActiveContext.IsValid() || Name.IsEmpty()) return;
	const FString Lower = Name.ToLower();
	for (const auto& C : ActiveContext->Characters)
	{
		if (C.Name.ToString().ToLower().Contains(Lower) || Lower.Contains(C.Name.ToString().ToLower()))
		{
			StatusMessage = FString::Printf(TEXT("Matched character: %s"), *C.Name.ToString());
			return;
		}
	}
	StatusMessage = FString::Printf(TEXT("No character match for '%s'."), *Name);
}

// ── System Prompt ────────────────────────────────────────────────────────────

FString SQuestAIWidget::GetSystemPrompt()
{
	return TEXT(
		"You are a quest designer for a video game using the NarrativeBridge UE5 plugin.\n"
		"Generate quest assets in JSON format.\n\n"

		"QUEST STRUCTURE:\n"
		"- A quest has an ID, display name, description, quest giver, and ordered objectives.\n"
		"- Each objective has an ID, display name, description, optional flag, required count,\n"
		"  a condition (require expression), and on-complete actions.\n\n"

		"CONDITION SYNTAX (same as dialogue/barks):\n"
		"- QuestState_<QuestId>==<State> where State: None, Started, Completed, Failed, Abandoned\n"
		"- <BoolVar>==true, <IntVar>>5, <StringVar>==SomeValue\n"
		"- tag:Story.Act1.Done\n"
		"- Compound: cond1 && cond2, cond1 || cond2\n"
		"- Empty = always available\n\n"

		"ON-COMPLETE ACTIONS:\n"
		"- \"set\": \"VarName=Value\" — writes a variable\n"
		"- \"event\": \"EventName\" — broadcasts a narrative event\n"
		"- \"addtag\": \"TagName\" — adds a gameplay tag\n\n"

		"CRITICAL RULES:\n"
		"- Return ONLY valid JSON. No markdown, no backticks.\n"
		"- Use registered variables and quests from the prompt. Do NOT invent new ones.\n"
		"- Objectives should have logical progression — later objectives depend on earlier ones.\n"
		"- Use conditions to gate objectives (e.g. objective 2 requires objective 1's completion variable).\n"
		"- Include on-complete actions that set variables for downstream objectives.\n"
		"- questId should be PascalCase with no spaces.\n"
		"- The JSON MUST be complete and valid.\n\n"

		"OUTPUT FORMAT:\n"
		"{\n"
		"  \"questId\": \"FindRing\",\n"
		"  \"displayName\": \"The Lost Ring\",\n"
		"  \"description\": \"Help Stanton find his wedding ring.\",\n"
		"  \"questGiver\": \"Stanton\",\n"
		"  \"objectives\": [\n"
		"    {\n"
		"      \"id\": \"TalkToStanton\",\n"
		"      \"displayName\": \"Talk to Stanton\",\n"
		"      \"description\": \"Find out what happened.\",\n"
		"      \"optional\": false,\n"
		"      \"requiredCount\": 0,\n"
		"      \"condition\": \"\",\n"
		"      \"onComplete\": { \"set\": \"HasTalkedToStanton=true\" }\n"
		"    }\n"
		"  ]\n"
		"}\n"
	);
}

// ── Prompt ────────────────────────────────────────────────────────────────────

FString SQuestAIWidget::BuildPrompt() const
{
	FString Prompt;

	if (UNarrativeGameContext* Ctx = ActiveContext.Get())
	{
		const FString Summary = Ctx->ToPromptSummary();
		if (!Summary.IsEmpty())
			Prompt += FString::Printf(TEXT("GAME CONTEXT:\n%s\n---\n"), *Summary);
	}

	// Variables & quests from registries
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
				case ENB_VarType::Bool: TypeStr = TEXT("Bool"); break;
				case ENB_VarType::Int: TypeStr = TEXT("Int"); break;
				case ENB_VarType::Float: TypeStr = TEXT("Float"); break;
				case ENB_VarType::String: TypeStr = TEXT("String"); break;
				}
				VarLines.Add(FString::Printf(TEXT("  %s (%s) — %s"),
					*V.Name.ToString(), *TypeStr,
					V.Description.IsEmpty() ? TEXT("no description") : *V.Description));
			}
			for (const FNB_QuestEntry& Q : NVR->Quests)
				QuestLines.Add(FString::Printf(TEXT("  %s — %s"), *Q.QuestId.ToString(), *Q.DisplayName));
		}
	}

	if (VarLines.Num() > 0)
	{
		Prompt += TEXT("REGISTERED VARIABLES:\n");
		for (const FString& L : VarLines) Prompt += L + TEXT("\n");
		Prompt += TEXT("---\n");
	}
	if (QuestLines.Num() > 0)
	{
		Prompt += TEXT("REGISTERED QUESTS:\n");
		for (const FString& L : QuestLines) Prompt += L + TEXT("\n");
		Prompt += TEXT("---\n");
	}

	Prompt += FString::Printf(TEXT("QUEST GIVER: %s\n"), *QuestGiverName);
	Prompt += FString::Printf(TEXT("QUEST DESCRIPTION: %s\n"), *QuestDescription);
	Prompt += FString::Printf(TEXT("TONE: %s\n"), *Tone);
	Prompt += FString::Printf(TEXT("NUMBER OF OBJECTIVES: %d\n"), NumObjectives);
	if (!ExtraNotes.IsEmpty())
		Prompt += FString::Printf(TEXT("EXTRA NOTES: %s\n"), *ExtraNotes);

	return Prompt;
}

// ── HTTP ─────────────────────────────────────────────────────────────────────

FReply SQuestAIWidget::OnGenerate()
{
	if (QuestDescription.IsEmpty())
	{
		StatusMessage = TEXT("Please describe the quest.");
		return FReply::Handled();
	}

	bIsGenerating = true;
	bHasResult = false;
	StatusMessage = TEXT("Sending request...");
	LastGeneratedJSON.Empty();
	SendRequest(BuildPrompt(), GetSystemPrompt());
	return FReply::Handled();
}

void SQuestAIWidget::SendRequest(const FString& Prompt, const FString& SystemInstruction)
{
	const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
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
	Request->SetURL(Settings->AIWorkerURL);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("X-NarrativeBridge-Key"), Key);
	Request->SetContentAsString(Body);
	Request->OnProcessRequestComplete().BindSP(this, &SQuestAIWidget::OnRequestComplete);
	Request->ProcessRequest();
}

void SQuestAIWidget::OnRequestComplete(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess)
{
	bIsGenerating = false;

	if (!bSuccess || !Response.IsValid())
	{ StatusMessage = TEXT("Request failed."); return; }

	const int32 Code = Response->GetResponseCode();
	if (Code != 200)
	{
		const FString Body = Response->GetContentAsString().Left(300);
		StatusMessage = FString::Printf(TEXT("Server error (%d): %s"), Code, *Body);
		UE_LOG(LogTemp, Warning, TEXT("QuestAI: HTTP %d — %s"), Code, *Response->GetContentAsString());
		return;
	}

	TSharedPtr<FJsonObject> RespJson;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
	if (!FJsonSerializer::Deserialize(Reader, RespJson) || !RespJson.IsValid())
	{ StatusMessage = TEXT("Failed to parse response."); return; }

	FString GeneratedText;
	if (!RespJson->TryGetStringField(TEXT("text"), GeneratedText))
	{
		FString Err;
		if (RespJson->TryGetStringField(TEXT("error"), Err))
			StatusMessage = FString::Printf(TEXT("AI error: %s"), *Err);
		else
			StatusMessage = TEXT("Response missing 'text' field.");
		return;
	}

	// Strip markdown fences
	if (GeneratedText.StartsWith(TEXT("```")))
	{
		int32 NL = GeneratedText.Find(TEXT("\n"));
		if (NL != INDEX_NONE) GeneratedText = GeneratedText.Mid(NL + 1);
		if (GeneratedText.EndsWith(TEXT("```"))) GeneratedText = GeneratedText.LeftChop(3);
		GeneratedText.TrimStartAndEndInline();
	}

	// Repair truncated JSON
	int32 OB = 0, OBr = 0;
	for (const TCHAR C : GeneratedText)
	{
		if (C == '{') OB++; else if (C == '}') OB--;
		if (C == '[') OBr++; else if (C == ']') OBr--;
	}
	while (OBr > 0) { GeneratedText += TEXT("]"); OBr--; }
	while (OB > 0)  { GeneratedText += TEXT("}"); OB--; }

	LastGeneratedJSON = GeneratedText;

	TSharedPtr<FJsonObject> Test;
	TSharedRef<TJsonReader<>> TR = TJsonReaderFactory<>::Create(GeneratedText);
	if (FJsonSerializer::Deserialize(TR, Test) && Test.IsValid())
	{ bHasResult = true; StatusMessage = TEXT("Generated! Review and click Apply."); }
	else
	{ StatusMessage = TEXT("Generated JSON is invalid. Try again."); }
}

// ── Apply ────────────────────────────────────────────────────────────────────

FReply SQuestAIWidget::OnApplyToAsset()
{
	if (!bHasResult) return FReply::Handled();

	if (ParseGeneratedJSON(LastGeneratedJSON))
	{
		auto Ed = EditorPtr.Pin();
		if (Ed.IsValid())
		{
			Ed->GetQuest()->MarkPackageDirty();
			Ed->RefreshAllViews();
		}
		StatusMessage = TEXT("Applied to Quest successfully!");
	}
	else
		StatusMessage = TEXT("Failed to parse quest JSON.");

	return FReply::Handled();
}

bool SQuestAIWidget::ParseGeneratedJSON(const FString& JsonText)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed.IsValid()) return false;
	UQuestAsset* Q = Ed->GetQuest();
	if (!Q) return false;

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return false;

	FString Str;
	if (Root->TryGetStringField(TEXT("questId"), Str))
		Q->QuestId = FName(*Str);
	else
		UE_LOG(LogTemp, Warning, TEXT("[QuestAI] Missing 'questId' field — quest will use existing ID."));

	if (Root->TryGetStringField(TEXT("displayName"), Str))
		Q->DisplayName = FText::FromString(Str);
	else
		UE_LOG(LogTemp, Warning, TEXT("[QuestAI] Missing 'displayName' field — quest will use existing name."));

	if (Root->TryGetStringField(TEXT("description"), Str))
		Q->Description = FText::FromString(Str);
	else
		UE_LOG(LogTemp, Warning, TEXT("[QuestAI] Missing 'description' field."));

	if (Root->TryGetStringField(TEXT("questGiver"), Str))
		Q->QuestGiver = FName(*Str);

	const TArray<TSharedPtr<FJsonValue>>* ObjArray;
	if (!Root->TryGetArrayField(TEXT("objectives"), ObjArray))
	{
		UE_LOG(LogTemp, Warning, TEXT("[QuestAI] Missing 'objectives' array — cannot build quest."));
		return false;
	}

	Q->Objectives.Empty();
	for (const auto& ObjVal : *ObjArray)
	{
		const TSharedPtr<FJsonObject>* ObjObj;
		if (!ObjVal->TryGetObject(ObjObj)) continue;

		FNB_QuestObjective Obj;
		if ((*ObjObj)->TryGetStringField(TEXT("id"), Str)) Obj.Id = FName(*Str);
		if (Obj.Id.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("[QuestAI] Skipping objective with no 'id' field."));
			continue;
		}
		if ((*ObjObj)->TryGetStringField(TEXT("displayName"), Str)) Obj.DisplayName = FText::FromString(Str);
		if ((*ObjObj)->TryGetStringField(TEXT("description"), Str)) Obj.Description = FText::FromString(Str);
		(*ObjObj)->TryGetBoolField(TEXT("optional"), Obj.bOptional);

		double CountVal;
		if ((*ObjObj)->TryGetNumberField(TEXT("requiredCount"), CountVal))
			Obj.RequiredCount = static_cast<int32>(CountVal);

		FString Condition;
		if ((*ObjObj)->TryGetStringField(TEXT("condition"), Condition) && !Condition.IsEmpty())
			Obj.Conditions.Add(FName("require"), Condition);

		const TSharedPtr<FJsonObject>* OnCompleteObj;
		if ((*ObjObj)->TryGetObjectField(TEXT("onComplete"), OnCompleteObj))
		{
			for (const auto& Pair : (*OnCompleteObj)->Values)
			{
				FString Val;
				if (Pair.Value->TryGetString(Val))
					Obj.OnComplete.Add(FName(*Pair.Key), Val);
			}
		}

		Q->Objectives.Add(Obj);
	}

	UE_LOG(LogTemp, Log, TEXT("SQuestAIWidget: Parsed %d objectives."), Q->Objectives.Num());
	return Q->Objectives.Num() > 0;
}
