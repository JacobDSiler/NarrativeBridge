// Copyright Jacob Siler. All rights reserved.

#include "NarrativeRegistryEditorWidget.h"
#include "NarrativeRegistryEditor.h"
#include "Widgets/Input/SComboButton.h"
#include "Engine/Texture2D.h"
#include "PropertyCustomizationHelpers.h"   // SObjectPropertyEntryBox
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SExpandableArea.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/MessageDialog.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "NarrativeTTSManager.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"

#define NB_LABEL(Txt) SNew(STextBlock).Text(FText::FromString(Txt)) \
	.Font(FAppStyle::Get().GetFontStyle("SmallFont"))

#define NB_HEADER(Txt) SNew(STextBlock).Text(FText::FromString(Txt)) \
	.Font(FAppStyle::Get().GetFontStyle("DetailsView.CategoryFontStyle"))

// Find the matching TSharedPtr in an options array by string value
static TSharedPtr<FString> FindOption(const TArray<TSharedPtr<FString>>& Options, const FString& Value)
{
	for (const auto& Opt : Options)
		if (Opt.IsValid() && *Opt == Value)
			return Opt;
	return Options.Num() > 0 ? Options[0] : nullptr;
}

// ============================================================================
// Voice ID suggestions per provider
// ============================================================================
void SNarrativeRegistryEditorWidget::RebuildVoiceIdOptions(ENB_TTSProvider Provider)
{
	VoiceIdOptions.Empty();

	// First entry is always "Custom..." to indicate the user can type their own
	VoiceIdOptions.Add(MakeShared<FString>(TEXT("(type custom ID)")));

	switch (Provider)
	{
	case ENB_TTSProvider::GoogleTTS:
	{
		// ── Neural2 (Free Tier - 1M chars/month) ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Neural2 Male (1M chars/mo) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-A  |  Neutral, clear - narrators")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-D  |  Deep, authoritative - guards, kings")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-I  |  Warm, mid-range - generic NPCs")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-J  |  Warm, conversational - companions")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-GB-Neural2-B  |  British, refined - scholars")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-GB-Neural2-D  |  British, deeper - villains, lords")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-AU-Neural2-B  |  Australian, casual - travellers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-AU-Neural2-D  |  Australian, deeper - soldiers")));

		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Neural2 Female (1M chars/mo) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-C  |  Warm, friendly - quest givers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-E  |  Soft, calm - healers, mystics")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-F  |  Clear, bright - messengers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-G  |  Warm, approachable - innkeepers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Neural2-H  |  Clear, confident - leaders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-GB-Neural2-A  |  British, elegant - royalty")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-GB-Neural2-C  |  British, warm - mentors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-AU-Neural2-A  |  Australian, bright - explorers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-AU-Neural2-C  |  Australian, warm - townsfolk")));

		// ── Studio (Paid) ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- PAID: Studio ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Studio-M   |  $$ Male, rich, polished - leads")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Studio-Q   |  $$ Male, casual, youthful - rogues")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Studio-O   |  $$ Female, expressive - leaders")));

		// ── Chirp 3 HD (Paid - Premium) ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- PAID: Chirp 3 HD (Premium) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Puck    |  $$ Male, playful - tricksters")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Charon  |  $$ Male, deep, serious - commanders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Fenrir  |  $$ Male, rough, intense - warriors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Orus    |  $$ Male, measured, warm - elders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Aoede   |  $$ Female, musical - bards")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Kore    |  $$ Female, ethereal - mystics")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Leda    |  $$ Female, warm, natural - companions")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Chirp3-HD-Zephyr  |  $$ Female, clear, bright - scouts")));

		// ── Journey (Paid - Narration) ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- PAID: Journey (Narration) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Journey-D  |  $$ Male, measured - narration")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Journey-F  |  $$ Female, warm - narration")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("en-US-Journey-O  |  $$ Female, expressive - narration")));
		break;
	}

	case ENB_TTSProvider::OpenAITTS:
	{
		// All OpenAI TTS voices are paid (API usage)
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- OpenAI TTS (All API-priced) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("alloy    |  Neutral, balanced - narrators, default")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ash      |  Warm, conversational - companions")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ballad   |  Soft, gentle - healers, mystics")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("coral    |  Clear, bright - messengers, scouts")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("echo     |  Deep, resonant - guards, mentors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("fable    |  Expressive, storytelling - bards")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("nova     |  Energetic, warm - quest givers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("onyx     |  Deep, authoritative - kings, villains")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("sage     |  Calm, thoughtful - scholars, elders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("shimmer  |  Light, friendly - innkeepers, villagers")));
		break;
	}

	case ENB_TTSProvider::ElevenLabs:
	{
		// ── FREE: Default Voices (recommended, newest generation) ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Default Male Voices ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("CwhRBWXzGAHq8TQ4Fs17  |  Roger - confident, commanding - kings, leaders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("nPczCjzI2devNBz1zQrb  |  Brian - deep, resonant - narrators, elders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("cjVigY5qzO86Huf0OWal  |  Eric - friendly, conversational - innkeepers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("iP95p4xoKVk53GoZ742B  |  Chris - casual, natural - companions")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("bIHbv24MWmeRgasZH58o  |  Will - friendly, warm - merchants, allies")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("JBFqnCBsd6RMkjVDRZzb  |  George - British, warm - scholars, mentors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("onwK4e9ZLuTAKqWW03F9  |  Daniel - British, deep - commanders, villains")));

		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Default Female Voices ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("9BWtsMINqrJLrRacOk9x  |  Aria - expressive, mid-range - quest givers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("EXAVITQu4vr4xnSDxMaL  |  Sarah - soft, expressive - healers, mystics")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("FGY2WhTYpPnrIDTdsKH5  |  Laura - upbeat, lively - scouts, messengers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("cgSgspJ2msm6clMkdvAO  |  Jessica - expressive, warm - companions")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("Xb7hH8MSUJpSbSDYk0k2  |  Alice - British, confident - royalty, leaders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("XrExE9yKIg1WjnnlVkGX  |  Matilda - warm, gentle - townsfolk, mentors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("pFZP5JQG7iQjIQuC4Bku  |  Lily - British, warm - narration, bards")));

		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Default Non-binary ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("SAz9YHcvj6GT2YYXdXww  |  River - confident, clear - scouts, travellers")));

		// ── FREE: Legacy Premade Male ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Premade Male (legacy) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("pNInz6obpgDQGcFmaJgB  |  Adam - deep, confident - guards, warriors")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ErXwobaYiN019PkySvjV  |  Antoni - calm, well-rounded - NPCs")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("VR6AewLTigWG4xSOukaG  |  Arnold - crisp, authoritative - commanders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("N2lVS1w4EtoT3dr4eOWO  |  Callum - hoarse, intense - rogues")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("IKne3meq5aSn9XLyUdCD  |  Charlie - Australian, casual - travellers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("2EiwWnXFnvU5JabPnv8n  |  Clyde - deep, war veteran - soldiers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("CYw3kZ02Hs0563khs1Fj  |  Dave - British-Essex, casual - rogues")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("g5CIjZEefAph4nQFvHAz  |  Ethan - whisper, breathy - assassins, ASMR")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("D38z5RcWu1voky8WS1ja  |  Fin - Irish, old - sailors, dwarves")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("zcAOhNBS3c14rBihAFp1  |  Giovanni - Italian accent - foreigners")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("SOYHLrjzK2X1ezoPC6cr  |  Harry - anxious, young - cowards, jesters")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ZQe5CZNOzWyzPSCn5a3c  |  James - Australian, old, calm - sages")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("bVMeCyTHy58xNoL34h3p  |  Jeremy - Irish, excited - bards, rogues")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("Zlb1dXrM653N07WRdFW3  |  Joseph - British - reporters, towncriers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("TxGEqnHWrfWFTfGW9XjX  |  Josh - deep, young - heroes, knights")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("t0jbNlBVZ17f02VDIeMI  |  Jessie - old, raspy - veterans, elders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("TX3LPaxmHKxFdv7VOQHJ  |  Liam - neutral, young - narrators")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("Yko7PKHZNXotIFUBG7I9  |  Matthew - British, calm - scholars")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("flq6f7yk4E4fJM5XTYuZ  |  Michael - old, orotund - wizards, kings")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ODq5zmih8GrVes37Dizd  |  Patrick - shouty, intense - drill sergeants")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("wViXBPUzp2ZZixB1xQuM  |  Ryan - mid-range, soldier - guards")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("yoZ06aMxZJJ28mfd3POQ  |  Sam - raspy, dynamic - rogues")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("GBv7mTt0atIp3Br8iCZE  |  Thomas - calm, measured - monks, priests")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("pqHfZKP75CvOlQylNhV4  |  Bill - old, trustworthy - elders, narrators")));

		// ── FREE: Legacy Premade Female ──
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- FREE: Premade Female (legacy) ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("21m00Tcm4TlvDq8ikWAM  |  Rachel - calm, clear - narrators")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("AZnzlk1XvdvUeBnXmlld  |  Domi - strong, confident - warriors, leaders")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("ThT5KcBeYPX3keUQqHPh  |  Dorothy - British, pleasant - children, fairies")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("MF3mGyEYCl7XYWbV9V6O  |  Elli - young, emotional - apprentices")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("LcfcDJNUP1GQjkzn1xUU  |  Emily - calm, soothing - healers, meditation")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("jsCqWAovK2LkecY7zXl4  |  Freya - overhyped, energetic - excitable NPCs")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("jBpfuIE2acCO8z3wKNLl  |  Gigi - childlike, cute - young characters")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("z9fAnlkpzviPz146aGWa  |  Glinda - witchy, mystical - sorceresses")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("oWAxZDx7w5VEj9dCyTzz  |  Grace - southern, gentle - innkeepers")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("zrHiDhphv9ZnVXBqCLjz  |  Mimi - Swedish, childish - sprites, pixies")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("piTKgcLEGmPE4e6mEKli  |  Nicole - whisper, soft - assassins, spies")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("pMsXgVXv3BLzUgSXRplE  |  Serena - pleasant, mid-range - merchants")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("XB0fDUnXU5powFXDhCwa  |  Charlotte - Swedish accent, seductive - femme fatales")));

		VoiceIdOptions.Add(MakeShared<FString>(TEXT("--- Tip ---")));
		VoiceIdOptions.Add(MakeShared<FString>(TEXT("(All above voices are FREE tier. Paste any custom ID below.)")));
		break;
	}

	default:
		break;
	}
}

