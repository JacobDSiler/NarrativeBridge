// FULL, CLEAN, MERGED IMPLEMENTATION — NO DUPLICATES, NO TRUNCATION

#include "NarrativeGameContextEditor.h"
#include "NarrativeContextMerger.h"
#include "Editor.h"
#include "Styling/AppStyle.h"

#include "AssetRegistry/AssetData.h"
#include "ContentBrowserModule.h"
#include "DesktopPlatformModule.h"
#include "Dom/JsonObject.h"
#include "IContentBrowserSingleton.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "NarrativeBridgeSettings.h"
#include "ScopedTransaction.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
// Explicit includes for the Overview tab. The rest of this file leans on these arriving
// transitively; SComboBox in particular does not, so declare what we use.
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"

#include <initializer_list>
#include <type_traits>

#include "NarrativeEditorTabBuilder.h"
#include "SNarrativeSkeletonDialog.h"

namespace
{
    constexpr int32 NB_SkeletonCharLimit = 6000;

    /**
     * Characters of manuscript sent to the model per extraction call.
     *
     * Was 4000, which is roughly 1k tokens -- a tiny fraction of what the model can
     * take, and small enough that a single scene got split across several calls. That
     * fragmented every character description, because each call could only report what
     * it saw in its own slice.
     *
     * 24000 chars is ~6k tokens: comfortably inside the free tier's per-request budget,
     * large enough that most scenes arrive whole, and it cuts the number of calls (and
     * therefore the rate-limit wall-clock) by six.
     */
    constexpr int32 NB_ChunkCharLimit = 24000;

    /**
     * Hard ceiling on extraction calls for one import.
     *
     * Was 10. Combined with the old 4000-char chunk that meant the importer silently
     * read only the FIRST 40,000 characters of any manuscript and discarded the rest --
     * 7% of a 540k-character novel -- while reporting "Import complete! 10 chunks
     * processed." Every character introduced after the opening chapters was simply
     * absent from the result.
     *
     * At 24000 chars per chunk this covers ~4.8 million characters, comfortably more
     * than any single novel. It remains a runaway guard, not a coverage limit, and
     * ConfirmImportScope() now tells the user up front how much will be read.
     */
    constexpr int32 NB_MaxImportChunks = 200;

    /** Seconds between extraction calls, to stay under the free tier's request rate. */
    constexpr float NB_ChunkDelaySeconds = 13.0f;

    const FString NB_ContextJsonSchema = TEXT(R"JSON(
{
  "gameTitle": "",
  "genre": "",
  "setting": "",
  "keyLore": "",
  "worldTone": "Neutral",
  "characters": [
    {
      "name": "",
      "role": "",
      "personality": "",
      "speakingStyle": "",
      "relationships": "",
      "pronunciation": "",
      "ipaPronunciation": ""
    }
  ],
  "factions": [
    {
      "name": "",
      "description": "",
      "alignment": ""
    }
  ],
  "glossary": [
    {
      "term": "",
      "definition": "",
      "pronunciation": "",
      "ipaPronunciation": ""
    }
  ],
  "locations": [
    {
      "name": "",
      "description": "",
      "mood": "",
      "connectedCharacters": [],
      "keyFeatures": ""
    }
  ],
  "events": [
    {
      "title": "",
      "description": "",
      "participants": [],
      "location": "",
      "trigger": "",
      "consequences": "",
      "sequenceOrder": 0
    }
  ],
  "scenes": [
    {
      "title": "",
      "location": "",
      "participants": [],
      "setup": "",
      "conflict": "",
      "resolution": "",
      "dialogueHooks": "",
      "tone": "",
      "gameplayHooks": "",
      "sequenceOrder": 0
    }
  ]
}
)JSON");

    // ------------------------------------------------------------
    // Utility helpers
    // ------------------------------------------------------------

    void ShowImportError(const FString& Message)
    {
        FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
    }

    FString StripMarkdownFences(FString Text)
    {
        Text.TrimStartAndEndInline();
        if (Text.StartsWith(TEXT("```")))
        {
            const int32 FirstNewline = Text.Find(TEXT("\n"));
            if (FirstNewline != INDEX_NONE)
            {
                Text = Text.Mid(FirstNewline + 1);
            }
            if (Text.EndsWith(TEXT("```")))
            {
                Text = Text.LeftChop(3);
            }
            Text.TrimStartAndEndInline();
        }
        return Text;
    }

    FString RepairJsonBrackets(FString Text)
    {
        int32 BraceDepth = 0;
        int32 BracketDepth = 0;
        bool bInString = false;
        bool bEscaped = false;

        for (const TCHAR Char : Text)
        {
            if (bEscaped)
            {
                bEscaped = false;
                continue;
            }

            if (Char == TCHAR('\\') && bInString)
            {
                bEscaped = true;
                continue;
            }

            if (Char == TCHAR('"'))
            {
                bInString = !bInString;
                continue;
            }

            if (bInString)
            {
                continue;
            }

            if (Char == TCHAR('{')) ++BraceDepth;
            else if (Char == TCHAR('}')) --BraceDepth;
            else if (Char == TCHAR('[')) ++BracketDepth;
            else if (Char == TCHAR(']')) --BracketDepth;
        }

        for (int32 i = 0; i < FMath::Max(0, BracketDepth); ++i)
        {
            Text += TEXT("]");
        }
        for (int32 i = 0; i < FMath::Max(0, BraceDepth); ++i)
        {
            Text += TEXT("}");
        }

        return Text;
    }

    bool ParseJsonObject(const FString& JsonText, TSharedPtr<FJsonObject>& OutObject)
    {
        FString CleanText = RepairJsonBrackets(StripMarkdownFences(JsonText));
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(CleanText);
        return FJsonSerializer::Deserialize(Reader, OutObject) && OutObject.IsValid();
    }

