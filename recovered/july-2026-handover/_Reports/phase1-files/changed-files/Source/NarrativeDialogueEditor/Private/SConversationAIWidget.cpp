// Copyright Jacob Siler. All rights reserved.

#include "SConversationAIWidget.h"
#include "ConversationAssetEditor.h"
#include "NarrativeVariableRegistry.h"
#include "NarrativeBridgeSettings.h"
#include "ISettingsModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/MessageDialog.h"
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
	Prompt += TEXT("You are a dialogue writer for a role-playing video game. ");
	Prompt += TEXT("Generate conversation trees in JSON for the NarrativeBridge UE5 plugin.\n\n");

	Prompt += TEXT("HOW SMART START WORKS:\n");
	Prompt += TEXT("The engine evaluates every page's require tag against the current game state. ");
	Prompt += TEXT("The page with the most matching AND-terms wins. If NO page's require evaluates ");
	Prompt += TEXT("to true, the conversation CANNOT start. So:\n");
	Prompt += TEXT("- The FIRST page (startPageId) should have NO require tag or an always-true ");
	Prompt += TEXT("condition — it is the fallback that plays when nothing else matches.\n");
	Prompt += TEXT("- Additional entry pages with require tags handle specific states ");
	Prompt += TEXT("(e.g. quest started, item obtained). They must use variables and values ");
	Prompt += TEXT("that actually exist in the game state.\n");
	Prompt += TEXT("- Only use variables and quests from the REGISTERED VARIABLES / REGISTERED QUESTS ");
	Prompt += TEXT("lists in require and set tags. Do NOT invent variable or quest names.\n");
	Prompt += TEXT("- If no registered variables are provided, keep require tags simple or omit them.\n\n");

	Prompt += TEXT("CRITICAL RULES:\n");
	Prompt += TEXT("- Return ONLY valid JSON. No markdown, no backticks, no explanation.\n");
	Prompt += TEXT("- Every pageId must be unique PascalCase and descriptive — e.g. ");
	Prompt += TEXT("GreetingNoQuest, QuestAccepted, ReturnWithRing. Never use generic names like 'startPage'.\n");
	Prompt += TEXT("- Terminal pages have empty choices [].\n");
	Prompt += TEXT("- Every non-terminal choice must have a goto tag pointing to a valid pageId.\n");
	Prompt += TEXT("- Quest tags: QuestStart, QuestComplete, QuestFail, QuestAbandon.\n");
	Prompt += TEXT("- Variable writes: \"set\": \"VarName=value\" and \"setdefault\": \"VarName=value\" (single = for assignment).\n");
	Prompt += TEXT("- Conditions in \"require\" ALWAYS use == for comparison: \"VarName==true\", \"QuestState_X==Started\", \"Score>=10\".\n");
	Prompt += TEXT("- NEVER use single = inside a require expression. Single = is only for set/setdefault values.\n");
	Prompt += TEXT("- nativeClass must always be exactly the string \"None\". Never use UE class path strings.\n");
	Prompt += TEXT("- Lines: 1-2 sentences max. Natural in-character dialogue.\n");
	Prompt += TEXT("- Generate 4-6 pages maximum to stay within output limits.\n");
	Prompt += TEXT("- The JSON MUST be complete and valid. Stop adding pages before truncating.\n");
	Prompt += TEXT("- lines[] contains NPC dialogue — always real sentences, never empty, never placeholder text.\n");
	Prompt += TEXT("- speaker must be the NPC's actual name, never 'None' or blank.\n");
	Prompt += TEXT("- Use speaker names from the GAME CONTEXT characters list when available. ");
	Prompt += TEXT("If a new character is needed who is not in the context, use a clear proper name.\n");
	Prompt += TEXT("- Read the SITUATION and EXTRA NOTES carefully — they describe who does what. ");
	Prompt += TEXT("Do not reverse character roles or motivations.\n\n");

	Prompt += TEXT("OUTPUT FORMAT — every field is required, no placeholders:\n");
	Prompt += TEXT("{\n");
	Prompt += TEXT("  \"startPageId\": \"GreetingDefault\",\n");
	Prompt += TEXT("  \"pages\": [\n");
	Prompt += TEXT("    {\n");
	Prompt += TEXT("      \"pageId\": \"GreetingDefault\",\n");
	Prompt += TEXT("      \"lines\": [\n");
	Prompt += TEXT("        {\n");
	Prompt += TEXT("          \"speaker\": \"NPCName\",\n");
	Prompt += TEXT("          \"text\": \"What the NPC actually says. Never empty. Never a placeholder.\",\n");
	Prompt += TEXT("          \"tags\": {}\n");
	Prompt += TEXT("        }\n");
	Prompt += TEXT("      ],\n");
	Prompt += TEXT("      \"choices\": [\n");
	Prompt += TEXT("        {\n");
	Prompt += TEXT("          \"text\": \"What the player says in response.\",\n");
	Prompt += TEXT("          \"tags\": { \"goto\": \"TargetPageId\" }\n");
	Prompt += TEXT("        }\n");
	Prompt += TEXT("      ],\n");
	Prompt += TEXT("      \"tags\": {}\n");
	Prompt += TEXT("    }\n");
	Prompt += TEXT("  ],\n");
	Prompt += TEXT("  \"nativeClass\": \"None\"\n");
	Prompt += TEXT("}\n\n");
	Prompt += TEXT("CRITICAL DISTINCTION:\n");
	Prompt += TEXT("- lines[] = what the NPC says. Must contain real dialogue. speaker = the NPC's name. NEVER use 'None' or '(Empty page)'.\n");
	Prompt += TEXT("- choices[] = what the player can say in response. No speaker field.\n");
	Prompt += TEXT("- Every page MUST have at least one line with real NPC dialogue.\n");
	Prompt += TEXT("- The speaker field must be the actual character name, never 'None'.\n");
	return Prompt;
}