// ============================================================================
// Construct
// ============================================================================
void SNarrativeRegistryEditorWidget::Construct(const FArguments& InArgs)
{
	EditorPtr = InArgs._Editor;
	Mode      = InArgs._Mode;

	// Init persistent option arrays for combo boxes (must outlive rebuilds)
	if (VarTypeOptions.Num() == 0)
	{
		VarTypeOptions.Add(MakeShared<FString>("Bool"));
		VarTypeOptions.Add(MakeShared<FString>("Int"));
		VarTypeOptions.Add(MakeShared<FString>("Float"));
		VarTypeOptions.Add(MakeShared<FString>("String"));
	}
	if (TTSProviderOptions.Num() == 0)
	{
		TTSProviderOptions.Add(MakeShared<FString>("None"));
		TTSProviderOptions.Add(MakeShared<FString>("Google Cloud TTS"));
		TTSProviderOptions.Add(MakeShared<FString>("OpenAI TTS"));
		TTSProviderOptions.Add(MakeShared<FString>("ElevenLabs"));
	}

	ChildSlot
	[
		SNew(SVerticalBox)

		// ── Toolbar ──────────────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.f)
		[
			BuildToolbar()
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[ SNew(SSeparator) ]

		// ── Scrollable content ────────────────────────────────────────────────
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(ContentBox, SVerticalBox)
			]
		]
	];

	Rebuild();
}

// ============================================================================
// Toolbar
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildToolbar()
{
	const FString AddLabel = (Mode == ENarrativeRegistryMode::Variables)
		? "+ Add Variable"
		: (Mode == ENarrativeRegistryMode::Quests ? "+ Add Quest" : "+ Add Speaker");

	return SNew(SHorizontalBox)

		// Search
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SEditableTextBox)
			.HintText(FText::FromString("Search..."))
			.OnTextChanged_Lambda([this](const FText& T)
			{
				SearchText = T.ToString();
				Rebuild();
			})
		]

		// Add button
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SButton)
			.Text(FText::FromString(AddLabel))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.ForegroundColor(FSlateColor::UseForeground())
			.OnClicked_Lambda([this]() -> FReply
			{
				if (Mode == ENarrativeRegistryMode::Variables) return OnAddVariable();
				if (Mode == ENarrativeRegistryMode::Quests) return OnAddQuest();
				return OnAddSpeaker();
			})
		]

		// Import All from Context (Speakers tab only)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(8.f, 0.f, 0.f, 0.f)
		[
			SNew(SButton)
			.Text(FText::FromString("Import All from Context"))
			.ToolTipText(FText::FromString(
				"Import all characters from Game Context assets as speakers.\n"
				"Existing speakers are updated with new info, duplicates are skipped."))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Default")
			.ForegroundColor(FSlateColor::UseForeground())
			.Visibility(Mode == ENarrativeRegistryMode::Speakers
				? EVisibility::Visible : EVisibility::Collapsed)
			.OnClicked_Lambda([this]() -> FReply
			{
				return OnImportAllFromContext();
			})
		]

		// Record All Audio (Speakers tab only)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(8.f, 0.f, 0.f, 0.f)
		[
			SNew(SButton)
			.Text(FText::FromString("Record All Audio"))
			.ToolTipText(FText::FromString(
				"Generate TTS audio for ALL conversation and bark set assets in the project.\n"
				"Uses each speaker's TTS provider and voice ID configured above.\n"
				"Existing audio files are replaced — use this after changing voices or providers.\n"
				"Press Ctrl+Shift+S after completion to save everything."))
			.ButtonStyle(FAppStyle::Get(), "FlatButton.Success")
			.ForegroundColor(FSlateColor::UseForeground())
			.Visibility(Mode == ENarrativeRegistryMode::Speakers
				? EVisibility::Visible : EVisibility::Collapsed)
			.OnClicked_Lambda([this]() -> FReply
			{
				FNarrativeTTSManager::GenerateAudioForAllAssets(
					[](int32 TotalGenerated)
					{
						FString Msg = TotalGenerated > 0
							? FString::Printf(TEXT("Record All complete: %d line(s) generated. Press Ctrl+Shift+S to save all."), TotalGenerated)
							: TEXT("Record All: 0 lines generated. Check Output Log for details.");
						FNotificationInfo Info(FText::FromString(Msg));
						Info.ExpireDuration = TotalGenerated > 0 ? 8.f : 10.f;
						Info.bFireAndForget = true;
						FSlateNotificationManager::Get().AddNotification(Info);
					});
				return FReply::Handled();
			})
		];
}