    FString JsonObjectToString(const TSharedPtr<FJsonObject>& JsonObject)
    {
        if (!JsonObject.IsValid())
        {
            return TEXT("{}");
        }

        FString Out;
        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
        FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer);
        return Out;
    }

    TArray<FString> SplitTextIntoChunks(const FString& FullText)
    {
        TArray<FString> Chunks;
        for (int32 Offset = 0; Offset < FullText.Len() && Chunks.Num() < NB_MaxImportChunks; Offset += NB_ChunkCharLimit)
        {
            Chunks.Add(FullText.Mid(Offset, NB_ChunkCharLimit));
        }
        return Chunks;
    }

    // ------------------------------------------------------------
    // JSON field helpers
    // ------------------------------------------------------------

    bool TryGetStringAny(const TSharedPtr<FJsonObject>& Object, FString& OutValue, std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Object.IsValid())
        {
            return false;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            if (Object->TryGetStringField(FieldName, OutValue))
            {
                OutValue.TrimStartAndEndInline();
                return true;
            }
        }

        return false;
    }

    FString GetStringAny(const TSharedPtr<FJsonObject>& Object, std::initializer_list<const TCHAR*> FieldNames)
    {
        FString Value;
        TryGetStringAny(Object, Value, FieldNames);
        return Value;
    }

    int32 GetIntAny(const TSharedPtr<FJsonObject>& Object, int32 DefaultValue, std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Object.IsValid())
        {
            return DefaultValue;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            double Number = 0.0;
            if (Object->TryGetNumberField(FieldName, Number))
            {
                return FMath::RoundToInt(Number);
            }
        }

        return DefaultValue;
    }

    void AppendStringIfMissing(FString& Target, const FString& Incoming)
    {
        const FString CleanIncoming = Incoming.TrimStartAndEnd();
        if (CleanIncoming.IsEmpty())
        {
            return;
        }

        if (Target.IsEmpty())
        {
            Target = CleanIncoming;
            return;
        }

        if (!Target.Contains(CleanIncoming.Left(40), ESearchCase::IgnoreCase))
        {
            Target += TEXT(" ") + CleanIncoming;
        }
    }

    void AppendArrayFields(
        TSharedPtr<FJsonObject>& Target,
        const TSharedPtr<FJsonObject>& Source,
        std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Target.IsValid() || !Source.IsValid())
        {
            return;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            const TArray<TSharedPtr<FJsonValue>>* SourceArray = nullptr;
            if (!Source->TryGetArrayField(FieldName, SourceArray))
            {
                continue;
            }

            TArray<TSharedPtr<FJsonValue>> Combined;
            const TArray<TSharedPtr<FJsonValue>>* ExistingArray = nullptr;
            if (Target->TryGetArrayField(FieldName, ExistingArray))
            {
                Combined = *ExistingArray;
            }

            Combined.Append(*SourceArray);
            Target->SetArrayField(FieldName, Combined);
        }
    }

    void AppendStringFields(
        TSharedPtr<FJsonObject>& Target,
        const TSharedPtr<FJsonObject>& Source,
        std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Target.IsValid() || !Source.IsValid())
        {
            return;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            FString SourceValue;
            if (!Source->TryGetStringField(FieldName, SourceValue))
            {
                continue;
            }

            FString TargetValue;
            Target->TryGetStringField(FieldName, TargetValue);
            AppendStringIfMissing(TargetValue, SourceValue);
            Target->SetStringField(FieldName, TargetValue);
        }
    }

    void MergeNameArrayFromJson(TArray<FName>& Target, const TSharedPtr<FJsonObject>& Object, std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Object.IsValid())
        {
            return;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
            if (!Object->TryGetArrayField(FieldName, Values))
            {
                continue;
            }

            for (const TSharedPtr<FJsonValue>& Value : *Values)
            {
                if (!Value.IsValid())
                {
                    continue;
                }

                FString Name = Value->AsString().TrimStartAndEnd();
                if (Name.IsEmpty())
                {
                    continue;
                }

                const FName NameValue(*Name);
                if (!Target.Contains(NameValue))
                {
                    Target.Add(NameValue);
                }
            }
        }
    }

    const TArray<TSharedPtr<FJsonValue>>* GetArrayAny(const TSharedPtr<FJsonObject>& Object, std::initializer_list<const TCHAR*> FieldNames)
    {
        if (!Object.IsValid())
        {
            return nullptr;
        }

        for (const TCHAR* FieldName : FieldNames)
        {
            const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
            if (Object->TryGetArrayField(FieldName, Array))
            {
                return Array;
            }
        }

        return nullptr;
    }

    // ------------------------------------------------------------
    // Tone parsing
    // ------------------------------------------------------------

    ENB_WorldTone ParseWorldTone(const FString& Tone)
    {
        const FString Key = Tone.ToLower().Replace(TEXT(" "), TEXT("")).Replace(TEXT("&"), TEXT(""));
        if (Key.Contains(TEXT("dark")) || Key.Contains(TEXT("gritty"))) return ENB_WorldTone::DarkGritty;
        if (Key.Contains(TEXT("hope"))) return ENB_WorldTone::Hopeful;
        if (Key.Contains(TEXT("comedic")) || Key.Contains(TEXT("comedy"))) return ENB_WorldTone::Comedic;
        if (Key.Contains(TEXT("mystery"))) return ENB_WorldTone::Mystery;
        if (Key.Contains(TEXT("horror"))) return ENB_WorldTone::Horror;
        if (Key.Contains(TEXT("political"))) return ENB_WorldTone::Political;
        if (Key.Contains(TEXT("romantic")) || Key.Contains(TEXT("romance"))) return ENB_WorldTone::Romantic;
        return ENB_WorldTone::Neutral;
    }

    // Forward declaration (defined below PopulateContextFromJson)
    bool TryBuildSceneFromJson(const TSharedPtr<FJsonObject>& Root, FNB_SceneEntry& OutScene, FString& OutError);

    // ------------------------------------------------------------
    // Populate context from JSON
    // ------------------------------------------------------------

    void PopulateContextFromJson(UNarrativeGameContext* TargetContext, const TSharedPtr<FJsonObject>& Root)
    {
        if (!TargetContext || !Root.IsValid())
        {
            return;
        }

        TargetContext->GameTitle = GetStringAny(Root, { TEXT("gameTitle"), TEXT("GameTitle"), TEXT("title") });
        TargetContext->Genre = GetStringAny(Root, { TEXT("genre"), TEXT("Genre") });
        TargetContext->Setting = GetStringAny(Root, { TEXT("setting"), TEXT("Setting") });
        TargetContext->KeyLore = GetStringAny(Root, { TEXT("keyLore"), TEXT("KeyLore"), TEXT("lore"), TEXT("worldStructure") });

        const FString Tone = GetStringAny(Root, { TEXT("worldTone"), TEXT("tone"), TEXT("Tone") });
        if (!Tone.IsEmpty())
        {
            TargetContext->WorldTone = ParseWorldTone(Tone);
        }

        // Events
        if (const TArray<TSharedPtr<FJsonValue>>* Events = GetArrayAny(Root, { TEXT("events"), TEXT("Events") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Events)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_EventEntry Entry;

                Entry.Title = GetStringAny(Object, { TEXT("title"), TEXT("Title") });
                Entry.Description = GetStringAny(Object, { TEXT("description"), TEXT("Description") });
                Entry.Location = GetStringAny(Object, { TEXT("location"), TEXT("Location") });
                Entry.Trigger = GetStringAny(Object, { TEXT("trigger"), TEXT("Trigger") });
                Entry.Consequences = GetStringAny(Object, { TEXT("consequences"), TEXT("Consequences") });
                Entry.SequenceOrder = GetIntAny(Object, TargetContext->Events.Num(), { TEXT("sequenceOrder"), TEXT("SequenceOrder") });

                MergeNameArrayFromJson(
                    Entry.Participants,
                    Object,
                    { TEXT("participants"), TEXT("Participants"), TEXT("characters") });

                if (Entry.IsValid())
                {
                    TargetContext->Events.Add(Entry);
                }
            }
        }

        
        // Characters
        if (const TArray<TSharedPtr<FJsonValue>>* Characters = GetArrayAny(Root, { TEXT("characters"), TEXT("Characters") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Characters)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_CharacterEntry Entry;
                Entry.Name = FName(*GetStringAny(Object, { TEXT("name"), TEXT("Name") }));
                Entry.Role = GetStringAny(Object, { TEXT("role"), TEXT("Role") });
                Entry.Personality = GetStringAny(Object, { TEXT("personality"), TEXT("Personality") });
                Entry.SpeakingStyle = GetStringAny(Object, { TEXT("speakingStyle"), TEXT("SpeakingStyle"), TEXT("voice"), TEXT("Voice") });
                Entry.Relationships = GetStringAny(Object, { TEXT("relationships"), TEXT("Relationships") });
                Entry.Pronunciation = GetStringAny(Object, { TEXT("pronunciation"), TEXT("Pronunciation") });
                Entry.IPAPronunciation = GetStringAny(Object, { TEXT("ipaPronunciation"), TEXT("IPAPronunciation") });

                if (Entry.IsValid())
                {
                    TargetContext->Characters.Add(Entry);
                }
            }
        }
        

        // Scenes
        if (const TArray<TSharedPtr<FJsonValue>>* Scenes = GetArrayAny(Root, { TEXT("scenes"), TEXT("Scenes") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Scenes)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_SceneEntry Entry;
                FString Unused;
                if (TryBuildSceneFromJson(Object, Entry, Unused))
                {
                    TargetContext->Scenes.Add(Entry);
                }
            }
        }

        // Factions
        if (const TArray<TSharedPtr<FJsonValue>>* Factions = GetArrayAny(Root, { TEXT("factions"), TEXT("Factions") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Factions)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_FactionEntry Entry;
                Entry.Name = FName(*GetStringAny(Object, { TEXT("name"), TEXT("Name") }));
                Entry.Description = GetStringAny(Object, { TEXT("description"), TEXT("Description") });
                Entry.Alignment = GetStringAny(Object, { TEXT("alignment"), TEXT("Alignment") });

                if (!Entry.Name.IsNone() && !Entry.Name.IsEqual(NAME_None))
                {
                    TargetContext->Factions.Add(Entry);
                }
            }
        }

        // Glossary
        if (const TArray<TSharedPtr<FJsonValue>>* Glossary = GetArrayAny(Root, { TEXT("glossary"), TEXT("Glossary") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Glossary)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_GlossaryEntry Entry;
                Entry.Term = GetStringAny(Object, { TEXT("term"), TEXT("Term"), TEXT("name"), TEXT("Name") });
                Entry.Definition = GetStringAny(Object, { TEXT("definition"), TEXT("Definition"), TEXT("description"), TEXT("Description") });
                Entry.Pronunciation = GetStringAny(Object, { TEXT("pronunciation"), TEXT("Pronunciation") });
                Entry.IPAPronunciation = GetStringAny(Object, { TEXT("ipaPronunciation"), TEXT("IPAPronunciation") });

                if (!Entry.Term.IsEmpty())
                {
                    TargetContext->Glossary.Add(Entry);
                }
            }
        }

        // Locations (if not already populated by another path)
        if (const TArray<TSharedPtr<FJsonValue>>* Locations = GetArrayAny(Root, { TEXT("locations"), TEXT("Locations") }))
        {
            for (const TSharedPtr<FJsonValue>& Value : *Locations)
            {
                const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
                if (!Object.IsValid())
                {
                    continue;
                }

                FNB_LocationEntry Entry;
                Entry.Name = GetStringAny(Object, { TEXT("name"), TEXT("Name") });
                Entry.Description = GetStringAny(Object, { TEXT("description"), TEXT("Description") });
                Entry.Mood = GetStringAny(Object, { TEXT("mood"), TEXT("Mood") });
                Entry.KeyFeatures = GetStringAny(Object, { TEXT("keyFeatures"), TEXT("KeyFeatures"), TEXT("features") });
                MergeNameArrayFromJson(Entry.ConnectedCharacters, Object,
                    { TEXT("connectedCharacters"), TEXT("ConnectedCharacters"), TEXT("characters") });

                if (!Entry.Name.IsEmpty())
                {
                    TargetContext->Locations.Add(Entry);
                }
            }
        }
    }

    // ------------------------------------------------------------
    // Scene building
    // ------------------------------------------------------------

    bool TryBuildSceneFromJson(const TSharedPtr<FJsonObject>& Root, FNB_SceneEntry& OutScene, FString& OutError)
    {
        TSharedPtr<FJsonObject> SceneObject = Root;
        const TSharedPtr<FJsonObject>* WrappedScene = nullptr;

        if (Root.IsValid() && Root->TryGetObjectField(TEXT("scene"), WrappedScene) && WrappedScene->IsValid())
        {
            SceneObject = *WrappedScene;
        }

        if (!SceneObject.IsValid())
        {
            OutError = TEXT("Scene response was not a JSON object.");
            return false;
        }

        OutScene.Title = GetStringAny(SceneObject, { TEXT("title"), TEXT("Title") });
        OutScene.Location = GetStringAny(SceneObject, { TEXT("location"), TEXT("Location") });
        MergeNameArrayFromJson(OutScene.Participants, SceneObject, { TEXT("participants"), TEXT("Participants"), TEXT("characters") });
        OutScene.Setup = GetStringAny(SceneObject, { TEXT("setup"), TEXT("Setup") });
        OutScene.Conflict = GetStringAny(SceneObject, { TEXT("conflict"), TEXT("Conflict") });
        OutScene.Resolution = GetStringAny(SceneObject, { TEXT("resolution"), TEXT("Resolution") });
        OutScene.DialogueHooks = GetStringAny(SceneObject, { TEXT("dialogueHooks"), TEXT("DialogueHooks"), TEXT("dialogue") });
        OutScene.Tone = GetStringAny(SceneObject, { TEXT("tone"), TEXT("Tone") });
        OutScene.GameplayHooks = GetStringAny(SceneObject, { TEXT("gameplayHooks"), TEXT("GameplayHooks"), TEXT("gameplay") });
        OutScene.SequenceOrder = GetIntAny(SceneObject, 0, { TEXT("sequenceOrder"), TEXT("SequenceOrder") });

        if (!OutScene.IsValid())
        {
            OutError = TEXT("Generated scene is missing a title.");
            return false;
        }

        return true;
    }
}