// ============================================================================
// Settings Accessors
// ============================================================================
const TCHAR* SConversationAIWidget::GetWorkerUrl()
{
	const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
	static FString CachedUrl;
	CachedUrl = Settings->AIWorkerURL;
	return *CachedUrl;
}

FString SConversationAIWidget::GetPluginKey()
{
	// Keys live in per-user editor settings, not DefaultGame.ini -- see
	// UNarrativeBridgeUserSettings.
	return UNarrativeBridgeUserSettings::GetEffectiveWorkerKey();
}

// ============================================================================
// Fix common Gemini mistake: single = in require expressions
// ============================================================================
FString SConversationAIWidget::FixRequireOperators(const FString& JsonText)
{
	FString Result = JsonText;
	int32 SearchFrom = 0;

	while (true)
	{
		int32 RequireIdx = Result.Find(
			TEXT("\"require\""), ESearchCase::IgnoreCase,
			ESearchDir::FromStart, SearchFrom);
		if (RequireIdx == INDEX_NONE) break;

		int32 ColonIdx = Result.Find(
			TEXT(":"), ESearchCase::IgnoreCase,
			ESearchDir::FromStart, RequireIdx + 9);
		if (ColonIdx == INDEX_NONE) break;

		int32 ValStart = Result.Find(
			TEXT("\""), ESearchCase::IgnoreCase,
			ESearchDir::FromStart, ColonIdx + 1);
		if (ValStart == INDEX_NONE) break;
		ValStart++;

		int32 ValEnd = Result.Find(
			TEXT("\""), ESearchCase::IgnoreCase,
			ESearchDir::FromStart, ValStart);
		if (ValEnd == INDEX_NONE) break;

		FString RequireVal = Result.Mid(ValStart, ValEnd - ValStart);

		// Protect existing multi-char operators with placeholders
		FString Fixed = RequireVal;
		Fixed.ReplaceInline(TEXT("=="), TEXT("\x01\x01"));
		Fixed.ReplaceInline(TEXT("!="), TEXT("\x01\x02"));
		Fixed.ReplaceInline(TEXT(">="), TEXT("\x01\x03"));
		Fixed.ReplaceInline(TEXT("<="), TEXT("\x01\x04"));

		// Fix lone = to ==
		Fixed.ReplaceInline(TEXT("="), TEXT("=="));

		// Restore multi-char operators
		Fixed.ReplaceInline(TEXT("\x01\x01"), TEXT("=="));
		Fixed.ReplaceInline(TEXT("\x01\x02"), TEXT("!="));
		Fixed.ReplaceInline(TEXT("\x01\x03"), TEXT(">="));
		Fixed.ReplaceInline(TEXT("\x01\x04"), TEXT("<="));

		if (Fixed != RequireVal)
		{
			Result = Result.Left(ValStart) + Fixed + Result.Mid(ValEnd);
			UE_LOG(LogTemp, Log,
				TEXT("[NarrativeBridge] Fixed require operator: '%s' -> '%s'"),
				*RequireVal, *Fixed);
		}

		SearchFrom = RequireIdx + 9;
	}

	return Result;
}