// ============================================================================
// Rebuild — clears and re-populates ContentBox
// ============================================================================
void SNarrativeRegistryEditorWidget::Rebuild()
{
	if (!ContentBox.IsValid()) return;
	ContentBox->ClearChildren();

	auto Editor = EditorPtr.Pin();
	if (!Editor) return;

	if (Mode == ENarrativeRegistryMode::Variables)
		ContentBox->AddSlot().AutoHeight()[ BuildVariablesContent() ];
	else if (Mode == ENarrativeRegistryMode::Quests)
		ContentBox->AddSlot().AutoHeight()[ BuildQuestsContent() ];
	else
		ContentBox->AddSlot().AutoHeight()[ BuildSpeakersContent() ];
}

// ============================================================================
// Variables content
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildVariablesContent()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Column headers
	VBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Name") ]
		+ SHorizontalBox::Slot().FillWidth(0.10f)[ NB_HEADER("Type") ]
		+ SHorizontalBox::Slot().FillWidth(0.08f)[ NB_HEADER("Default") ]
		+ SHorizontalBox::Slot().FillWidth(0.14f)[ NB_HEADER("Value") ]
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Category") ]
		+ SHorizontalBox::Slot().FillWidth(0.25f)[ NB_HEADER("Description") ]
		+ SHorizontalBox::Slot().AutoWidth()      [ NB_HEADER("") ]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	// Group by category
	TMap<FString, TArray<int32>> ByCategory;
	for (int32 i = 0; i < Reg->Variables.Num(); i++)
	{
		const FNB_VariableEntry& E = Reg->Variables[i];
		if (!SearchText.IsEmpty() &&
			!E.Name.ToString().Contains(SearchText, ESearchCase::IgnoreCase) &&
			!E.Description.Contains(SearchText, ESearchCase::IgnoreCase))
			continue;

		const FString Cat = E.Category.IsEmpty() ? TEXT("Uncategorized") : E.Category;
		ByCategory.FindOrAdd(Cat).Add(i);
	}

	// Sort: Uncategorized last
	TArray<FString> Cats;
	ByCategory.GetKeys(Cats);
	Cats.Sort([](const FString& A, const FString& B)
	{
		if (A == "Uncategorized") return false;
		if (B == "Uncategorized") return true;
		return A < B;
	});

	for (const FString& Cat : Cats)
	{
		VBox->AddSlot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
		[
			BuildCategorySection(Cat, ByCategory[Cat])
		];
	}

	// Empty state
	if (Reg->Variables.Num() == 0)
	{
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No variables yet. Click '+ Add Variable' to register your first variable."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
		];
	}

	return VBox;
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildCategorySection(
	const FString& Category, const TArray<int32>& Indices)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;

	// Default expanded
	if (!CategoryExpanded.Contains(Category))
		CategoryExpanded.Add(Category, true);

	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Idx : Indices)
		Rows->AddSlot().AutoHeight()[ BuildVariableRow(Idx) ];

	// Add to category button
	Rows->AddSlot().AutoHeight().Padding(4.f, 2.f)
	[
		SNew(SButton)
		.Text(FText::FromString(FString::Printf(TEXT("+ Add to '%s'"), *Category)))
		.ButtonStyle(FAppStyle::Get(), "SimpleButton")
		.ForegroundColor(FSlateColor(FLinearColor(0.4f, 0.8f, 0.4f)))
		.OnClicked_Lambda([this, Category]() { return OnAddVariableToCategory(Category); })
	];

	return SNew(SExpandableArea)
		.AreaTitle(FText::FromString(
			FString::Printf(TEXT("%s  (%d)"), *Category, Indices.Num())))
		.InitiallyCollapsed(!CategoryExpanded[Category])
		.OnAreaExpansionChanged_Lambda([this, Category](bool bExpanded)
		{
			CategoryExpanded[Category] = bExpanded;
		})
		.BodyContent()[ Rows ];
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildVariableRow(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Variables.IsValidIndex(Index)) return SNullWidget::NullWidget;

	const bool bDuplicate = HasDuplicateName(Index);
	const FLinearColor RowTint = bDuplicate
		? FLinearColor(1.f, 0.3f, 0.3f, 0.15f)
		: FLinearColor(1.f, 1.f, 1.f, 0.f);

	// Type options — use persistent member array to avoid dangling OptionsSource

	auto GetTypeStr = [](ENB_VarType T) -> FString {
		switch(T) {
			case ENB_VarType::Bool:   return "Bool";
			case ENB_VarType::Int:    return "Int";
			case ENB_VarType::Float:  return "Float";
			case ENB_VarType::String: return "String";
		}
		return "Bool";
	};
	auto StrToType = [](const FString& S) -> ENB_VarType {
		if (S == "Int")    return ENB_VarType::Int;
		if (S == "Float")  return ENB_VarType::Float;
		if (S == "String") return ENB_VarType::String;
		return ENB_VarType::Bool;
	};

	FNB_VariableEntry& Entry = Reg->Variables[Index];

	return SNew(SBorder)
		.BorderBackgroundColor(RowTint)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)

			// Name
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Entry.Name))
				.HintText(FText::FromString("VarName"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Name = FName(*T.ToString());
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Type
			+ SHorizontalBox::Slot().FillWidth(0.10f).Padding(2.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&VarTypeOptions)
				.InitiallySelectedItem(FindOption(VarTypeOptions, GetTypeStr(Entry.Type)))
				.OnSelectionChanged_Lambda([this, Index, StrToType](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed || !Val) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						ENB_VarType NewType = StrToType(*Val);
						R->Variables[Index].Type = NewType;
						R->Variables[Index].DefaultValue =
							GetDefaultForType(NewType);
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(GetTypeStr(Entry.Type)))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]

			// Has Default checkbox
			+ SHorizontalBox::Slot().FillWidth(0.08f).Padding(2.f, 0.f)
			.VAlign(VAlign_Center).HAlign(HAlign_Center)
			[
				SNew(SCheckBox)
				.IsChecked(Entry.bHasDefault
					? ECheckBoxState::Checked
					: ECheckBoxState::Unchecked)
				.ToolTipText(FText::FromString(
					"Seed this variable with its default value at game start"))
				.OnCheckStateChanged_Lambda([this, Index](ECheckBoxState State)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].bHasDefault =
							(State == ECheckBoxState::Checked);
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Default value
			+ SHorizontalBox::Slot().FillWidth(0.14f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.DefaultValue))
				.HintText(FText::FromString(
					Entry.Type == ENB_VarType::Bool ? "true/false" : "0"))
				.IsEnabled(Entry.bHasDefault)
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].DefaultValue = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Category
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Category))
				.HintText(FText::FromString("Category (optional)"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Category = T.ToString();
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Description
			+ SHorizontalBox::Slot().FillWidth(0.25f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Description))
				.HintText(FText::FromString("What this variable tracks..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Variables.IsValidIndex(Index))
					{
						R->Variables[Index].Description = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Delete
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Delete this variable"))
				.OnClicked_Lambda([this, Index]() { return OnDeleteVariable(Index); })
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
					.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.4f)))
				]
			]
		];
}