// ============================================================================
// EDITOR IMPLEMENTATION
// ============================================================================

void FNarrativeGameContextEditor::InitEditor(
    const EToolkitMode::Type Mode,
    const TSharedPtr<IToolkitHost>& InitToolkitHost,
    UNarrativeGameContext* InContext)
{
    Context = InContext;

    // Build the World Tone dropdown options once.
    WorldToneOptions.Empty();
    const UEnum* ToneEnum = StaticEnum<ENB_WorldTone>();
    if (ToneEnum)
    {
        // NumEnums() includes the implicit _MAX entry, hence the -1.
        for (int32 i = 0; i < ToneEnum->NumEnums() - 1; ++i)
        {
            WorldToneOptions.Add(MakeShared<ENB_WorldTone>(
                static_cast<ENB_WorldTone>(ToneEnum->GetValueByIndex(i))));
        }
    }

    // Layout version bumped (v2 -> v3) so existing users get the new Overview tab.
    // Saved layouts are keyed by this name; without the bump the tab would be
    // registered but never shown for anyone who has opened this editor before.
    const auto Layout =
        FTabManager::NewLayout("NarrativeEditor_v3")
        ->AddArea(
            FTabManager::NewPrimaryArea()->Split(
                FTabManager::NewStack()
                ->AddTab("Overview", ETabState::OpenedTab)
                ->AddTab("Characters", ETabState::OpenedTab)
                ->AddTab("Locations", ETabState::OpenedTab)
                ->AddTab("Events", ETabState::OpenedTab)
                ->AddTab("Scenes", ETabState::OpenedTab)
                ->AddTab("Factions", ETabState::OpenedTab)
                ->AddTab("Glossary", ETabState::OpenedTab)
            )
        );

    InitAssetEditor(Mode, InitToolkitHost, "Narrative", Layout, true, true, InContext);

    // ---- Toolbar Extension ----
    TSharedPtr<FExtender> ToolbarExtender = MakeShared<FExtender>();
    ToolbarExtender->AddToolBarExtension(
        "Asset",
        EExtensionHook::After,
        nullptr,
        FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
        {
            Builder.AddSeparator();

            Builder.AddToolBarButton(
                FUIAction(FExecuteAction::CreateSP(this, &FNarrativeGameContextEditor::ImportFromPDF)),
                NAME_None,
                FText::FromString("Import"),
                FText::FromString("Import chapter or full book from text file (3-stage AI pipeline with chunking)"),
                FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Plus"));

            Builder.AddToolBarButton(
                FUIAction(FExecuteAction::CreateSP(this, &FNarrativeGameContextEditor::MergeFromAsset)),
                NAME_None,
                FText::FromString("Merge"),
                FText::FromString("Merge from another Game Context asset"),
                FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Import"));

            Builder.AddSeparator();

            Builder.AddToolBarButton(
                FUIAction(FExecuteAction::CreateSP(this, &FNarrativeGameContextEditor::GenerateSceneFromContext)),
                NAME_None,
                FText::FromString("AI Scene"),
                FText::FromString("Generate a scene from the current context using AI"),
                FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Edit"));
        }));

    AddToolbarExtender(ToolbarExtender);
    RegenerateMenusAndToolbars();
}

void FNarrativeGameContextEditor::GenerateSceneFromContext()
{
	if (!Context) return;

	FString Summary = BuildContextSummary();

	FString Prompt = FString::Printf(TEXT(
		"Using this story context:\n\n%s\n\n"
		"Generate ONE high-quality dramatic scene for a narrative-driven game.\n\n"
		"Return ONLY valid JSON with this structure:\n"
		"{"
		"\"title\":\"\","
		"\"location\":\"\","
		"\"participants\":[],"
		"\"setup\":\"\","
		"\"conflict\":\"\","
		"\"resolution\":\"\","
		"\"dialogueHooks\":\"\","
		"\"gameplayHooks\":\"\","
		"\"sequenceOrder\":0"
		"}"),
		*Summary);

	FString System =
		TEXT("You are a narrative designer.\n")
		TEXT("Create strong, game-ready scenes.\n")
		TEXT("Return ONLY JSON.");

	SendAIRequest(Prompt, System,
		[this](bool bOk, const FString& Text)
		{
			if (!bOk)
			{
				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString("Scene generation failed."));
				return;
			}

			TSharedPtr<FJsonObject> Json;
			TSharedRef<TJsonReader<>> Reader =
				TJsonReaderFactory<>::Create(Text);

			if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
			{
				FMessageDialog::Open(EAppMsgType::Ok,
					FText::FromString("Invalid scene JSON returned."));
				return;
			}

			AsyncTask(ENamedThreads::GameThread, [this, Json]()
			{
				FNB_SceneEntry Scene;

				Json->TryGetStringField(TEXT("title"), Scene.Title);
				Json->TryGetStringField(TEXT("location"), Scene.Location);
				Json->TryGetStringField(TEXT("setup"), Scene.Setup);
				Json->TryGetStringField(TEXT("conflict"), Scene.Conflict);
				Json->TryGetStringField(TEXT("resolution"), Scene.Resolution);
				Json->TryGetStringField(TEXT("dialogueHooks"), Scene.DialogueHooks);
				Json->TryGetStringField(TEXT("gameplayHooks"), Scene.GameplayHooks);

				double Seq = 0;
				if (Json->TryGetNumberField(TEXT("sequenceOrder"), Seq))
				{
					Scene.SequenceOrder = (int32)Seq;
				}
				else
				{
					Scene.SequenceOrder = Context->Scenes.Num();
				}

				const TArray<TSharedPtr<FJsonValue>>* Parts;
				if (Json->TryGetArrayField(TEXT("participants"), Parts))
				{
					for (const auto& P : *Parts)
					{
						FString Name;
						if (P->TryGetString(Name))
						{
							Scene.Participants.Add(FName(*Name));
						}
					}
				}

				Context->Scenes.Add(Scene);
				Context->MarkPackageDirty();

				OnContextModified();
			});
		});
}

void FNarrativeGameContextEditor::ImportFromPDF()
{
    if (!Context)
    {
        ShowImportError(TEXT("No Narrative Game Context is open."));
        return;
    }

    IDesktopPlatform* Platform = FDesktopPlatformModule::Get();
    if (!Platform)
    {
        ShowImportError(TEXT("Could not open the file picker."));
        return;
    }

    TArray<FString> SelectedFiles;
    const bool bPicked = Platform->OpenFileDialog(
        nullptr,
        TEXT("Import Narrative Text"),
        FPaths::ProjectDir(),
        TEXT(""),
        TEXT("Text Files (*.txt;*.md;*.json)|*.txt;*.md;*.json|All Files (*.*)|*.*"),
        EFileDialogFlags::None,
        SelectedFiles);

    if (!bPicked || SelectedFiles.Num() == 0)
    {
        return;
    }

    FString Text;
    if (!FFileHelper::LoadFileToString(Text, *SelectedFiles[0]) || Text.TrimStartAndEnd().IsEmpty())
    {
        ShowImportError(TEXT("Could not read text from the selected file."));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("[NB] Starting 3-stage import pipeline for %s"), *SelectedFiles[0]);

    // A/B Import Mode Selection
    const EAppReturnType::Type Choice = FMessageDialog::Open(
        EAppMsgType::YesNoCancel,
        FText::FromString(
            TEXT("Choose Import Mode:\n\n")
            TEXT("[Yes] = Auto Mode\n")
            TEXT("  Runs the full pipeline automatically.\n\n")
            TEXT("[No] = Guided Mode\n")
            TEXT("  Shows the AI skeleton for review before extraction.\n\n")
            TEXT("[Cancel] = Abort")));

    if (Choice == EAppReturnType::Cancel)
    {
        return;
    }

    const bool bGuidedMode = (Choice == EAppReturnType::No);

    RunSkeletonPass(Text,
        [this, Text, bGuidedMode](TSharedPtr<FJsonObject> Skeleton)
        {
            if (!Skeleton.IsValid())
            {
                return;
            }

            if (bGuidedMode)
            {
                // Show editable skeleton dialog for user review and correction
                TSharedRef<SNarrativeSkeletonDialog> Dialog =
                    SNew(SNarrativeSkeletonDialog).Skeleton(Skeleton);

                TSharedRef<SWindow> Window = SNew(SWindow)
                    .Title(FText::FromString("Review AI Skeleton"))
                    .ClientSize(FVector2D(600, 550))
                    .SupportsMinimize(false)
                    .SupportsMaximize(false)
                    [
                        Dialog
                    ];

                GEditor->EditorAddModalWindow(Window);

                if (!Dialog->IsConfirmed())
                {
                    UE_LOG(LogTemp, Log, TEXT("[NB] Guided import cancelled by user."));
                    return;
                }

                // Use the user-edited skeleton for extraction
                Skeleton = Dialog->GetEditedSkeleton();
            }

            RunChunkExtraction(Text, Skeleton,
                [this](TArray<TSharedPtr<FJsonObject>> Chunks)
                {
                    if (Chunks.Num() == 0)
                    {
                        return;
                    }

                    // Chunks are already applied incrementally during extraction.
                    FNotificationInfo Info(FText::FromString(
                        FString::Printf(TEXT("Import complete! %d chunks processed."), Chunks.Num())));
                    Info.ExpireDuration = 5.0f;
                    FSlateNotificationManager::Get().AddNotification(Info);

                    UE_LOG(LogTemp, Log, TEXT("[NB] Import pipeline complete. %d chunks merged."), Chunks.Num());
                });
        });
}

// ============================================================================
// AI REQUEST
// ============================================================================

void FNarrativeGameContextEditor::SendAIRequest(
    const FString& Prompt,
    const FString& SystemPrompt,
    TFunction<void(bool, const FString&)> Callback)
{
    const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();
    if (!Settings)
    {
        Callback(false, TEXT("NarrativeBridge settings not found."));
        return;
    }

    // ================================================================
    // Build request URL, headers, and body based on provider
    // ================================================================

    FString URL;
    FString Body;
    TMap<FString, FString> Headers;
    Headers.Add(TEXT("Content-Type"), TEXT("application/json"));

    // Response parser lambda - varies by provider
    TFunction<FString(const FString&)> ParseResponse;

    // The user's own provider key is per-user editor state, not project config, so it
    // comes from UNarrativeBridgeUserSettings rather than UNarrativeBridgeSettings.
    const UNarrativeBridgeUserSettings* UserSettings = UNarrativeBridgeUserSettings::Get();
    const FString DirectKey = UserSettings ? UserSettings->AIDirectKey : FString();

    if (Settings->AIProvider == ENB_AIProvider::Gemini && !DirectKey.IsEmpty())
    {
        // ---- BYOK: Google Gemini direct ----
        URL = FString::Printf(TEXT("https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent?key=%s"),
            *Settings->GeminiModel, *DirectKey);

        TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();

        // System instruction
        TSharedPtr<FJsonObject> SystemObj = MakeShared<FJsonObject>();
        TSharedPtr<FJsonObject> SysPart = MakeShared<FJsonObject>();
        SysPart->SetStringField(TEXT("text"), SystemPrompt);
        TArray<TSharedPtr<FJsonValue>> SysParts;
        SysParts.Add(MakeShared<FJsonValueObject>(SysPart));
        SystemObj->SetArrayField(TEXT("parts"), SysParts);
        Root->SetObjectField(TEXT("system_instruction"), SystemObj);

        // Contents
        TSharedPtr<FJsonObject> UserMsg = MakeShared<FJsonObject>();
        UserMsg->SetStringField(TEXT("role"), TEXT("user"));
        TSharedPtr<FJsonObject> UserPart = MakeShared<FJsonObject>();
        UserPart->SetStringField(TEXT("text"), Prompt);
        TArray<TSharedPtr<FJsonValue>> UserParts;
        UserParts.Add(MakeShared<FJsonValueObject>(UserPart));
        UserMsg->SetArrayField(TEXT("parts"), UserParts);
        TArray<TSharedPtr<FJsonValue>> Contents;
        Contents.Add(MakeShared<FJsonValueObject>(UserMsg));
        Root->SetArrayField(TEXT("contents"), Contents);

        // Generation config
        TSharedPtr<FJsonObject> GenConfig = MakeShared<FJsonObject>();
        GenConfig->SetNumberField(TEXT("temperature"), Settings->AITemperature);
        GenConfig->SetNumberField(TEXT("maxOutputTokens"), Settings->AIMaxOutputTokens);
        Root->SetObjectField(TEXT("generationConfig"), GenConfig);

        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

        ParseResponse = [](const FString& ResponseBody) -> FString
        {
            TSharedPtr<FJsonObject> Json;
            TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
            if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid()) return TEXT("");

            const TArray<TSharedPtr<FJsonValue>>* Candidates;
            if (!Json->TryGetArrayField(TEXT("candidates"), Candidates) || Candidates->Num() == 0) return TEXT("");

            const TSharedPtr<FJsonObject> Candidate = (*Candidates)[0]->AsObject();
            if (!Candidate.IsValid()) return TEXT("");

            const TSharedPtr<FJsonObject>* Content;
            if (!Candidate->TryGetObjectField(TEXT("content"), Content)) return TEXT("");

            const TArray<TSharedPtr<FJsonValue>>* Parts;
            if (!(*Content)->TryGetArrayField(TEXT("parts"), Parts) || Parts->Num() == 0) return TEXT("");

            FString Text;
            (*Parts)[0]->AsObject()->TryGetStringField(TEXT("text"), Text);
            return Text;
        };
    }
    else if (Settings->AIProvider == ENB_AIProvider::OpenAI && !DirectKey.IsEmpty())
    {
        // ---- BYOK: OpenAI direct ----
        URL = TEXT("https://api.openai.com/v1/chat/completions");
        Headers.Add(TEXT("Authorization"), FString::Printf(TEXT("Bearer %s"), *DirectKey));

        TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
        Root->SetStringField(TEXT("model"), Settings->OpenAIModel);
        Root->SetNumberField(TEXT("temperature"), Settings->AITemperature);
        Root->SetNumberField(TEXT("max_tokens"), Settings->AIMaxOutputTokens);

        TArray<TSharedPtr<FJsonValue>> Messages;

        TSharedPtr<FJsonObject> SysMsg = MakeShared<FJsonObject>();
        SysMsg->SetStringField(TEXT("role"), TEXT("system"));
        SysMsg->SetStringField(TEXT("content"), SystemPrompt);
        Messages.Add(MakeShared<FJsonValueObject>(SysMsg));

        TSharedPtr<FJsonObject> UserMsg = MakeShared<FJsonObject>();
        UserMsg->SetStringField(TEXT("role"), TEXT("user"));
        UserMsg->SetStringField(TEXT("content"), Prompt);
        Messages.Add(MakeShared<FJsonValueObject>(UserMsg));

        Root->SetArrayField(TEXT("messages"), Messages);

        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

        ParseResponse = [](const FString& ResponseBody) -> FString
        {
            TSharedPtr<FJsonObject> Json;
            TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
            if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid()) return TEXT("");

            const TArray<TSharedPtr<FJsonValue>>* Choices;
            if (!Json->TryGetArrayField(TEXT("choices"), Choices) || Choices->Num() == 0) return TEXT("");

            const TSharedPtr<FJsonObject> Choice = (*Choices)[0]->AsObject();
            if (!Choice.IsValid()) return TEXT("");

            const TSharedPtr<FJsonObject>* Message;
            if (!Choice->TryGetObjectField(TEXT("message"), Message)) return TEXT("");

            FString Text;
            (*Message)->TryGetStringField(TEXT("content"), Text);
            return Text;
        };
    }
    else
    {
        // ---- Default: NarrativeBridge Worker ----
        if (Settings->AIWorkerURL.IsEmpty())
        {
            Callback(false, TEXT("AI worker URL is not configured."));
            return;
        }

        URL = Settings->AIWorkerURL;

        // Keys live in per-user editor settings, not DefaultGame.ini.
        const FString Key = UNarrativeBridgeUserSettings::GetEffectiveWorkerKey();
        Headers.Add(TEXT("X-NarrativeBridge-Key"), Key);

        TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
        Root->SetStringField(TEXT("prompt"), Prompt);
        Root->SetStringField(TEXT("systemInstruction"), SystemPrompt);

        TSharedPtr<FJsonObject> Config = MakeShared<FJsonObject>();
        Config->SetNumberField(TEXT("temperature"), Settings->AITemperature);
        Config->SetNumberField(TEXT("maxOutputTokens"), Settings->AIMaxOutputTokens);
        Root->SetObjectField(TEXT("config"), Config);

        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

        ParseResponse = [](const FString& ResponseBody) -> FString
        {
            TSharedPtr<FJsonObject> Json;
            TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
            if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid()) return TEXT("");

            FString Text;
            if (Json->TryGetStringField(TEXT("text"), Text)) return Text;

            // Check for error field
            FString ErrorText;
            Json->TryGetStringField(TEXT("error"), ErrorText);
            return TEXT("");
        };
    }

    // ================================================================
    // Fire the HTTP request
    // ================================================================

    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(URL);
    Request->SetVerb(TEXT("POST"));
    for (const auto& Pair : Headers)
    {
        Request->SetHeader(Pair.Key, Pair.Value);
    }
    Request->SetContentAsString(Body);

    Request->OnProcessRequestComplete().BindLambda(
        [Callback, ParseResponse](FHttpRequestPtr, FHttpResponsePtr Response, bool bSuccess)
        {
            auto Complete = [Callback](bool bOk, const FString& Msg)
            {
                AsyncTask(ENamedThreads::GameThread, [Callback, bOk, Msg]()
                {
                    Callback(bOk, Msg);
                });
            };

            if (!bSuccess || !Response.IsValid())
            {
                Complete(false, TEXT("Network error - could not reach the generation service."));
                return;
            }

            const int32 Code = Response->GetResponseCode();
            if (Code != 200)
            {
                FString ErrorDetail = Response->GetContentAsString().Left(300);
                if (Code == 429)
                {
                    ErrorDetail = TEXT("Rate limited. If using the free worker, consider adding your own API key in Project Settings > Plugins > Narrative Bridge.");
                }
                Complete(false, FString::Printf(TEXT("AI request failed (%d): %s"), Code, *ErrorDetail));
                return;
            }

            FString GeneratedText = ParseResponse(Response->GetContentAsString());
            if (GeneratedText.IsEmpty())
            {
                Complete(false, FString::Printf(TEXT("Could not extract text from AI response: %s"),
                    *Response->GetContentAsString().Left(200)));
                return;
            }

            Complete(true, StripMarkdownFences(GeneratedText));
        });

    Request->ProcessRequest();
}