// ============================================================================
// Auto-fill from Game Context
// ============================================================================
void SConversationAIWidget::OnNPCSelected(const FString& SelectedName)
{
	if (SelectedName.IsEmpty()) return;

	// Search all loaded contexts for a matching character
	UNarrativeGameContext* Ctx = ActiveContext.Get();
	if (!Ctx) Ctx = FindBestContext();
	if (!Ctx) return;

	const FNB_CharacterEntry* Found = Ctx->FindCharacter(FName(*SelectedName));
	if (!Found)
	{
		// Search all context assets
		for (UNarrativeGameContext* C : ContextAssets)
		{
			if (!C) continue;
			Found = C->FindCharacter(FName(*SelectedName));
			if (Found) break;
		}
	}

	if (!Found) return;

	// Auto-fill empty fields only — don't overwrite user's custom entries
	if (NPCPersonality.IsEmpty() && !Found->Personality.IsEmpty())
		NPCPersonality = Found->Personality;

	// Build a situation hint from role + relationships if situation is empty
	if (Situation.IsEmpty())
	{
		FString AutoSituation;
		if (!Found->Role.IsEmpty())
			AutoSituation += FString::Printf(TEXT("%s is a %s. "), *SelectedName, *Found->Role);
		if (!Found->Relationships.IsEmpty())
			AutoSituation += Found->Relationships;
		if (!AutoSituation.IsEmpty())
			Situation = AutoSituation;
	}

	// If personality was filled and we have speaking style, append it
	if (!Found->SpeakingStyle.IsEmpty() && !NPCPersonality.Contains(Found->SpeakingStyle))
	{
		if (!NPCPersonality.IsEmpty())
			NPCPersonality += TEXT(". ");
		NPCPersonality += FString::Printf(TEXT("Speaks: %s"), *Found->SpeakingStyle);
	}

	SaveFormState();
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

	// NPC name options — from all Game Context characters + Variable Registry speakers
	NPCNameOptions.Empty();
	NPCNameOptions.Add(MakeShared<FString>(TEXT("(type custom name)")));
	{
		// From Game Contexts
		for (UNarrativeGameContext* CtxAsset : ContextAssets)
		{
			if (!CtxAsset) continue;
			for (const FNB_CharacterEntry& C : CtxAsset->Characters)
			{
				if (C.IsValid())
				{
					const FString Name = C.Name.ToString();
					if (!NPCNameOptions.ContainsByPredicate(
						[&](const TSharedPtr<FString>& S) { return S.IsValid() && *S == Name; }))
						NPCNameOptions.Add(MakeShared<FString>(Name));
				}
			}
		}
	}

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
				.InitiallySelectedItem(ContextOptions.Num() > 0 ? ContextOptions[0] : nullptr)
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
					if (ContextAssets.IsValidIndex(Idx) && ContextAssets[Idx] != nullptr)
						ActiveContext = ContextAssets[Idx];
					else
						ActiveContext = nullptr;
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
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&NPCNameOptions)
					.InitiallySelectedItem(NPCNameOptions.Num() > 0 ? NPCNameOptions[0] : nullptr)
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> S) -> TSharedRef<SWidget>
					{
						return SNew(STextBlock)
							.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
							.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
					})
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Val, ESelectInfo::Type)
					{
						if (Val && *Val != "(type custom name)")
						{
							NPCName = *Val;
							OnNPCSelected(NPCName);
							SaveFormState();
						}
					})
					[
						SNew(STextBlock)
						.Text_Lambda([this]() -> FText
						{
							return FText::FromString(NPCName.IsEmpty() ? TEXT("Select or type NPC...") : NPCName);
						})
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(4.f, 0.f, 0.f, 0.f)
				[
					SNew(SEditableTextBox)
					.Text_Lambda([this]() { return FText::FromString(NPCName); })
					.HintText(FText::FromString("or type a custom name..."))
					.OnTextCommitted_Lambda([this](const FText& T, ETextCommit::Type)
					{
						NPCName = T.ToString();
						OnNPCSelected(NPCName);
						SaveFormState();
					})
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Personality",
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SEditableTextBox)
					.Text_Lambda([this]() { return FText::FromString(NPCPersonality); })
					.HintText(FText::FromString(
						"e.g. Gruff but kind, proud of his craft, distrusts strangers"))
					.OnTextChanged_Lambda([this](const FText& T)
					{ NPCPersonality = T.ToString(); SaveFormState(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
				[
					SNew(SButton)
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(FText::FromString("Update this character's personality in the Game Context asset"))
					.Visibility_Lambda([this]() -> EVisibility
					{
						if (NPCName.IsEmpty() || NPCPersonality.IsEmpty()) return EVisibility::Collapsed;
						UNarrativeGameContext* Ctx = ActiveContext.Get();
						if (!Ctx) return EVisibility::Collapsed;
						const FNB_CharacterEntry* C = Ctx->FindCharacter(FName(*NPCName));
						if (!C) return EVisibility::Collapsed;
						if (C->Personality == NPCPersonality) return EVisibility::Collapsed;
						return EVisibility::Visible;
					})
					.OnClicked_Lambda([this]() -> FReply
					{
						UNarrativeGameContext* Ctx = ActiveContext.Get();
						if (!Ctx) return FReply::Handled();
						FNB_CharacterEntry* C = Ctx->Characters.FindByPredicate(
							[&](const FNB_CharacterEntry& E) { return E.Name == FName(*NPCName); });
						if (C)
						{
							C->Personality = NPCPersonality;
							Ctx->MarkPackageDirty();
						}
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text_Lambda([this]() -> FText
						{
							return FText::FromString(FString::Printf(
								TEXT("Save personality to %s's context entry"),
								*NPCName));
						})
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						.ColorAndOpacity(FSlateColor(FLinearColor(0.4f, 0.7f, 0.9f)))
					]
				]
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

		// "Add to Context" button — visible when NPC not yet in any context
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f, 8.f, 4.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ToolTipText(FText::FromString(
				"Add this NPC as a new character in the active Game Context asset, "
				"using the Personality and Situation you've entered here."))
			.Visibility_Lambda([this]() -> EVisibility
			{
				if (NPCName.IsEmpty()) return EVisibility::Collapsed;
				UNarrativeGameContext* Ctx = ActiveContext.Get();
				if (!Ctx) return EVisibility::Collapsed;
				if (Ctx->FindCharacter(FName(*NPCName))) return EVisibility::Collapsed;
				return EVisibility::Visible;
			})
			.OnClicked_Lambda([this]() -> FReply
			{
				UNarrativeGameContext* Ctx = ActiveContext.Get();
				if (!Ctx) return FReply::Handled();

				FNB_CharacterEntry NewChar;
				NewChar.Name = FName(*NPCName);
				NewChar.Personality = NPCPersonality;
				if (!Situation.IsEmpty())
					NewChar.Role = Situation.Left(120); // Use situation as a rough role
				Ctx->Characters.Add(NewChar);
				Ctx->MarkPackageDirty();

				// Refresh NPC options to include the new character
				NPCNameOptions.Add(MakeShared<FString>(NPCName));

				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text_Lambda([this]() -> FText
				{
					return FText::FromString(FString::Printf(
						TEXT("+ Add \"%s\" as a new character in Game Context"),
						*NPCName));
				})
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.3f, 0.8f, 0.4f)))
			]
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Quest (optional)",
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&QuestOptions)
				.InitiallySelectedItem(QuestOptions.Num() > 0 ? QuestOptions[0] : nullptr)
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
					SaveFormState();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([this]() -> FText
					{
						return FText::FromString(QuestId.IsEmpty() ? TEXT("(none)") : QuestId);
					})
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			)
		]

		+ SVerticalBox::Slot().AutoHeight()
		[
			FieldRow("Tone",
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&ToneOptions)
				.InitiallySelectedItem(ToneOptions.Num() > 0 ? ToneOptions[0] : nullptr)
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
		]

		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 2.f)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.HAlign(HAlign_Center)
			.ToolTipText(FText::FromString("Open AI generation settings (worker URL, API key, temperature)"))
			.OnClicked_Lambda([]() -> FReply
			{
				if (ISettingsModule* S = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
					S->ShowViewer("Project", "Plugins", "NarrativeBridge");
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString("AI Settings..."))
				.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
			]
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
// Form State Persistence — keyed per conversation asset
// ============================================================================
FString SConversationAIWidget::GetAssetConfigSection() const
{
	auto Ed = EditorPtr.Pin();
	if (Ed)
	{
		if (UConversationAsset* Conv = Ed->GetConversation())
			return FString::Printf(TEXT("NarrativeBridge.AIWidget.%s"), *Conv->GetName());
	}
	return TEXT("NarrativeBridge.AIWidget._default");
}

void SConversationAIWidget::SaveFormState() const
{
	const FString Section = GetAssetConfigSection();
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
	const FString Section = GetAssetConfigSection();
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

	// Inject NVR data so the AI knows what variables and quests already exist
	{
		FAssetRegistryModule& AR =
			FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		FARFilter Filter;
		Filter.ClassPaths.Add(
			UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
		Filter.bRecursivePaths = true;
		Filter.PackagePaths.Add("/Game");
		TArray<FAssetData> RegAssets;
		AR.Get().GetAssets(Filter, RegAssets);

		TArray<FString> VarLines, QuestLines;
		for (const FAssetData& A : RegAssets)
		{
			if (UNarrativeVariableRegistry* R =
				Cast<UNarrativeVariableRegistry>(A.GetAsset()))
			{
				for (const FNB_VariableEntry& V : R->Variables)
				{
					if (!V.IsValid()) continue;
					const TCHAR* TypeStr =
						V.Type == ENB_VarType::Bool ? TEXT("Bool") :
						V.Type == ENB_VarType::Int ? TEXT("Int") :
						V.Type == ENB_VarType::Float ? TEXT("Float") : TEXT("String");
					FString Line = FString::Printf(TEXT("  %s (%s)"),
						*V.Name.ToString(), TypeStr);
					if (V.bHasDefault)
						Line += FString::Printf(TEXT(" default=%s"), *V.DefaultValue);
					if (!V.Description.IsEmpty())
						Line += FString::Printf(TEXT(" — %s"),
							*V.Description.Left(80));
					VarLines.Add(Line);
				}
				for (const FNB_QuestEntry& Q : R->Quests)
				{
					if (!Q.IsValid()) continue;
					FString Line = FString::Printf(TEXT("  %s"),
						*Q.QuestId.ToString());
					if (!Q.DisplayName.IsEmpty())
						Line += FString::Printf(TEXT(" — \"%s\""),
							*Q.DisplayName);
					if (!Q.Description.IsEmpty())
						Line += FString::Printf(TEXT(": %s"),
							*Q.Description.Left(80));
					QuestLines.Add(Line);
				}
			}
		}

		if (VarLines.Num() > 0)
		{
			Prompt += TEXT("REGISTERED VARIABLES (use these in require/set tags — do NOT invent new ones unless necessary):\n");
			for (const FString& L : VarLines)
				Prompt += L + TEXT("\n");
			Prompt += TEXT("\n");
		}

		if (QuestLines.Num() > 0)
		{
			Prompt += TEXT("REGISTERED QUESTS (use QuestState_<QuestId> in require tags, use QuestStart/QuestComplete tags with these IDs):\n");
			for (const FString& L : QuestLines)
				Prompt += L + TEXT("\n");
			Prompt += TEXT("\n");
		}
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

	const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();

	TSharedPtr<FJsonObject> Config = MakeShared<FJsonObject>();
	Config->SetNumberField("temperature", Settings->AITemperature);
	Config->SetNumberField("maxOutputTokens", Settings->AIMaxOutputTokens);
	Root->SetObjectField("config", Config);

	FString BodyStr;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyStr);
	FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request =
		FHttpModule::Get().CreateRequest();
	Request->SetURL(GetWorkerUrl());
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("X-NarrativeBridge-Key"), GetPluginKey());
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
		const int32 Code = Response->GetResponseCode();
		if (Code == 429)
			StatusMessage = TEXT("Rate limit reached (120 requests/hour). Please wait a few minutes and try again.");
		else if (Code >= 500)
			StatusMessage = FString::Printf(TEXT("AI service error (%d). The server may be overloaded — try again shortly."), Code);
		else
			StatusMessage = FString::Printf(TEXT("Request failed (%d). Check your API key in Project Settings > Plugins > Narrative Bridge."), Code);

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

	// Fix common Gemini mistake: single = in require expressions
	GeneratedText = FixRequireOperators(GeneratedText);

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
	UConversationAsset* Conv = Ed->GetConversation();
	if (!Conv) return FReply::Handled();

	if (!ParseGeneratedJSON(LastGeneratedJSON))
	{
		StatusMessage = TEXT("Failed to apply — JSON could not be parsed into pages.");
		if (StatusText.IsValid())
			StatusText->SetText(FText::FromString(StatusMessage));
		return FReply::Handled();
	}

	// Rebuild graph, refresh Craft tab, mark dirty
	Ed->RefreshAllViews();

	UE_LOG(LogTemp, Log, TEXT("[NarrativeBridge AI] Applied %d pages to %s"),
		Conv->Pages.Num(), *Conv->GetName());

	// Check for unregistered variables/quests and offer to add them
	ValidateAgainstNVR();

	StatusMessage = TEXT("Applied to asset — graph and Craft tab updated. Ctrl+S to save.");
	if (StatusText.IsValid())
		StatusText->SetText(FText::FromString(StatusMessage));

	return FReply::Handled();
}

bool SConversationAIWidget::ParseGeneratedJSON(const FString& JsonText)
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return false;
	UConversationAsset* Conv = Ed->GetConversation();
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

// ============================================================================
// NVR Validation — scan for unregistered variables and quests after Apply
// ============================================================================
void SConversationAIWidget::ValidateAgainstNVR()
{
	auto Ed = EditorPtr.Pin();
	if (!Ed) return;
	UConversationAsset* Conv = Ed->GetConversation();
	if (!Conv) return;

	// Gather all NVR data
	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(
		UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");
	TArray<FAssetData> RegAssets;
	AR.Get().GetAssets(Filter, RegAssets);

	TArray<UNarrativeVariableRegistry*> AllRegistries;
	TSet<FString> RegisteredVars;
	TSet<FString> RegisteredQuests;
	for (const FAssetData& A : RegAssets)
	{
		if (UNarrativeVariableRegistry* R =
			Cast<UNarrativeVariableRegistry>(A.GetAsset()))
		{
			AllRegistries.Add(R);
			for (const FNB_VariableEntry& V : R->Variables)
				if (V.IsValid()) RegisteredVars.Add(V.Name.ToString());
			for (const FNB_QuestEntry& Q : R->Quests)
				if (Q.IsValid()) RegisteredQuests.Add(Q.QuestId.ToString());
		}
	}

	// Scan all tags in the conversation for variable/quest references
	TSet<FString> UsedVars;
	TSet<FString> UsedQuests;

	auto ScanTags = [&](const TMap<FName, FString>& Tags)
	{
		for (const auto& KVP : Tags)
		{
			const FString Key = KVP.Key.ToString();
			const FString& Val = KVP.Value;

			if (Key == TEXT("require"))
			{
				// Parse condition expressions for variable names and QuestState_ refs
				// Split on && and ||, then parse each term
				FString Expr = Val;
				Expr.ReplaceInline(TEXT("&&"), TEXT("|"));
				Expr.ReplaceInline(TEXT("||"), TEXT("|"));
				TArray<FString> Parts;
				Expr.ParseIntoArray(Parts, TEXT("|"));
				for (FString Part : Parts)
				{
					Part.TrimStartAndEndInline();
					if (Part.StartsWith(TEXT("tag:"))) continue;
					// Extract variable name (before ==, !=, >=, <=, >, <)
					FString VarName;
					for (const FString& Op : { FString("=="), FString("!="),
						FString(">="), FString("<="), FString(">"), FString("<") })
					{
						int32 Idx;
						if (Part.FindChar(Op[0], Idx))
						{
							VarName = Part.Left(Idx).TrimStartAndEnd();
							break;
						}
					}
					if (VarName.IsEmpty()) continue;
					if (VarName.StartsWith(TEXT("QuestState_")))
					{
						FString QId = VarName.Mid(11); // after "QuestState_"
						UsedQuests.Add(QId);
					}
					else
					{
						UsedVars.Add(VarName);
					}
				}
			}
			else if (Key == TEXT("set") || Key == TEXT("setdefault"))
			{
				// Format: VarName=Value
				FString VarName;
				FString Unused;
				if (Val.Split(TEXT("="), &VarName, &Unused))
				{
					VarName.TrimStartAndEndInline();
					if (VarName.StartsWith(TEXT("QuestState_")))
						UsedQuests.Add(VarName.Mid(11));
					else
						UsedVars.Add(VarName);
				}
			}
			else if (Key == TEXT("QuestStart") || Key == TEXT("QuestComplete")
				|| Key == TEXT("QuestFail") || Key == TEXT("QuestAbandon"))
			{
				UsedQuests.Add(Val);
			}
		}
	};

	for (const FNB_DialoguePage& Page : Conv->Pages)
	{
		ScanTags(Page.Tags);
		for (const FNB_DialogueLine& Line : Page.Lines)
			ScanTags(Line.Tags);
		for (const FNB_DialogueChoice& Choice : Page.Choices)
			ScanTags(Choice.Tags);
	}

	// Find unregistered entries
	TArray<FString> UnregVars, UnregQuests;
	for (const FString& V : UsedVars)
		if (!RegisteredVars.Contains(V))
			UnregVars.Add(V);
	for (const FString& Q : UsedQuests)
		if (!RegisteredQuests.Contains(Q))
			UnregQuests.Add(Q);

	if (UnregVars.Num() == 0 && UnregQuests.Num() == 0)
		return; // All clean

	// Build fuzzy match suggestions
	auto FuzzyMatch = [](const FString& Name, const TSet<FString>& Pool)
		-> FString
	{
		FString Best;
		int32 BestScore = 0;
		const FString Lower = Name.ToLower();
		for (const FString& Candidate : Pool)
		{
			const FString CandLower = Candidate.ToLower();
			// Simple substring / prefix scoring
			int32 Score = 0;
			if (CandLower == Lower) Score = 100;
			else if (CandLower.Contains(Lower) || Lower.Contains(CandLower))
				Score = 60;
			else
			{
				// Count common characters
				for (int32 i = 0; i < Lower.Len() && i < CandLower.Len(); i++)
					if (Lower[i] == CandLower[i]) Score += 3;
			}
			if (Score > BestScore) { BestScore = Score; Best = Candidate; }
		}
		return BestScore >= 10 ? Best : FString();
	};

	// Build message
	FString Msg = TEXT("The generated dialogue references items not found in any Variable Registry:\n\n");

	if (UnregVars.Num() > 0)
	{
		Msg += TEXT("VARIABLES:\n");
		for (const FString& V : UnregVars)
		{
			Msg += FString::Printf(TEXT("  • %s"), *V);
			FString Match = FuzzyMatch(V, RegisteredVars);
			if (!Match.IsEmpty())
				Msg += FString::Printf(TEXT("  (did you mean: %s?)"), *Match);
			Msg += TEXT("\n");
		}
		Msg += TEXT("\n");
	}

	if (UnregQuests.Num() > 0)
	{
		Msg += TEXT("QUESTS:\n");
		for (const FString& Q : UnregQuests)
		{
			Msg += FString::Printf(TEXT("  • %s"), *Q);
			FString Match = FuzzyMatch(Q, RegisteredQuests);
			if (!Match.IsEmpty())
				Msg += FString::Printf(TEXT("  (did you mean: %s?)"), *Match);
			Msg += TEXT("\n");
		}
		Msg += TEXT("\n");
	}

	Msg += TEXT("Would you like to add these to the first available Variable Registry?");

	const EAppReturnType::Type Result = FMessageDialog::Open(
		EAppMsgType::YesNo, FText::FromString(Msg));

	if (Result != EAppReturnType::Yes)
		return;

	// Find target registry — prefer global, then first available
	UNarrativeVariableRegistry* Target = nullptr;
	for (UNarrativeVariableRegistry* R : AllRegistries)
	{
		if (R->bIsGlobal) { Target = R; break; }
	}
	if (!Target && AllRegistries.Num() > 0)
		Target = AllRegistries[0];

	if (!Target)
	{
		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString(TEXT("No Variable Registry found in the project. "
				"Create one first, then re-apply.")));
		return;
	}

	int32 AddedVars = 0, AddedQuests = 0;

	for (const FString& V : UnregVars)
	{
		FNB_VariableEntry Entry;
		Entry.Name = FName(*V);
		// Infer type from common patterns
		if (V.StartsWith(TEXT("Has")) || V.StartsWith(TEXT("Is"))
			|| V.StartsWith(TEXT("Did")) || V.StartsWith(TEXT("Can")))
		{
			Entry.Type = ENB_VarType::Bool;
			Entry.bHasDefault = true;
			Entry.DefaultValue = TEXT("false");
		}
		else if (V.EndsWith(TEXT("Count")) || V.EndsWith(TEXT("Score"))
			|| V.EndsWith(TEXT("Level")))
		{
			Entry.Type = ENB_VarType::Int;
			Entry.bHasDefault = true;
			Entry.DefaultValue = TEXT("0");
		}
		else
		{
			Entry.Type = ENB_VarType::String;
		}
		Entry.Description = TEXT("Auto-added from AI dialogue generation");
		Target->Variables.Add(Entry);
		AddedVars++;
	}

	for (const FString& Q : UnregQuests)
	{
		FNB_QuestEntry Entry;
		Entry.QuestId = FName(*Q);
		Entry.DisplayName = Q;
		Entry.Description = TEXT("Auto-added from AI dialogue generation");
		Target->Quests.Add(Entry);
		AddedQuests++;
	}

	Target->MarkPackageDirty();

	FMessageDialog::Open(EAppMsgType::Ok,
		FText::FromString(FString::Printf(
			TEXT("Added to '%s':\n+%d variable(s), +%d quest(s)\n\nSave the registry with Ctrl+S."),
			*Target->RegistryName, AddedVars, AddedQuests)));
}