// ============================================================================
// Quests content
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildQuestsContent()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Column headers
	VBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.18f)[ NB_HEADER("Quest ID") ]
		+ SHorizontalBox::Slot().FillWidth(0.22f)[ NB_HEADER("Display Name") ]
		+ SHorizontalBox::Slot().FillWidth(0.35f)[ NB_HEADER("Description") ]
		+ SHorizontalBox::Slot().FillWidth(0.20f)[ NB_HEADER("Category") ]
		+ SHorizontalBox::Slot().AutoWidth()      [ NB_HEADER("") ]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Reg->Quests.Num(); i++)
	{
		const FNB_QuestEntry& E = Reg->Quests[i];
		if (!SearchText.IsEmpty() &&
			!E.QuestId.ToString().Contains(SearchText, ESearchCase::IgnoreCase) &&
			!E.DisplayName.Contains(SearchText, ESearchCase::IgnoreCase))
			continue;

		VBox->AddSlot().AutoHeight()[ BuildQuestRow(i) ];
	}

	if (Reg->Quests.Num() == 0)
	{
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No quests yet. Click '+ Add Quest' to register your first quest."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
		];
	}

	return VBox;
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildQuestRow(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Quests.IsValidIndex(Index)) return SNullWidget::NullWidget;

	FNB_QuestEntry& Entry = Reg->Quests[Index];

	return SNew(SBorder)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)

			// Quest ID
			+ SHorizontalBox::Slot().FillWidth(0.18f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Entry.QuestId))
				.HintText(FText::FromString("QuestId"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].QuestId = FName(*T.ToString());
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
			]

			// Display Name
			+ SHorizontalBox::Slot().FillWidth(0.22f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.DisplayName))
				.HintText(FText::FromString("Find the Villager's Ring"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].DisplayName = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Description
			+ SHorizontalBox::Slot().FillWidth(0.35f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Description))
				.HintText(FText::FromString("What the player needs to do..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].Description = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Category
			+ SHorizontalBox::Slot().FillWidth(0.20f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Category))
				.HintText(FText::FromString("Act 1, Side Quest..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Quests.IsValidIndex(Index))
					{
						R->Quests[Index].Category = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// Delete
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Delete this quest"))
				.OnClicked_Lambda([this, Index]() { return OnDeleteQuest(Index); })
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
					.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.4f)))
				]
			]
		];
}

// ============================================================================
// Actions
// ============================================================================
FReply SNarrativeRegistryEditorWidget::OnAddVariable()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_VariableEntry New;
	New.Name = FName("NewVariable");
	New.Type = ENB_VarType::Bool;
	New.DefaultValue = TEXT("false");
	Reg->Variables.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnAddVariableToCategory(FString Category)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_VariableEntry New;
	New.Name     = FName("NewVariable");
	New.Type     = ENB_VarType::Bool;
	New.Category = Category == "Uncategorized" ? TEXT("") : Category;
	New.DefaultValue = TEXT("false");
	Reg->Variables.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnDeleteVariable(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (Reg && Reg->Variables.IsValidIndex(Index))
	{
		Reg->Variables.RemoveAt(Index);
		Editor->OnRegistryModified();
		Rebuild();
	}
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnAddQuest()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_QuestEntry New;
	New.QuestId     = FName("NewQuest");
	New.DisplayName = TEXT("New Quest");
	Reg->Quests.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnDeleteQuest(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (Reg && Reg->Quests.IsValidIndex(Index))
	{
		Reg->Quests.RemoveAt(Index);
		Editor->OnRegistryModified();
		Rebuild();
	}
	return FReply::Handled();
}

// ============================================================================
// Speakers content
// ============================================================================
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildSpeakersContent()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return SNullWidget::NullWidget;

	// Load context characters for auto-suggest
	RefreshContextCharacters();

	TSharedRef<SVerticalBox> VBox = SNew(SVerticalBox);

	// Info banner when context characters are available
	if (ContextCharacterOptions.Num() > 1) // >1 because first is "(custom)"
	{
		VBox->AddSlot().AutoHeight().Padding(8.f, 4.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(
				TEXT("Found %d characters from Game Context. Select a name to auto-fill details."),
				ContextCharacterOptions.Num() - 1)))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.4f, 0.7f, 0.4f)))
			.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
		];
	}

	// Column headers
	VBox->AddSlot().AutoHeight().Padding(4.f, 8.f, 4.f, 2.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.10f)[ NB_HEADER("Name") ]
		+ SHorizontalBox::Slot().FillWidth(0.42f)[ NB_HEADER("Description") ]
		+ SHorizontalBox::Slot().FillWidth(0.12f)[ NB_HEADER("TTS Provider") ]
		+ SHorizontalBox::Slot().FillWidth(0.18f)[ NB_HEADER("Voice ID") ]
		+ SHorizontalBox::Slot().FillWidth(0.06f)[ NB_HEADER("Lang") ]
		+ SHorizontalBox::Slot().AutoWidth()      [ NB_HEADER("") ]
	];

	VBox->AddSlot().AutoHeight()[ SNew(SSeparator) ];

	for (int32 i = 0; i < Reg->Speakers.Num(); i++)
	{
		const FNB_SpeakerEntry& E = Reg->Speakers[i];
		if (!SearchText.IsEmpty() &&
			!E.Name.ToString().Contains(SearchText, ESearchCase::IgnoreCase) &&
			!E.Description.Contains(SearchText, ESearchCase::IgnoreCase))
			continue;

		VBox->AddSlot().AutoHeight()[ BuildSpeakerRow(i) ];
	}

	if (Reg->Speakers.Num() == 0)
	{
		VBox->AddSlot().AutoHeight().Padding(16.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(
				"No speakers yet. Click '+ Add Speaker' to register your first speaker.\n"
				"Speakers need a TTS provider and voice ID to generate voice audio.\n"
				"Tip: Character names from your Game Context will appear as suggestions."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)))
		];
	}

	return VBox;
}