FString FNarrativeGameContextEditor::BuildContextSummary() const
{
    if (!Context) return TEXT("");

    FString Out;

    Out += TEXT("CHARACTERS:\n");
    for (const auto& C : Context->Characters)
    {
        Out += FString::Printf(TEXT("- %s (%s)\n"),
            *C.Name.ToString(), *C.Role);
    }

    Out += TEXT("\nLOCATIONS:\n");
    for (const auto& L : Context->Locations)
    {
        Out += FString::Printf(TEXT("- %s\n"), *L.Name);
    }

    Out += TEXT("\nEVENTS:\n");
    for (const auto& E : Context->Events)
    {
        Out += FString::Printf(TEXT("- %s\n"), *E.Title);
    }

    return Out;
}

// ============================================================================
// SKELETON PASS
// ============================================================================



void FNarrativeGameContextEditor::RunSkeletonPass(
    const FString& FullText,
    TFunction<void(TSharedPtr<FJsonObject>)> OnComplete)
{
    const FString Sample = FullText.Left(NB_SkeletonCharLimit);

    const FString SystemPrompt = TEXT(
        "You are extracting a high-level narrative skeleton for a game context import. "
        "Return ONLY valid JSON. Do not include markdown. Preserve hierarchy and entity distinctions.");

    const FString Prompt = FString::Printf(TEXT(
        "Analyze this opening sample and return exactly this JSON shape:\n"
        "{\n"
        "  \"worldStructure\": \"\",\n"
        "  \"hierarchy\": \"\",\n"
        "  \"primaryEntities\": [],\n"
        "  \"tone\": \"\",\n"
        "  \"genre\": \"\"\n"
        "}\n\n"
        "Focus on hierarchy correctness: do not collapse distinct entities just because names are related.\n\n"
        "TEXT SAMPLE:\n%s"),
        *Sample);

    SendAIRequest(Prompt, SystemPrompt,
        [this, OnComplete](bool bSuccess, const FString& ResponseText)
        {
            TSharedPtr<FJsonObject> Skeleton;
            if (!bSuccess || !ParseJsonObject(ResponseText, Skeleton))
            {
                ShowImportError(bSuccess ? TEXT("Skeleton pass returned invalid JSON.") : ResponseText);
                OnComplete(nullptr);
                return;
            }

            if (!Skeleton->HasField(TEXT("worldStructure")) || !Skeleton->HasField(TEXT("hierarchy")))
            {
                ShowImportError(TEXT("Skeleton pass response was missing required fields."));
                OnComplete(nullptr);
                return;
            }

            UE_LOG(LogTemp, Log, TEXT("[NB] Skeleton complete"));
            OnComplete(Skeleton);
        });
}