/**
 * Extract a language code from a Google TTS Voice ID.
 * e.g. "en-US-Neural2-D" → "en-US", "en-AU-Neural2-B" → "en-AU",
 *      "de-DE-Wavenet-A" → "de-DE", "ja-JP-Standard-A" → "ja-JP"
 * Returns empty string if the pattern doesn't match.
 */
static FString ExtractLanguageFromVoiceId(const FString& VoiceId)
{
	// Google voice IDs follow the pattern: ll-CC-ModelType-Variant
	// where ll = language (2 chars), CC = country (2 chars)
	// e.g. en-US-Neural2-D, en-GB-Wavenet-A, de-DE-Standard-B
	TArray<FString> Parts;
	VoiceId.ParseIntoArray(Parts, TEXT("-"));
	if (Parts.Num() >= 2 && Parts[0].Len() == 2 && Parts[1].Len() == 2)
	{
		return Parts[0] + TEXT("-") + Parts[1]; // e.g. "en-US"
	}
	return FString();
}

TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildSpeakerRow(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return SNullWidget::NullWidget;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Speakers.IsValidIndex(Index)) return SNullWidget::NullWidget;

	FNB_SpeakerEntry& Entry = Reg->Speakers[Index];

	auto GetProviderStr = [](ENB_TTSProvider P) -> FString {
		switch (P) {
			case ENB_TTSProvider::GoogleTTS:   return "Google Cloud TTS";
			case ENB_TTSProvider::OpenAITTS:   return "OpenAI TTS";
			case ENB_TTSProvider::ElevenLabs:  return "ElevenLabs";
			default:                           return "None";
		}
	};
	auto StrToProvider = [](const FString& S) -> ENB_TTSProvider {
		if (S == "Google Cloud TTS") return ENB_TTSProvider::GoogleTTS;
		if (S == "OpenAI TTS")       return ENB_TTSProvider::OpenAITTS;
		if (S == "ElevenLabs")       return ENB_TTSProvider::ElevenLabs;
		return ENB_TTSProvider::None;
	};

	const bool bShowLang = (Entry.TTSProvider == ENB_TTSProvider::GoogleTTS);

	auto GetVoiceHint = [](ENB_TTSProvider P) -> FString {
		switch (P) {
			case ENB_TTSProvider::GoogleTTS:   return "en-US-Neural2-D";
			case ENB_TTSProvider::OpenAITTS:   return "onyx, nova, shimmer...";
			case ENB_TTSProvider::ElevenLabs:  return "Voice ID from account";
			default:                           return "Select a TTS provider first";
		}
	};

	return SNew(SBorder)
		.Padding(FMargin(4.f, 2.f))
		[
			SNew(SHorizontalBox)

			// Name (editable text + dropdown for context character suggestions)
			+ SHorizontalBox::Slot().FillWidth(0.10f).Padding(2.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromName(Entry.Name))
					.HintText(FText::FromString("Name"))
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UNarrativeVariableRegistry* R = Ed->GetRegistry();
						if (R && R->Speakers.IsValidIndex(Index))
						{
							R->Speakers[Index].Name = FName(*T.ToString());
							Ed->OnRegistryModified();
							Rebuild();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&ContextCharacterOptions)
					.InitiallySelectedItem(ContextCharacterOptions.Num() > 0 ? ContextCharacterOptions[0] : nullptr)
					.OnSelectionChanged_Lambda([this, Index](
						TSharedPtr<FString> Val, ESelectInfo::Type)
					{
						if (!Val) return;
						if (*Val == TEXT("(pick from context)")) return;
						OnSpeakerNameSelected(Index, *Val);
					})
					.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
					{
						return SNew(STextBlock)
							.Text(FText::FromString(S.IsValid() ? *S : TEXT("")))
							.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
					})
					.ToolTipText(FText::FromString(
						"Pick a character from your Game Context"))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("\u25BE")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					]
				]
			]

			// Description
			+ SHorizontalBox::Slot().FillWidth(0.42f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.Description))
				.HintText(FText::FromString("Role, notes for writers..."))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Speakers.IsValidIndex(Index))
					{
						R->Speakers[Index].Description = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// TTS Provider
			+ SHorizontalBox::Slot().FillWidth(0.12f).Padding(2.f, 0.f)
			[
				SNew(SComboBox<TSharedPtr<FString>>)
				.OptionsSource(&TTSProviderOptions)
				.InitiallySelectedItem(FindOption(TTSProviderOptions, GetProviderStr(Entry.TTSProvider)))
				.OnSelectionChanged_Lambda([this, Index, StrToProvider](
					TSharedPtr<FString> Val, ESelectInfo::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed || !Val) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Speakers.IsValidIndex(Index))
					{
						R->Speakers[Index].TTSProvider = StrToProvider(*Val);
						Ed->OnRegistryModified();
						Rebuild();
					}
				})
				.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
				{
					return SNew(STextBlock)
						.Text(FText::FromString(*S))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"));
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(GetProviderStr(Entry.TTSProvider)))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
				]
			]

			// Voice ID — text box + suggestion dropdown
			+ SHorizontalBox::Slot().FillWidth(0.18f).Padding(2.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Text(FText::FromString(Entry.VoiceId))
					.HintText(FText::FromString(GetVoiceHint(Entry.TTSProvider)))
					.IsEnabled(Entry.TTSProvider != ENB_TTSProvider::None)
					.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return;
						UNarrativeVariableRegistry* R = Ed->GetRegistry();
						if (R && R->Speakers.IsValidIndex(Index))
						{
							R->Speakers[Index].VoiceId = T.ToString();
							// Auto-detect language from voice ID (e.g. "en-US-Neural2-D" → "en-US")
							if (R->Speakers[Index].TTSProvider == ENB_TTSProvider::GoogleTTS)
							{
								FString Lang = ExtractLanguageFromVoiceId(T.ToString());
								if (!Lang.IsEmpty())
									R->Speakers[Index].LanguageCode = Lang;
							}
							Ed->OnRegistryModified();
						}
					})
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SComboBox<TSharedPtr<FString>>)
						.OptionsSource(&VoiceIdOptions)
						.IsEnabled(Entry.TTSProvider != ENB_TTSProvider::None)
						.ToolTipText(FText::FromString("Pick a suggested voice for this provider"))
						.OnComboBoxOpening_Lambda([this, Index]()
						{
							auto Ed = EditorPtr.Pin();
							if (!Ed) return;
							UNarrativeVariableRegistry* R = Ed->GetRegistry();
							if (R && R->Speakers.IsValidIndex(Index))
								RebuildVoiceIdOptions(R->Speakers[Index].TTSProvider);
						})
						.OnSelectionChanged_Lambda([this, Index](
							TSharedPtr<FString> Val, ESelectInfo::Type)
						{
							if (!Val) return;
							FString Sel = *Val;

							// Skip separator/header lines and the placeholder
							if (Sel.StartsWith(TEXT("---")) ||
								Sel.StartsWith(TEXT("(")) ||
								Sel.IsEmpty())
								return;

							// Extract the description portion (after " | ")
							FString VoiceId;
							FString Description;
							if (Sel.Split(TEXT("  |"), &VoiceId, &Description))
							{
								VoiceId = VoiceId.TrimStartAndEnd();
								Description = Description.TrimStartAndEnd();
							}
							else
							{
								VoiceId = Sel.TrimStartAndEnd();
							}

							// Check if this is a paid voice (marked with $$)
							const bool bIsPaid = Description.Contains(TEXT("$$"));
							if (bIsPaid)
							{
								// Strip the $$ marker for display
								FString CleanDesc = Description.Replace(TEXT("$$ "), TEXT(""));

								FText DialogTitle = FText::FromString(TEXT("Paid Voice Selected"));
								EAppReturnType::Type Answer = FMessageDialog::Open(
									EAppMsgType::YesNo,
									FText::FromString(FString::Printf(
										TEXT("'%s' is a PAID voice tier.\n\n"
											 "%s\n\n"
											 "This voice will incur charges on your TTS provider account "
											 "each time audio is generated.\n\n"
											 "Free alternatives are available in the Neural2 section "
											 "(Google) or check your provider's free tier.\n\n"
											 "Use this paid voice?"),
										*VoiceId, *CleanDesc)),
									&DialogTitle);

								if (Answer != EAppReturnType::Yes)
									return;
							}

							auto Ed = EditorPtr.Pin();
							if (!Ed) return;
							UNarrativeVariableRegistry* R = Ed->GetRegistry();
							if (R && R->Speakers.IsValidIndex(Index))
							{
								R->Speakers[Index].VoiceId = VoiceId;
								// Auto-detect language from selected voice ID
								if (R->Speakers[Index].TTSProvider == ENB_TTSProvider::GoogleTTS)
								{
									FString Lang = ExtractLanguageFromVoiceId(VoiceId);
									if (!Lang.IsEmpty())
										R->Speakers[Index].LanguageCode = Lang;
								}
								Ed->OnRegistryModified();
								Rebuild();
							}
						})
						.OnGenerateWidget_Lambda([](TSharedPtr<FString> S)
						{
							const bool bIsHeader = S.IsValid() &&
								(S->StartsWith(TEXT("---")) || S->StartsWith(TEXT("(")));
							const bool bIsPaid = S.IsValid() && S->Contains(TEXT("$$"));
							const bool bIsFreeHeader = bIsHeader && S.IsValid() && S->Contains(TEXT("FREE"));
							const bool bIsPaidHeader = bIsHeader && S.IsValid() &&
								(S->Contains(TEXT("PAID")) || S->Contains(TEXT("API-priced")));

							// Display text: strip $$ marker for clean presentation
							FString Display = S.IsValid() ? *S : TEXT("");
							Display = Display.Replace(TEXT("$$ "), TEXT(""));

							FSlateColor Color = FSlateColor::UseForeground();
							if (bIsFreeHeader)
								Color = FSlateColor(FLinearColor(0.3f, 0.8f, 0.3f));  // Green
							else if (bIsPaidHeader)
								Color = FSlateColor(FLinearColor(1.0f, 0.7f, 0.2f));  // Amber
							else if (bIsHeader)
								Color = FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f));
							else if (bIsPaid)
								Color = FSlateColor(FLinearColor(0.9f, 0.75f, 0.4f)); // Soft gold

							return SNew(STextBlock)
								.Text(FText::FromString(Display))
								.Font(bIsHeader
									? FCoreStyle::GetDefaultFontStyle("Bold", 8)
									: FAppStyle::Get().GetFontStyle("SmallFont"))
								.ColorAndOpacity(Color);
						})
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("\u25BE")))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						.ToolTipText(FText::FromString("Voice suggestions"))
					]
				]
			]

			// Language Code (only relevant for Google TTS — auto-filled from Voice ID)
			+ SHorizontalBox::Slot().FillWidth(0.06f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromString(Entry.LanguageCode))
				.HintText(FText::FromString("en-US"))
				.IsEnabled(bShowLang)
				.ToolTipText(FText::FromString("Language code for Google Cloud TTS (e.g. en-US, en-GB)"))
				.OnTextCommitted_Lambda([this, Index](const FText& T, ETextCommit::Type)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Speakers.IsValidIndex(Index))
					{
						R->Speakers[Index].LanguageCode = T.ToString();
						Ed->OnRegistryModified();
					}
				})
			]

			// ---- Portrait ----------------------------------------------------
			// Shown in the dialogue box for this speaker's lines. Soft reference, so
			// picking one here does not pull the texture into memory until a line
			// actually needs it.
			+ SHorizontalBox::Slot().FillWidth(0.14f).Padding(2.f, 0.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UTexture2D::StaticClass())
				.DisplayThumbnail(false)
				.ObjectPath_Lambda([this, Index]() -> FString
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return FString();
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (!R || !R->Speakers.IsValidIndex(Index)) return FString();
					return R->Speakers[Index].DefaultPortrait.ToSoftObjectPath().ToString();
				})
				.OnObjectChanged_Lambda([this, Index](const FAssetData& AssetData)
				{
					auto Ed = EditorPtr.Pin();
					if (!Ed) return;
					UNarrativeVariableRegistry* R = Ed->GetRegistry();
					if (R && R->Speakers.IsValidIndex(Index))
					{
						R->Speakers[Index].DefaultPortrait =
							TSoftObjectPtr<UTexture2D>(AssetData.ToSoftObjectPath());
						Ed->OnRegistryModified();
					}
				})
				.ToolTipText(FText::FromString(
					"Default portrait for this speaker. Leave empty for a speaker with "
					"no portrait -- the dialogue box simply renders without one."))
			]

			// ---- Expressions -------------------------------------------------
			// Named portrait variants a dialogue line can select. Behind a popup
			// because most speakers have none and the row has no room for a list.
			+ SHorizontalBox::Slot().AutoWidth().Padding(2.f, 0.f)
			[
				SNew(SComboButton)
				.ToolTipText(FText::FromString(
					"Named expression portraits (Angry, Happy, Hurt...). A dialogue "
					"line picks one by name; anything unrecognised falls back to the "
					"default portrait."))
				.ButtonContent()
				[
					SNew(STextBlock)
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					.Text_Lambda([this, Index]()
					{
						auto Ed = EditorPtr.Pin();
						if (!Ed) return FText::FromString(TEXT("Faces"));
						UNarrativeVariableRegistry* R = Ed->GetRegistry();
						if (!R || !R->Speakers.IsValidIndex(Index))
							return FText::FromString(TEXT("Faces"));
						const int32 Count = R->Speakers[Index].Expressions.Num();
						return FText::FromString(Count > 0
							? FString::Printf(TEXT("Faces (%d)"), Count)
							: FString(TEXT("Faces")));
					})
				]
				.OnGetMenuContent_Lambda([this, Index]()
				{
					return BuildExpressionMenu(Index);
				})
			]

			// Delete
			+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ToolTipText(FText::FromString("Delete this speaker"))
				.OnClicked_Lambda([this, Index]() { return OnDeleteSpeaker(Index); })
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("Icons.Delete"))
					.ColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.4f, 0.4f)))
				]
			]
		];
}

// ---------------------------------------------------------------------------
// Expression portrait editor
//
// Lives in a popup rather than the speaker row: most speakers have no
// expressions at all, and a variable-length list does not fit a fixed-height row.
// Rebuilt on each open so it always reflects the current map.
// ---------------------------------------------------------------------------
TSharedRef<SWidget> SNarrativeRegistryEditorWidget::BuildExpressionMenu(int32 SpeakerIndex)
{
	auto Ed = EditorPtr.Pin();
	UNarrativeVariableRegistry* Reg = Ed ? Ed->GetRegistry() : nullptr;
	if (!Reg || !Reg->Speakers.IsValidIndex(SpeakerIndex))
	{
		return SNullWidget::NullWidget;
	}

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);

	Box->AddSlot().AutoHeight().Padding(6.f, 6.f, 6.f, 2.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Expression portraits")))
		.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
	];

	Box->AddSlot().AutoHeight().Padding(6.f, 0.f, 6.f, 6.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("Set a line's Expression field to one of these names.")))
		.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
		.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		.AutoWrapText(true)
	];

	// Snapshot the keys: the row callbacks mutate the map, and iterating it live
	// while a callback erases from it is not safe.
	TArray<FName> Keys;
	Reg->Speakers[SpeakerIndex].Expressions.GetKeys(Keys);
	Keys.Sort(FNameLexicalLess());

	for (const FName& Key : Keys)
	{
		Box->AddSlot().AutoHeight().Padding(6.f, 2.f)
		[
			SNew(SHorizontalBox)

			// Expression name. Blank it to remove the entry.
			+ SHorizontalBox::Slot().FillWidth(0.35f).Padding(2.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text(FText::FromName(Key))
				.ToolTipText(FText::FromString("Expression name. Clear it to remove this entry."))
				.OnTextCommitted_Lambda([this, SpeakerIndex, Key](const FText& T, ETextCommit::Type)
				{
					const FName NewKey = FName(*T.ToString().TrimStartAndEnd());
					if (NewKey == Key) return;

					auto E = EditorPtr.Pin();
					if (!E) return;
					UNarrativeVariableRegistry* R = E->GetRegistry();
					if (!R || !R->Speakers.IsValidIndex(SpeakerIndex)) return;

					TMap<FName, TSoftObjectPtr<UTexture2D>>& Map = R->Speakers[SpeakerIndex].Expressions;
					const TSoftObjectPtr<UTexture2D>* Existing = Map.Find(Key);
					if (!Existing) return;

					if (NewKey.IsNone())
					{
						Map.Remove(Key);
					}
					else if (Map.Contains(NewKey))
					{
						// Keys are unique in a TMap, so renaming onto an existing one
						// would silently destroy that entry.
						FMessageDialog::Open(EAppMsgType::Ok,
							FText::FromString(FString::Printf(
								TEXT("Narrative Bridge - Duplicate Expression\n\n")
								TEXT("This speaker already has an expression called '%s'."),
								*NewKey.ToString())));
						return;
					}
					else
					{
						const TSoftObjectPtr<UTexture2D> Value = *Existing;
						Map.Remove(Key);
						Map.Add(NewKey, Value);
					}

					E->OnRegistryModified();
					Rebuild();
				})
			]

			// Portrait for this expression.
			+ SHorizontalBox::Slot().FillWidth(0.65f).Padding(2.f, 0.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UTexture2D::StaticClass())
				.DisplayThumbnail(false)
				.ObjectPath_Lambda([this, SpeakerIndex, Key]() -> FString
				{
					auto E = EditorPtr.Pin();
					if (!E) return FString();
					UNarrativeVariableRegistry* R = E->GetRegistry();
					if (!R || !R->Speakers.IsValidIndex(SpeakerIndex)) return FString();
					if (const TSoftObjectPtr<UTexture2D>* Found =
						R->Speakers[SpeakerIndex].Expressions.Find(Key))
					{
						return Found->ToSoftObjectPath().ToString();
					}
					return FString();
				})
				.OnObjectChanged_Lambda([this, SpeakerIndex, Key](const FAssetData& AssetData)
				{
					auto E = EditorPtr.Pin();
					if (!E) return;
					UNarrativeVariableRegistry* R = E->GetRegistry();
					if (R && R->Speakers.IsValidIndex(SpeakerIndex))
					{
						R->Speakers[SpeakerIndex].Expressions.Add(
							Key, TSoftObjectPtr<UTexture2D>(AssetData.ToSoftObjectPath()));
						E->OnRegistryModified();
					}
				})
			]
		];
	}

	Box->AddSlot().AutoHeight().Padding(6.f, 6.f)
	[
		SNew(SButton)
		.Text(FText::FromString(TEXT("+ Add expression")))
		.OnClicked_Lambda([this, SpeakerIndex]() -> FReply
		{
			auto E = EditorPtr.Pin();
			if (!E) return FReply::Handled();
			UNarrativeVariableRegistry* R = E->GetRegistry();
			if (R && R->Speakers.IsValidIndex(SpeakerIndex))
			{
				TMap<FName, TSoftObjectPtr<UTexture2D>>& Map = R->Speakers[SpeakerIndex].Expressions;

				// Pick a name that is not taken, so a second click adds a second
				// entry instead of overwriting the first.
				FName NewKey(TEXT("Neutral"));
				int32 Suffix = 2;
				while (Map.Contains(NewKey))
				{
					NewKey = FName(*FString::Printf(TEXT("Expression%d"), Suffix++));
				}

				Map.Add(NewKey, TSoftObjectPtr<UTexture2D>());
				E->OnRegistryModified();
				Rebuild();
			}
			return FReply::Handled();
		})
	];

	return SNew(SBox).MinDesiredWidth(420.f)[ Box ];
}