// ============================================================================
// CHUNK EXTRACTION
// ============================================================================

void FNarrativeGameContextEditor::RunChunkExtraction(
    const FString& FullText,
    TSharedPtr<FJsonObject> Skeleton,
    TFunction<void(TArray<TSharedPtr<FJsonObject>>)> OnComplete)
{
    if (!Skeleton.IsValid())
    {
        ShowImportError(TEXT("Chunk extraction cannot start without a valid skeleton."));
        OnComplete({});
        return;
    }

    const TArray<FString> Chunks = SplitTextIntoChunks(FullText);
    if (Chunks.Num() == 0)
    {
        ShowImportError(TEXT("No text chunks were available for extraction."));
        OnComplete({});
        return;
    }

    // Tell the user what is actually about to be read, and roughly how long it takes,
    // BEFORE spending twenty minutes of rate-limited calls. The old behaviour logged a
    // truncation warning nobody saw and then reported "Import complete!", so a novel
    // could be 93% ignored while the UI claimed success.
    {
        const int64 CoveredChars =
            FMath::Min<int64>(FullText.Len(), (int64)Chunks.Num() * NB_ChunkCharLimit);
        const float CoveragePercent =
            FullText.Len() > 0 ? (100.0f * CoveredChars / FullText.Len()) : 100.0f;
        const int32 EstimatedMinutes =
            FMath::CeilToInt((Chunks.Num() * NB_ChunkDelaySeconds) / 60.0f);

        FString Body = FString::Printf(
            TEXT("Narrative Bridge - Import Scope\n\n")
            TEXT("Manuscript: %s characters\n")
            TEXT("Will read:  %s characters (%.0f%%) in %d pass(es)\n")
            TEXT("Estimated:  about %d minute(s), because requests are rate limited.\n\n"),
            *FString::FormatAsNumber(FullText.Len()),
            *FString::FormatAsNumber((int32)CoveredChars),
            CoveragePercent,
            Chunks.Num(),
            EstimatedMinutes);

        if (CoveragePercent < 99.5f)
        {
            Body += FString::Printf(
                TEXT("WARNING: this manuscript is longer than the %d-pass limit, so the\n")
                TEXT("last %.0f%% will NOT be read. Characters, places and lore that only\n")
                TEXT("appear later in the book will be missing from the result.\n\n")
                TEXT("Split the manuscript and import it in parts to cover all of it.\n\n"),
                NB_MaxImportChunks,
                100.0f - CoveragePercent);
        }

        Body += TEXT("Start the import?");

        UE_LOG(LogTemp, Log,
            TEXT("[NB] Import scope: %lld/%d chars (%.1f%%) across %d chunk(s)."),
            CoveredChars, FullText.Len(), CoveragePercent, Chunks.Num());

        if (FMessageDialog::Open(EAppMsgType::YesNo, FText::FromString(Body))
            != EAppReturnType::Yes)
        {
            OnComplete({});
            return;
        }
    }

    TSharedRef<TArray<TSharedPtr<FJsonObject>>> Results = MakeShared<TArray<TSharedPtr<FJsonObject>>>();
    TSharedRef<TArray<FString>> ChunkText = MakeShared<TArray<FString>>(Chunks);

    TSharedRef<TFunction<void(int32)>> ProcessChunk = MakeShared<TFunction<void(int32)>>();

    *ProcessChunk = [this, Skeleton, OnComplete, Results, ChunkText, ProcessChunk](int32 ChunkIndex)
    {
        if (ChunkIndex >= ChunkText->Num())
        {
            OnComplete(*Results);
            return;
        }

        const FString SkeletonJson = JsonObjectToString(Skeleton);

        const FString SystemPrompt = FString::Printf(TEXT(
            "You are extracting a permanent story bible from one excerpt of a longer "
            "manuscript. Many excerpts are processed and their results merged, so write "
            "every value as a durable fact about the world, never as a report about this "
            "excerpt.\n\n"
            "Use this skeleton to preserve hierarchy and avoid duplicate/confused entities:\n%s\n\n"
            "HARD RULES:\n"
            "1. NEVER refer to the excerpt. Do not write 'this chunk', 'this scene', "
            "'in this passage', 'the current story', 'implied by context', or 'not "
            "directly described'. A reader of the finished bible has not seen the excerpt.\n"
            "2. 'role' is a short noun phrase, at most 8 words. Example: 'Village drummer, "
            "Corlan's father'. Not a sentence, not a list of observations.\n"
            "3. 'personality' and 'speakingStyle' are at most 2 short sentences describing "
            "the person as they permanently are, not how they behaved in one moment.\n"
            "4. 'speakingStyle' must be a direct description of voice, ideally echoing the "
            "manuscript's own diction. Not analysis.\n"
            "5. 'setting' and 'keyLore' describe the WORLD. Only fill them when this "
            "excerpt reveals something permanent and new about it. If it only shows a "
            "passing scene or something you already expect to be recorded, return an "
            "EMPTY STRING for that field. Do not restate the same place or custom in "
            "different words -- repetition across excerpts is the main way this output "
            "gets ruined.\n"
            "6. Use each entity's most common canonical name. Prefer 'The Howe' "
            "consistently over 'Howe, The'. Never create a second entry for a name you "
            "can see in the skeleton.\n"
            "7. Do not invent an entry for an unnamed background figure. Only record a "
            "character who is named, or who is clearly recurring and important.\n"
            "8. Do not guess at family relationships. State a relationship only if the "
            "text says it plainly. Contradictory parentage across excerpts is worse than "
            "an empty field.\n"
            "9. 'pronunciation' should be a plain respelling (for example 'TIE-g') for "
            "any name whose spelling does not make its sound obvious to an English "
            "speaker. Fill it for every such name, not just some.\n\n"
            "Return ONLY valid JSON using the requested full context schema. Do not include markdown."),
            *SkeletonJson);

        const FString Prompt = FString::Printf(TEXT(
            "Extract a FULL narrative context JSON object from this excerpt.\n\n"
            "Return an EMPTY string or array for anything this excerpt does not "
            "establish. Empty is correct and expected -- a later excerpt will fill it. "
            "Padding a field with a restatement of something already known actively "
            "degrades the merged result.\n\n"
            "Include all top-level schema keys.\n\n"
            "SCHEMA:\n%s\n\n"
            "EXCERPT %d OF %d (do not mention this numbering in your output):\n%s"),
            *NB_ContextJsonSchema,
            ChunkIndex + 1,
            ChunkText->Num(),
            *(*ChunkText)[ChunkIndex]);

        SendAIRequest(Prompt, SystemPrompt,
            [this, OnComplete, Results, ChunkText, ProcessChunk, ChunkIndex](bool bSuccess, const FString& ResponseText)
            {
                TSharedPtr<FJsonObject> ChunkJson;
                if (!bSuccess || !ParseJsonObject(ResponseText, ChunkJson))
                {
                    ShowImportError(bSuccess
                        ? FString::Printf(TEXT("Chunk %d returned invalid JSON."), ChunkIndex + 1)
                        : ResponseText);
                    OnComplete({});
                    return;
                }

                Results->Add(ChunkJson);
                UE_LOG(LogTemp, Log, TEXT("[NB] Chunk %d/%d complete"), ChunkIndex + 1, ChunkText->Num());

                // Apply each chunk incrementally so progress is visible
                ApplyExtractionToContext(ChunkJson);

                // Rate limit when using the free worker (Gemini free tier: 5 RPM)
                const UNarrativeBridgeSettings* S = UNarrativeBridgeSettings::Get();
                const float Delay = (S && S->AIProvider == ENB_AIProvider::Worker) ? NB_ChunkDelaySeconds : 1.0f;

                FTSTicker::GetCoreTicker().AddTicker(
                    FTickerDelegate::CreateLambda([ProcessChunk, ChunkIndex](float)
                    {
                        (*ProcessChunk)(ChunkIndex + 1);
                        return false; // one-shot
                    }), Delay);
            });
    };

    (*ProcessChunk)(0);
}