FReply SNarrativeRegistryEditorWidget::OnAddSpeaker()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	FNB_SpeakerEntry New;
	New.Name = FName("NewSpeaker");
	Reg->Speakers.Add(New);
	Editor->OnRegistryModified();
	Rebuild();
	return FReply::Handled();
}

FReply SNarrativeRegistryEditorWidget::OnDeleteSpeaker(int32 Index)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (Reg && Reg->Speakers.IsValidIndex(Index))
	{
		Reg->Speakers.RemoveAt(Index);
		Editor->OnRegistryModified();
		Rebuild();
	}
	return FReply::Handled();
}

// ============================================================================
// Context character helpers
// ============================================================================
void SNarrativeRegistryEditorWidget::RefreshContextCharacters()
{
	ContextCharacterOptions.Empty();
	LoadedContexts.Empty();

	ContextCharacterOptions.Add(MakeShared<FString>(TEXT("(pick from context)")));

	FAssetRegistryModule& AR =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FARFilter Filter;
	Filter.ClassPaths.Add(UNarrativeGameContext::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");

	TArray<FAssetData> Assets;
	AR.Get().GetAssets(Filter, Assets);

	// Collect unique character names from all contexts
	TSet<FString> SeenNames;
	for (const FAssetData& A : Assets)
	{
		UNarrativeGameContext* Ctx = Cast<UNarrativeGameContext>(A.GetAsset());
		if (!Ctx) continue;
		LoadedContexts.Add(Ctx);

		for (const FNB_CharacterEntry& C : Ctx->Characters)
		{
			if (!C.IsValid()) continue;
			const FString NameStr = C.Name.ToString();
			if (!SeenNames.Contains(NameStr))
			{
				SeenNames.Add(NameStr);
				ContextCharacterOptions.Add(MakeShared<FString>(NameStr));
			}
		}
	}
}

void SNarrativeRegistryEditorWidget::OnSpeakerNameSelected(
	int32 SpeakerIndex, const FString& CharacterName)
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Speakers.IsValidIndex(SpeakerIndex)) return;

	FNB_SpeakerEntry& Speaker = Reg->Speakers[SpeakerIndex];
	Speaker.Name = FName(*CharacterName);

	// Search all loaded contexts for the character to auto-fill
	const FNB_CharacterEntry* Found = nullptr;
	for (UNarrativeGameContext* Ctx : LoadedContexts)
	{
		if (!Ctx) continue;
		Found = Ctx->FindCharacter(FName(*CharacterName));
		if (Found) break;
	}

	if (Found)
	{
		// Build a rich description from the character's context fields
		FString Desc;

		if (!Found->Role.IsEmpty())
			Desc += Found->Role;

		if (!Found->Personality.IsEmpty())
		{
			if (!Desc.IsEmpty()) Desc += TEXT(" | ");
			Desc += Found->Personality;
		}

		if (!Found->SpeakingStyle.IsEmpty())
		{
			if (!Desc.IsEmpty()) Desc += TEXT(" | Voice: ");
			Desc += Found->SpeakingStyle;
		}

		if (!Found->Relationships.IsEmpty())
		{
			if (!Desc.IsEmpty()) Desc += TEXT(" | ");
			Desc += Found->Relationships;
		}

		Speaker.Description = Desc;
	}

	Editor->OnRegistryModified();
	Rebuild();
}

FReply SNarrativeRegistryEditorWidget::OnImportAllFromContext()
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return FReply::Handled();
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg) return FReply::Handled();

	RefreshContextCharacters();

	int32 Added = 0, Updated = 0;

	for (UNarrativeGameContext* Ctx : LoadedContexts)
	{
		if (!Ctx) continue;
		for (const FNB_CharacterEntry& C : Ctx->Characters)
		{
			if (!C.IsValid()) continue;

			// Check if speaker already exists
			FNB_SpeakerEntry* Existing = Reg->Speakers.FindByPredicate(
				[&](const FNB_SpeakerEntry& S) { return S.Name == C.Name; });

			// Build description from context
			FString Desc;
			if (!C.Role.IsEmpty()) Desc += C.Role;
			if (!C.Personality.IsEmpty())
			{
				if (!Desc.IsEmpty()) Desc += TEXT(" | ");
				Desc += C.Personality;
			}
			if (!C.SpeakingStyle.IsEmpty())
			{
				if (!Desc.IsEmpty()) Desc += TEXT(" | Voice: ");
				Desc += C.SpeakingStyle;
			}
			if (!C.Relationships.IsEmpty())
			{
				if (!Desc.IsEmpty()) Desc += TEXT(" | ");
				Desc += C.Relationships;
			}

			if (Existing)
			{
				// Update description if empty
				if (Existing->Description.IsEmpty() && !Desc.IsEmpty())
				{
					Existing->Description = Desc;
					Updated++;
				}
			}
			else
			{
				FNB_SpeakerEntry New;
				New.Name = C.Name;
				New.Description = Desc;
				Reg->Speakers.Add(New);
				Added++;
			}
		}
	}

	if (Added > 0 || Updated > 0)
	{
		Editor->OnRegistryModified();
		Rebuild();
	}

	return FReply::Handled();
}

// ============================================================================
// Helpers
// ============================================================================
FString SNarrativeRegistryEditorWidget::GetDefaultForType(ENB_VarType Type) const
{
	switch (Type)
	{
	case ENB_VarType::Bool:   return TEXT("false");
	case ENB_VarType::Int:    return TEXT("0");
	case ENB_VarType::Float:  return TEXT("0.0");
	case ENB_VarType::String: return TEXT("");
	}
	return TEXT("false");
}

bool SNarrativeRegistryEditorWidget::HasDuplicateName(int32 Index) const
{
	auto Editor = EditorPtr.Pin();
	if (!Editor) return false;
	UNarrativeVariableRegistry* Reg = Editor->GetRegistry();
	if (!Reg || !Reg->Variables.IsValidIndex(Index)) return false;

	const FName Name = Reg->Variables[Index].Name;
	if (Name.IsNone()) return false;

	int32 Count = 0;
	for (const FNB_VariableEntry& E : Reg->Variables)
		if (E.Name == Name) Count++;
	return Count > 1;
}