// ============================================================================
// CONSOLIDATION
// ============================================================================

void FNarrativeGameContextEditor::RunConsolidation(
    const TArray<TSharedPtr<FJsonObject>>& ChunkResults,
    TFunction<void(TSharedPtr<FJsonObject>)> OnComplete)
{
    if (ChunkResults.Num() == 0)
    {
        OnComplete(nullptr);
        return;
    }

    // Start with a copy of the first chunk
    TSharedPtr<FJsonObject> FinalJson = MakeShared<FJsonObject>(*ChunkResults[0]);

    for (int32 i = 1; i < ChunkResults.Num(); ++i)
    {
        const TSharedPtr<FJsonObject>& Source = ChunkResults[i];
        if (!Source.IsValid())
        {
            continue;
        }

        // Merge string fields
        AppendStringFields(FinalJson, Source,
        {
            TEXT("gameTitle"),
            TEXT("genre"),
            TEXT("setting"),
            TEXT("keyLore"),
            TEXT("worldTone")
        });

        // Merge array fields
        AppendArrayFields(FinalJson, Source,
        {
            TEXT("characters"),
            TEXT("factions"),
            TEXT("glossary"),
            TEXT("locations"),
            TEXT("events"),
            TEXT("scenes")
        });
    }

    OnComplete(FinalJson);
}


// ============================================================================
// APPLY EXTRACTION TO CONTEXT
// ============================================================================

void FNarrativeGameContextEditor::ApplyExtractionToContext(TSharedPtr<FJsonObject> Data)
{
    if (!Context || !Data.IsValid())
    {
        return;
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("NarrativeGameContextEditor", "ApplyNarrativeExtraction", "Apply Narrative Extraction"));
    ApplyExtractionToContext_Internal(Context, Data);
    Context->MarkPackageDirty();
}

void FNarrativeGameContextEditor::ApplyExtractionToContext_Internal(
    UNarrativeGameContext* Target,
    TSharedPtr<FJsonObject> Data)
{
    if (!Target || !Data.IsValid())
    {
        return;
    }

    // Parse JSON into a temporary context, then merge into the real one.
    // This leverages FNarrativeContextMerger's deduplication and enrichment
    // logic so repeated chunks don't create duplicate entries.
    UNarrativeGameContext* Temp = NewObject<UNarrativeGameContext>(GetTransientPackage());
    PopulateContextFromJson(Temp, Data);
    FNarrativeContextMerger::Merge(Target, Temp);
}

void FNarrativeGameContextEditor::ImportChunked()
{
    ImportFromPDF();
}

// Forward-declare tab state accessors (defined below, near their respective tab spawners)
static FNB_TabState<FNB_EventEntry>& GetEventsTabState();
static FNB_TabState<FNB_SceneEntry>& GetScenesTabState();

void FNarrativeGameContextEditor::OnContextModified()
{
    if (Context)
    {
        Context->MarkPackageDirty();
    }

    // Refresh the live tab states so their raw entry pointers stay valid after the
    // backing array reallocates.
    //
    // Only when the storage could actually have moved, though. Refresh() clears the list
    // selection and tears down the details panel, and this function runs on EVERY field
    // commit -- including commits from other tabs. Refreshing unconditionally meant that
    // typing a description on the Events tab destroyed the very widget you were typing
    // into, from inside its own commit callback, so you had to re-select the event
    // before every single field edit.
    //
    // NeedsRefresh() compares the array's buffer address and length against what the tab
    // last built its pointers from. That bookkeeping lives on FNB_TabState rather than on
    // this toolkit on purpose: the tab states are shared statics, so a member counter here
    // would end up being compared against a different asset's array the moment a second
    // Game Context editor is opened.
    FNB_TabState<FNB_EventEntry>& EventsTab = GetEventsTabState();
    if (EventsTab.NeedsRefresh())
    {
        FNarrativeEditorTabBuilder<FNB_EventEntry>::Refresh(EventsTab);
    }

    FNB_TabState<FNB_SceneEntry>& ScenesTab = GetScenesTabState();
    if (ScenesTab.NeedsRefresh())
    {
        FNarrativeEditorTabBuilder<FNB_SceneEntry>::Refresh(ScenesTab);
    }
}

void FNarrativeGameContextEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::RegisterTabSpawners(InTabManager);

    InTabManager->RegisterTabSpawner("Overview",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnOverviewTab));

    InTabManager->RegisterTabSpawner("Characters",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnCharactersTab));

    InTabManager->RegisterTabSpawner("Locations",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnLocationsTab));

    InTabManager->RegisterTabSpawner("Events",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnEventsTab));

    InTabManager->RegisterTabSpawner("Scenes",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnScenesTab));

    InTabManager->RegisterTabSpawner("Factions",
    FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnFactionsTab));

    InTabManager->RegisterTabSpawner("Glossary",
        FOnSpawnTab::CreateSP(this, &FNarrativeGameContextEditor::SpawnGlossaryTab));
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnCharactersTab(const FSpawnTabArgs&)
{
    static FNB_TabState<FNB_CharacterEntry> Tab;
    Tab.Source = &Context->Characters;

    Tab.GetName = [](FNB_CharacterEntry* C)
    {
        return C->Name.ToString();
    };

    Tab.BuildDetails = [this](FNB_CharacterEntry* C)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Name")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([C]() { return FText::FromName(C->Name); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->Name = FName(*Txt.ToString()); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Role")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->Role); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->Role = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Personality")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->Personality); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->Personality = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Speaking Style")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->SpeakingStyle); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->SpeakingStyle = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Relationships")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->Relationships); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->Relationships = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Pronunciation")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->Pronunciation); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->Pronunciation = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("IPA")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([C]() { return FText::FromString(C->IPAPronunciation); })
            .OnTextCommitted_Lambda([this, C](const FText& Txt, ETextCommit::Type)
            { C->IPAPronunciation = Txt.ToString(); OnContextModified(); })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_CharacterEntry>::Refresh(Tab);

    return SNew(SDockTab)
    .Label(FText::FromString("Characters"))
    [
        FNarrativeEditorTabBuilder<FNB_CharacterEntry>::Build(Tab)
    ];
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnLocationsTab(const FSpawnTabArgs&)
{
    static FNB_TabState<FNB_LocationEntry> Tab;
    Tab.Source = &Context->Locations;

    Tab.GetName = [](FNB_LocationEntry* L)
    {
        return L->Name;
    };

    Tab.BuildDetails = [this](FNB_LocationEntry* L)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Name")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([L]() { return FText::FromString(L->Name); })
            .OnTextCommitted_Lambda([this, L](const FText& Txt, ETextCommit::Type)
            { L->Name = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Description")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([L]() { return FText::FromString(L->Description); })
            .OnTextCommitted_Lambda([this, L](const FText& Txt, ETextCommit::Type)
            { L->Description = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Mood")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([L]() { return FText::FromString(L->Mood); })
            .OnTextCommitted_Lambda([this, L](const FText& Txt, ETextCommit::Type)
            { L->Mood = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Key Features")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([L]() { return FText::FromString(L->KeyFeatures); })
            .OnTextCommitted_Lambda([this, L](const FText& Txt, ETextCommit::Type)
            { L->KeyFeatures = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Connected Characters")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([L]()
            {
                TArray<FString> Names;
                for (const FName& N : L->ConnectedCharacters) Names.Add(N.ToString());
                return FText::FromString(FString::Join(Names, TEXT(", ")));
            })
            .OnTextCommitted_Lambda([this, L](const FText& Txt, ETextCommit::Type)
            {
                L->ConnectedCharacters.Empty();
                TArray<FString> Parts;
                Txt.ToString().ParseIntoArray(Parts, TEXT(","));
                for (FString& P : Parts)
                {
                    P.TrimStartAndEndInline();
                    if (!P.IsEmpty()) L->ConnectedCharacters.Add(FName(*P));
                }
                OnContextModified();
            })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_LocationEntry>::Refresh(Tab);

    return SNew(SDockTab)
    .Label(FText::FromString("Locations"))
    [
        FNarrativeEditorTabBuilder<FNB_LocationEntry>::Build(Tab)
    ];
}

// Static accessor for the Events tab state so GenerateSceneFromSelectedEvent can read the selection.
static FNB_TabState<FNB_EventEntry>& GetEventsTabState()
{
    static FNB_TabState<FNB_EventEntry> Tab;
    return Tab;
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnEventsTab(const FSpawnTabArgs&)
{
    FNB_TabState<FNB_EventEntry>& Tab = GetEventsTabState();
    Tab.Source = &Context->Events;

    Tab.GetName = [](FNB_EventEntry* E)
    {
        return E->Title;
    };

    Tab.BuildDetails = [this](FNB_EventEntry* E)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Title")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([E]() { return FText::FromString(E->Title); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->Title = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Description")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([E]() { return FText::FromString(E->Description); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->Description = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Location")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([E]() { return FText::FromString(E->Location); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->Location = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Participants")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([E]()
            {
                TArray<FString> Names;
                for (const FName& N : E->Participants) Names.Add(N.ToString());
                return FText::FromString(FString::Join(Names, TEXT(", ")));
            })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            {
                E->Participants.Empty();
                TArray<FString> Parts;
                Txt.ToString().ParseIntoArray(Parts, TEXT(","));
                for (FString& P : Parts)
                {
                    P.TrimStartAndEndInline();
                    if (!P.IsEmpty()) E->Participants.Add(FName(*P));
                }
                OnContextModified();
            })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Trigger")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([E]() { return FText::FromString(E->Trigger); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->Trigger = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Consequences")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([E]() { return FText::FromString(E->Consequences); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->Consequences = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Sequence Order")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([E]() { return FText::AsNumber(E->SequenceOrder); })
            .OnTextCommitted_Lambda([this, E](const FText& Txt, ETextCommit::Type)
            { E->SequenceOrder = FCString::Atoi(*Txt.ToString()); OnContextModified(); })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_EventEntry>::Refresh(Tab);

    return SNew(SDockTab)
    .Label(FText::FromString("Events"))
    [
        SNew(SVerticalBox)

        // 🔥 Toolbar
        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SButton)
            .Text(FText::FromString("Generate Scene From Event"))
            .OnClicked_Lambda([this]()
            {
                GenerateSceneFromSelectedEvent();
                return FReply::Handled();
            })
        ]

        + SVerticalBox::Slot().FillHeight(1.f)
        [
            FNarrativeEditorTabBuilder<FNB_EventEntry>::Build(Tab)
        ]
    ];
}

static FNB_TabState<FNB_SceneEntry>& GetScenesTabState()
{
    static FNB_TabState<FNB_SceneEntry> Tab;
    return Tab;
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnScenesTab(const FSpawnTabArgs&)
{
    FNB_TabState<FNB_SceneEntry>& Tab = GetScenesTabState();
    Tab.Source = &Context->Scenes;

    Tab.GetName = [](FNB_SceneEntry* S)
    {
        return S->Title;
    };

    Tab.BuildDetails = [this](FNB_SceneEntry* S)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Title")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Title); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Title = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Location")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Location); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Location = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Participants")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([S]()
            {
                TArray<FString> Names;
                for (const FName& N : S->Participants) Names.Add(N.ToString());
                return FText::FromString(FString::Join(Names, TEXT(", ")));
            })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            {
                S->Participants.Empty();
                TArray<FString> Parts;
                Txt.ToString().ParseIntoArray(Parts, TEXT(","));
                for (FString& P : Parts)
                {
                    P.TrimStartAndEndInline();
                    if (!P.IsEmpty()) S->Participants.Add(FName(*P));
                }
                OnContextModified();
            })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Setup")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Setup); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Setup = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Conflict")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Conflict); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Conflict = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Resolution")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Resolution); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Resolution = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Dialogue Hooks")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->DialogueHooks); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->DialogueHooks = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Tone")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->Tone); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->Tone = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Gameplay Hooks")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([S]() { return FText::FromString(S->GameplayHooks); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->GameplayHooks = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Sequence Order")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([S]() { return FText::AsNumber(S->SequenceOrder); })
            .OnTextCommitted_Lambda([this, S](const FText& Txt, ETextCommit::Type)
            { S->SequenceOrder = FCString::Atoi(*Txt.ToString()); OnContextModified(); })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_SceneEntry>::Refresh(Tab);

    return SNew(SDockTab)
    .Label(FText::FromString("Scenes"))
    [
        SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight()
        [
            SNew(SButton)
            .Text(FText::FromString("AI Scene"))
            .OnClicked_Lambda([this]()
            {
                GenerateSceneFromContext();
                return FReply::Handled();
            })
        ]

        + SVerticalBox::Slot().FillHeight(1.f)
        [
            FNarrativeEditorTabBuilder<FNB_SceneEntry>::Build(Tab)
        ]
    ];
}


TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnFactionsTab(const FSpawnTabArgs&)
{
    static FNB_TabState<FNB_FactionEntry> Tab;

    Tab.Source = &Context->Factions;

    Tab.GetName = [](FNB_FactionEntry* F)
    {
        return F->Name.ToString();
    };

    Tab.BuildDetails = [this](FNB_FactionEntry* F)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Name")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([F]() { return FText::FromName(F->Name); })
            .OnTextCommitted_Lambda([this, F](const FText& Txt, ETextCommit::Type)
            { F->Name = FName(*Txt.ToString()); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Description")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([F]() { return FText::FromString(F->Description); })
            .OnTextCommitted_Lambda([this, F](const FText& Txt, ETextCommit::Type)
            { F->Description = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Alignment")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([F]() { return FText::FromString(F->Alignment); })
            .OnTextCommitted_Lambda([this, F](const FText& Txt, ETextCommit::Type)
            { F->Alignment = Txt.ToString(); OnContextModified(); })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_FactionEntry>::Refresh(Tab);

    return SNew(SDockTab)
    [
        FNarrativeEditorTabBuilder<FNB_FactionEntry>::Build(Tab)
    ];
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnGlossaryTab(const FSpawnTabArgs&)
{
    static FNB_TabState<FNB_GlossaryEntry> Tab;
    Tab.Source = &Context->Glossary;

    Tab.GetName = [](FNB_GlossaryEntry* G)
    {
        return G->Term;
    };

    Tab.BuildDetails = [this](FNB_GlossaryEntry* G)
    {
        return SNew(SScrollBox)

        + SScrollBox::Slot()[ SNew(SVerticalBox)

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Term")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([G]() { return FText::FromString(G->Term); })
            .OnTextCommitted_Lambda([this, G](const FText& Txt, ETextCommit::Type)
            { G->Term = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Definition")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SMultiLineEditableTextBox)
            .Text_Lambda([G]() { return FText::FromString(G->Definition); })
            .OnTextCommitted_Lambda([this, G](const FText& Txt, ETextCommit::Type)
            { G->Definition = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("Pronunciation")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([G]() { return FText::FromString(G->Pronunciation); })
            .OnTextCommitted_Lambda([this, G](const FText& Txt, ETextCommit::Type)
            { G->Pronunciation = Txt.ToString(); OnContextModified(); })
        ]

        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [ SNew(STextBlock).Text(FText::FromString("IPA")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9)) ]
        + SVerticalBox::Slot().AutoHeight().Padding(4)
        [
            SNew(SEditableTextBox)
            .Text_Lambda([G]() { return FText::FromString(G->IPAPronunciation); })
            .OnTextCommitted_Lambda([this, G](const FText& Txt, ETextCommit::Type)
            { G->IPAPronunciation = Txt.ToString(); OnContextModified(); })
        ]
        ];
    };

    FNarrativeEditorTabBuilder<FNB_GlossaryEntry>::Refresh(Tab);

    return SNew(SDockTab)
    .Label(FText::FromString("Glossary"))
    [
        FNarrativeEditorTabBuilder<FNB_GlossaryEntry>::Build(Tab)
    ];
}

void FNarrativeGameContextEditor::GenerateSceneFromSelectedEvent()
{
    if (!Context || Context->Events.Num() == 0)
    {
        FMessageDialog::Open(EAppMsgType::Ok,
            FText::FromString("No events available. Import or create events first."));
        return;
    }

    // Use selected event from the Events tab
    FNB_TabState<FNB_EventEntry>& Tab = GetEventsTabState();
    if (!Tab.Selected.IsValid() || !Tab.Selected->Data)
    {
        FMessageDialog::Open(EAppMsgType::Ok,
            FText::FromString("Please select an event in the Events tab first."));
        return;
    }

    const FNB_EventEntry& Event = *Tab.Selected->Data;

    FString ContextSummary = BuildContextSummary();

    TArray<FString> ParticipantNames;
    for (const FName& N : Event.Participants) ParticipantNames.Add(N.ToString());

    FString Prompt = FString::Printf(TEXT(
        "Using this world context:\n%s\n\n"
        "Create a dramatic scene based on this event:\n\n"
        "Title: %s\n"
        "Description: %s\n"
        "Location: %s\n"
        "Participants: %s\n\n"
        "Return ONLY valid JSON with this structure:\n"
        "{\"title\":\"\",\"location\":\"\",\"participants\":[],\"setup\":\"\","
        "\"conflict\":\"\",\"resolution\":\"\",\"dialogueHooks\":\"\","
        "\"tone\":\"\",\"gameplayHooks\":\"\"}"),
        *ContextSummary,
        *Event.Title,
        *Event.Description,
        *Event.Location,
        *FString::Join(ParticipantNames, TEXT(", ")));

    SendAIRequest(Prompt,
        TEXT("You are creating a dramatic scene for a narrative game. "
             "Return ONLY valid JSON. No markdown. Populate all fields with rich detail."),
        [this](bool bOk, const FString& Text)
        {
            if (!bOk)
            {
                ShowImportError(Text);
                return;
            }

            TSharedPtr<FJsonObject> Json;
            if (!ParseJsonObject(Text, Json))
            {
                ShowImportError(TEXT("Scene generation returned invalid JSON."));
                return;
            }

            FNB_SceneEntry Scene;
            FString Error;
            if (!TryBuildSceneFromJson(Json, Scene, Error))
            {
                ShowImportError(FString::Printf(TEXT("Could not build scene: %s"), *Error));
                return;
            }

            Context->Scenes.Add(Scene);
            Context->MarkPackageDirty();
            OnContextModified();

            FNotificationInfo Info(FText::FromString(
                FString::Printf(TEXT("Scene '%s' created!"), *Scene.Title)));
            Info.ExpireDuration = 4.f;
            FSlateNotificationManager::Get().AddNotification(Info);
        });
}

FText FNarrativeGameContextEditor::GetWorldToneDisplayName(ENB_WorldTone Tone)
{
    if (const UEnum* ToneEnum = StaticEnum<ENB_WorldTone>())
    {
        return ToneEnum->GetDisplayNameTextByValue(static_cast<int64>(Tone));
    }
    return FText::GetEmpty();
}

TSharedRef<SDockTab> FNarrativeGameContextEditor::SpawnOverviewTab(const FSpawnTabArgs&)
{
    if (!Context)
    {
        return SNew(SDockTab)[ SNew(SBox) ];
    }

    // Local helpers matching the styling used by the other tabs.
    auto Heading = [](const FString& Text)
    {
        return SNew(STextBlock)
            .Text(FText::FromString(Text))
            .Font(FCoreStyle::GetDefaultFontStyle("Bold", 9));
    };

    auto Hint = [](const FString& Text)
    {
        return SNew(STextBlock)
            .Text(FText::FromString(Text))
            .AutoWrapText(true)
            .ColorAndOpacity(FSlateColor::UseSubduedForeground());
    };

    return SNew(SDockTab)
    .Label(FText::FromString(TEXT("Overview")))
    [
        SNew(SScrollBox)
        + SScrollBox::Slot().Padding(8)
        [
            SNew(SVerticalBox)

            // ---------------- Global flag ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SCheckBox)
                .IsChecked_Lambda([this]()
                {
                    return Context->bIsGlobal ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
                })
                .OnCheckStateChanged_Lambda([this](ECheckBoxState NewState)
                {
                    Context->bIsGlobal = (NewState == ECheckBoxState::Checked);
                    OnContextModified();
                })
                [
                    SNew(STextBlock).Text(FText::FromString(
                        TEXT("Use this as the global game context")))
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(24, 0, 4, 8)
            [
                Hint(TEXT("The AI Conversation, Quest and Bark tabs pick this context "
                          "automatically. Mark exactly one asset as global."))
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(4) [ SNew(SSeparator) ]

            // ---------------- Game title ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4) [ Heading(TEXT("Game Title")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SEditableTextBox)
                .Text_Lambda([this]() { return FText::FromString(Context->GameTitle); })
                .HintText(FText::FromString(TEXT("The Sky Bridge")))
                .OnTextCommitted_Lambda([this](const FText& Txt, ETextCommit::Type)
                {
                    Context->GameTitle = Txt.ToString();
                    OnContextModified();
                })
            ]

            // ---------------- Genre ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4) [ Heading(TEXT("Genre")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SEditableTextBox)
                .Text_Lambda([this]() { return FText::FromString(Context->Genre); })
                .HintText(FText::FromString(TEXT("Steampunk spy thriller")))
                .OnTextCommitted_Lambda([this](const FText& Txt, ETextCommit::Type)
                {
                    Context->Genre = Txt.ToString();
                    OnContextModified();
                })
            ]

            // ---------------- World tone ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4) [ Heading(TEXT("World Tone")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SComboBox<TSharedPtr<ENB_WorldTone>>)
                .OptionsSource(&WorldToneOptions)
                .OnGenerateWidget_Lambda([](TSharedPtr<ENB_WorldTone> Item)
                {
                    return SNew(STextBlock)
                        .Text(Item.IsValid() ? GetWorldToneDisplayName(*Item) : FText::GetEmpty());
                })
                .OnSelectionChanged_Lambda([this](TSharedPtr<ENB_WorldTone> NewValue, ESelectInfo::Type)
                {
                    if (NewValue.IsValid())
                    {
                        Context->WorldTone = *NewValue;
                        OnContextModified();
                    }
                })
                [
                    SNew(STextBlock)
                    .Text_Lambda([this]() { return GetWorldToneDisplayName(Context->WorldTone); })
                ]
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(4, 0, 4, 8)
            [
                Hint(TEXT("Steers the voice of generated dialogue."))
            ]

            + SVerticalBox::Slot().AutoHeight().Padding(4) [ SNew(SSeparator) ]

            // ---------------- Setting ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4) [ Heading(TEXT("Setting")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(4, 0, 4, 4)
            [
                Hint(TEXT("Write from inside the world, not about it. Sensory and specific "
                          "beats analytical -- this text goes straight into the AI prompt."))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SBox).MinDesiredHeight(120.f)
                [
                    SNew(SMultiLineEditableTextBox)
                    .Text_Lambda([this]() { return FText::FromString(Context->Setting); })
                    .AutoWrapText(true)
                    .OnTextCommitted_Lambda([this](const FText& Txt, ETextCommit::Type)
                    {
                        Context->Setting = Txt.ToString();
                        OnContextModified();
                    })
                ]
            ]

            // ---------------- Key lore ----------------
            + SVerticalBox::Slot().AutoHeight().Padding(4) [ Heading(TEXT("Key Lore")) ]
            + SVerticalBox::Slot().AutoHeight().Padding(4, 0, 4, 4)
            [
                Hint(TEXT("What everyone in this world already knows -- stated the way its "
                          "inhabitants would state it."))
            ]
            + SVerticalBox::Slot().AutoHeight().Padding(4)
            [
                SNew(SBox).MinDesiredHeight(160.f)
                [
                    SNew(SMultiLineEditableTextBox)
                    .Text_Lambda([this]() { return FText::FromString(Context->KeyLore); })
                    .AutoWrapText(true)
                    .OnTextCommitted_Lambda([this](const FText& Txt, ETextCommit::Type)
                    {
                        Context->KeyLore = Txt.ToString();
                        OnContextModified();
                    })
                ]
            ]
        ]
    ];
}

void FNarrativeGameContextEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
    FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);

    TabManager->UnregisterTabSpawner("Overview");
    TabManager->UnregisterTabSpawner("Characters");
    TabManager->UnregisterTabSpawner("Locations");
    TabManager->UnregisterTabSpawner("Events");
    TabManager->UnregisterTabSpawner("Scenes");
    TabManager->UnregisterTabSpawner("Factions");
    TabManager->UnregisterTabSpawner("Glossary");
}


void FNarrativeGameContextEditor::MergeFromAsset()
{
    if (!Context)
    {
        return;
    }

    // Open an asset picker for UNarrativeGameContext
    FContentBrowserModule& ContentBrowserModule =
        FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");

    FAssetPickerConfig PickerConfig;
    PickerConfig.Filter.ClassPaths.Add(UNarrativeGameContext::StaticClass()->GetClassPathName());
    PickerConfig.SelectionMode = ESelectionMode::Single;
    PickerConfig.bAllowNullSelection = false;
    PickerConfig.InitialAssetViewType = EAssetViewType::List;

    TSharedPtr<SWindow> PickerWindow;
    UNarrativeGameContext* Selected = nullptr;

    PickerConfig.OnAssetSelected = FOnAssetSelected::CreateLambda(
        [&Selected, &PickerWindow](const FAssetData& AssetData)
        {
            Selected = Cast<UNarrativeGameContext>(AssetData.GetAsset());
            if (PickerWindow.IsValid())
            {
                PickerWindow->RequestDestroyWindow();
            }
        });

    PickerWindow = SNew(SWindow)
        .Title(FText::FromString("Select Context to Merge"))
        .ClientSize(FVector2D(600, 400))
        .SupportsMinimize(false)
        .SupportsMaximize(false)
        [
            ContentBrowserModule.Get().CreateAssetPicker(PickerConfig)
        ];

    GEditor->EditorAddModalWindow(PickerWindow.ToSharedRef());

    if (!Selected || Selected == Context)
    {
        return;
    }

    const FScopedTransaction Transaction(
        NSLOCTEXT("NarrativeGameContextEditor", "MergeContext", "Merge Narrative Context"));
    Context->Modify();
    FNarrativeContextMerger::Merge(Context, Selected);
    Context->MarkPackageDirty();
    OnContextModified();

    FNotificationInfo Info(FText::FromString(
        FString::Printf(TEXT("Merged from '%s'"), *Selected->GetName())));
    Info.ExpireDuration = 4.0f;
    FSlateNotificationManager::Get().AddNotification(Info);
}
