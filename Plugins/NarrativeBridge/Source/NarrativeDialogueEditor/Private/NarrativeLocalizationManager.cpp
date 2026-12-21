// Copyright Jacob Siler. All rights reserved.

#include "NarrativeLocalizationManager.h"
#include "NarrativeBridgeSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Internationalization/StringTable.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Async/Async.h"

// ── CSV Helpers ──────────────────────────────────────────────────────────────

static FString EscapeCSV(const FString& In)
{
	FString Out = In;
	Out.ReplaceInline(TEXT("\r\n"), TEXT("\\n"));
	Out.ReplaceInline(TEXT("\n"), TEXT("\\n"));
	Out.ReplaceInline(TEXT("\""), TEXT("\"\""));
	return TEXT("\"") + Out + TEXT("\"");
}

static FString UnescapeCSV(const FString& In)
{
	FString Out = In;
	// Strip surrounding quotes
	if (Out.StartsWith(TEXT("\"")) && Out.EndsWith(TEXT("\"")))
	{
		Out = Out.Mid(1, Out.Len() - 2);
	}
	Out.ReplaceInline(TEXT("\"\""), TEXT("\""));
	Out.ReplaceInline(TEXT("\\n"), TEXT("\n"));
	return Out;
}

/** Parse a CSV line respecting quoted fields. */
static TArray<FString> ParseCSVLine(const FString& Line)
{
	TArray<FString> Fields;
	FString Current;
	bool bInQuotes = false;

	for (int32 i = 0; i < Line.Len(); i++)
	{
		const TCHAR C = Line[i];
		if (C == TEXT('"'))
		{
			if (bInQuotes && i + 1 < Line.Len() && Line[i + 1] == TEXT('"'))
			{
				Current += TEXT('"');
				i++; // skip escaped quote
			}
			else
			{
				bInQuotes = !bInQuotes;
			}
		}
		else if (C == TEXT(',') && !bInQuotes)
		{
			Fields.Add(Current);
			Current.Empty();
		}
		else
		{
			Current += C;
		}
	}
	Fields.Add(Current);
	return Fields;
}

// ── Asset Discovery ──────────────────────────────────────────────────────────

template<typename T>
static TArray<T*> FindAllAssetsOfClass()
{
	TArray<T*> Result;
	FAssetRegistryModule& ARM =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Assets;
	ARM.Get().GetAssetsByClass(T::StaticClass()->GetClassPathName(), Assets, true);
	for (const FAssetData& A : Assets)
	{
		if (T* Obj = Cast<T>(A.GetAsset()))
			Result.Add(Obj);
	}
	return Result;
}

// ── GatherAllText ────────────────────────────────────────────────────────────

TArray<FNarrativeLocalizationManager::FLocRow>
FNarrativeLocalizationManager::GatherAllText()
{
	TArray<FLocRow> Rows;

	// Conversations
	for (UConversationAsset* Conv : FindAllAssetsOfClass<UConversationAsset>())
	{
		const FString AssetName = Conv->GetName();
		for (int32 pi = 0; pi < Conv->Pages.Num(); pi++)
		{
			const FNB_DialoguePage& Page = Conv->Pages[pi];
			const FString PageStr = Page.PageId.ToString();

			// Lines
			for (int32 li = 0; li < Page.Lines.Num(); li++)
			{
				const FNB_DialogueLine& Line = Page.Lines[li];
				if (Line.Text.IsEmpty()) continue;

				FLocRow Row;
				Row.Key = FString::Printf(TEXT("CONV_%s_%s_%03d"), *AssetName, *PageStr, li);
				Row.AssetName = AssetName;
				Row.Speaker = Line.Speaker.ToString();
				Row.SourceText = Line.Text.ToString();
				Row.Context = FString::Printf(TEXT("Page: %s, Line %d"), *PageStr, li);
				Rows.Add(Row);
			}

			// Choices
			for (int32 ci = 0; ci < Page.Choices.Num(); ci++)
			{
				const FNB_DialogueChoice& Choice = Page.Choices[ci];
				if (Choice.Text.IsEmpty()) continue;

				FLocRow Row;
				Row.Key = FString::Printf(TEXT("CONV_%s_%s_Choice_%03d"), *AssetName, *PageStr, ci);
				Row.AssetName = AssetName;
				Row.Speaker = TEXT("(Player Choice)");
				Row.SourceText = Choice.Text.ToString();
				// Include goto target for translator context
				const FString* Goto = Choice.Tags.Find(FName("goto"));
				Row.Context = Goto
					? FString::Printf(TEXT("Choice on page %s → %s"), *PageStr, **Goto)
					: FString::Printf(TEXT("Choice on page %s"), *PageStr);
				Rows.Add(Row);
			}
		}
	}

	// Bark sets
	for (UBarkSet* Set : FindAllAssetsOfClass<UBarkSet>())
	{
		const FString AssetName = Set->GetName();
		for (int32 i = 0; i < Set->Entries.Num(); i++)
		{
			const FNB_BarkEntry& Entry = Set->Entries[i];
			if (Entry.Text.IsEmpty()) continue;

			FLocRow Row;
			Row.Key = FString::Printf(TEXT("BARK_%s_%03d"), *AssetName, i);
			Row.AssetName = AssetName;
			Row.Speaker = Set->Speaker.ToString();
			Row.SourceText = Entry.Text.ToString();
			Row.Context = FString::Printf(TEXT("Bark entry %d (priority %d)"), i, Entry.Priority);
			Rows.Add(Row);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Gathered %d localisable text entries."), Rows.Num());
	return Rows;
}

// ── ExportToCSV ──────────────────────────────────────────────────────────────

bool FNarrativeLocalizationManager::ExportToCSV(
	const TArray<FLocRow>& Rows, const FString& FilePath)
{
	FString CSV;
	CSV += TEXT("Key,AssetName,Speaker,SourceText,Translation,Context\n");

	for (const FLocRow& R : Rows)
	{
		CSV += EscapeCSV(R.Key) + TEXT(",")
			 + EscapeCSV(R.AssetName) + TEXT(",")
			 + EscapeCSV(R.Speaker) + TEXT(",")
			 + EscapeCSV(R.SourceText) + TEXT(",")
			 + EscapeCSV(R.Translation) + TEXT(",")
			 + EscapeCSV(R.Context) + TEXT("\n");
	}

	if (!FFileHelper::SaveStringToFile(CSV, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] Failed to write CSV: %s"), *FilePath);
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Exported %d rows to %s"), Rows.Num(), *FilePath);
	return true;
}

// ── ImportFromCSV ────────────────────────────────────────────────────────────

TArray<FNarrativeLocalizationManager::FLocRow>
FNarrativeLocalizationManager::ImportFromCSV(const FString& FilePath)
{
	TArray<FLocRow> Rows;
	FString FileContent;
	if (!FFileHelper::LoadFileToString(FileContent, *FilePath))
	{
		UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] Failed to read CSV: %s"), *FilePath);
		return Rows;
	}

	TArray<FString> Lines;
	FileContent.ParseIntoArrayLines(Lines);

	// Skip header row
	for (int32 i = 1; i < Lines.Num(); i++)
	{
		if (Lines[i].TrimStartAndEnd().IsEmpty()) continue;

		TArray<FString> Fields = ParseCSVLine(Lines[i]);
		if (Fields.Num() < 5) continue;

		FLocRow Row;
		Row.Key         = UnescapeCSV(Fields[0]);
		Row.AssetName   = UnescapeCSV(Fields[1]);
		Row.Speaker     = UnescapeCSV(Fields[2]);
		Row.SourceText  = UnescapeCSV(Fields[3]);
		Row.Translation = UnescapeCSV(Fields[4]);
		if (Fields.Num() > 5)
			Row.Context = UnescapeCSV(Fields[5]);
		Rows.Add(Row);
	}

	UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Imported %d rows from %s"), Rows.Num(), *FilePath);
	return Rows;
}

// ── AI Translation ───────────────────────────────────────────────────────────

void FNarrativeLocalizationManager::AITranslate(
	const TArray<FLocRow>& Rows,
	const FString& TargetLang,
	TFunction<void(TArray<FLocRow>)> OnComplete)
{
	if (Rows.Num() == 0)
	{
		OnComplete({});
		return;
	}

	// Split into batches of 40 to stay within token limits
	const int32 BatchSize = 40;
	TSharedPtr<TArray<FLocRow>> AllRows = MakeShared<TArray<FLocRow>>(Rows);
	TSharedPtr<int32> BatchIndex = MakeShared<int32>(0);

	// Recursive lambda to process batches sequentially
	TSharedPtr<TFunction<void()>> ProcessNext = MakeShared<TFunction<void()>>();
	*ProcessNext = [AllRows, BatchIndex, BatchSize, TargetLang, OnComplete, ProcessNext]()
	{
		const int32 Start = *BatchIndex * BatchSize;
		if (Start >= AllRows->Num())
		{
			// All batches done
			OnComplete(*AllRows);
			return;
		}

		const int32 End = FMath::Min(Start + BatchSize, AllRows->Num());
		TArray<FLocRow> Batch;
		for (int32 i = Start; i < End; i++)
			Batch.Add((*AllRows)[i]);

		SendTranslationBatch(Batch, TargetLang,
			[AllRows, BatchIndex, BatchSize, Start, End, ProcessNext](TArray<FString> Translations)
		{
			// Apply translations back to the master array
			for (int32 i = 0; i < Translations.Num() && (Start + i) < AllRows->Num(); i++)
			{
				(*AllRows)[Start + i].Translation = Translations[i];
			}

			(*BatchIndex)++;

			// Process next batch on game thread
			AsyncTask(ENamedThreads::GameThread, [ProcessNext]()
			{
				(*ProcessNext)();
			});
		});
	};

	(*ProcessNext)();
}

void FNarrativeLocalizationManager::SendTranslationBatch(
	const TArray<FLocRow>& Batch,
	const FString& TargetLang,
	TFunction<void(TArray<FString>)> OnBatchDone)
{
	// Build the prompt with numbered source lines
	FString LinesBlock;
	for (int32 i = 0; i < Batch.Num(); i++)
	{
		LinesBlock += FString::Printf(TEXT("[%d] %s: \"%s\"\n"),
			i, *Batch[i].Speaker, *Batch[i].SourceText);
	}

	const FString SystemPrompt = FString::Printf(
		TEXT("You are a professional video game localizer translating dialogue into %s.\n\n"
			 "RULES:\n"
			 "- Translate each line naturally for %s-speaking players.\n"
			 "- Preserve the character's personality, tone, and intent.\n"
			 "- Keep proper nouns, item names, and game-specific terms as-is unless "
			 "  they have established translations in %s.\n"
			 "- Preserve any formatting, punctuation style, and emphasis.\n"
			 "- Return ONLY a JSON array of strings, one translation per input line.\n"
			 "- The array must have exactly %d elements.\n"
			 "- Do NOT include the speaker name — translate only the dialogue text.\n\n"
			 "Example input:\n"
			 "[0] Guard: \"Halt! Who goes there?\"\n"
			 "[1] Player: \"Just a traveler.\"\n\n"
			 "Example output (French):\n"
			 "[\"Halte ! Qui va là ?\", \"Je ne suis qu'un voyageur.\"]"),
		*TargetLang, *TargetLang, *TargetLang, Batch.Num());

	const FString Prompt = FString::Printf(
		TEXT("Translate the following %d dialogue lines into %s:\n\n%s"),
		Batch.Num(), *TargetLang, *LinesBlock);

	// Build request JSON (same format as SConversationAIWidget)
	const UNarrativeBridgeSettings* Settings = UNarrativeBridgeSettings::Get();

	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetStringField(TEXT("prompt"), Prompt);
	Root->SetStringField(TEXT("systemInstruction"), SystemPrompt);

	TSharedPtr<FJsonObject> Config = MakeShared<FJsonObject>();
	Config->SetNumberField(TEXT("temperature"), 0.3);  // Low temperature for faithful translation
	Config->SetNumberField(TEXT("maxOutputTokens"), 8192);
	Root->SetObjectField(TEXT("config"), Config);

	FString Body;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
	FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);

	FString URL = Settings->AIWorkerURL;
	if (URL.IsEmpty())
		URL = TEXT("https://twilight-dew-e570.jacobdsiler.workers.dev/gemini");

	// Keys live in per-user editor settings, not DefaultGame.ini.
	FString Key = UNarrativeBridgeUserSettings::GetEffectiveWorkerKey();

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetURL(URL);
	Req->SetVerb(TEXT("POST"));
	Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Req->SetHeader(TEXT("X-NarrativeBridge-Key"), Key);
	Req->SetContentAsString(Body);
	Req->SetTimeout(60.0f);

	const int32 ExpectedCount = Batch.Num();

	Req->OnProcessRequestComplete().BindLambda(
		[OnBatchDone, ExpectedCount](FHttpRequestPtr, FHttpResponsePtr Response, bool bSuccess)
	{
		TArray<FString> Translations;

		if (!bSuccess || !Response.IsValid() || Response->GetResponseCode() != 200)
		{
			UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] AI translation request failed (HTTP %d)"),
				Response.IsValid() ? Response->GetResponseCode() : 0);
			// Return empty strings so the batch isn't lost
			Translations.SetNum(ExpectedCount);
			AsyncTask(ENamedThreads::GameThread, [OnBatchDone, Translations]() { OnBatchDone(Translations); });
			return;
		}

		// Parse response — expects { "text": "[\"...\", \"...\"]" }
		TSharedPtr<FJsonObject> RespJson;
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
		if (!FJsonSerializer::Deserialize(Reader, RespJson))
		{
			UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] Failed to parse AI response JSON"));
			Translations.SetNum(ExpectedCount);
			AsyncTask(ENamedThreads::GameThread, [OnBatchDone, Translations]() { OnBatchDone(Translations); });
			return;
		}

		FString TextContent;
		if (!RespJson->TryGetStringField(TEXT("text"), TextContent))
		{
			UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] AI response missing 'text' field"));
			Translations.SetNum(ExpectedCount);
			AsyncTask(ENamedThreads::GameThread, [OnBatchDone, Translations]() { OnBatchDone(Translations); });
			return;
		}

		// Strip markdown code fences if present
		TextContent.TrimStartAndEndInline();
		if (TextContent.StartsWith(TEXT("```")))
		{
			int32 FirstNewline = TextContent.Find(TEXT("\n"));
			if (FirstNewline != INDEX_NONE)
				TextContent = TextContent.Mid(FirstNewline + 1);
			if (TextContent.EndsWith(TEXT("```")))
				TextContent = TextContent.Left(TextContent.Len() - 3);
			TextContent.TrimStartAndEndInline();
		}

		// Parse the JSON array of translation strings
		TSharedPtr<FJsonValue> ArrayValue;
		TSharedRef<TJsonReader<>> ArrayReader = TJsonReaderFactory<>::Create(TextContent);
		if (FJsonSerializer::Deserialize(ArrayReader, ArrayValue) && ArrayValue.IsValid())
		{
			const TArray<TSharedPtr<FJsonValue>>* Arr;
			if (ArrayValue->TryGetArray(Arr))
			{
				for (const auto& V : *Arr)
				{
					FString S;
					V->TryGetString(S);
					Translations.Add(S);
				}
			}
		}

		if (Translations.Num() != ExpectedCount)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[NarrativeLoc] AI returned %d translations, expected %d. Padding with empty strings."),
				Translations.Num(), ExpectedCount);
			Translations.SetNum(ExpectedCount);
		}

		UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Translated batch of %d entries."), Translations.Num());
		AsyncTask(ENamedThreads::GameThread, [OnBatchDone, Translations]() { OnBatchDone(Translations); });
	});

	Req->ProcessRequest();
}

// ── ApplyTranslations ────────────────────────────────────────────────────────

int32 FNarrativeLocalizationManager::ApplyTranslations(
	const TArray<FLocRow>& Rows, const FString& CultureId)
{
	// Build a lookup of Key → Translation
	TMap<FString, FString> TranslationMap;
	for (const FLocRow& R : Rows)
	{
		if (!R.Translation.IsEmpty())
			TranslationMap.Add(R.Key, R.Translation);
	}

	if (TranslationMap.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NarrativeLoc] No translations to apply."));
		return 0;
	}

	// Ensure the NarrativeBridge string table exists for this culture
	// UE5 string tables are typically stored as .csv files under Content/Localization/
	const FString TableName = TEXT("NarrativeBridge");
	const FString TablePath = FString::Printf(TEXT("/Game/Localization/%s/%s"),
		*CultureId, *TableName);

	// Write a .csv string table file that UE can load
	const FString CSVPath = FPaths::ProjectContentDir() /
		TEXT("Localization") / CultureId / (TableName + TEXT(".csv"));

	// Load existing entries if the file already exists
	TMap<FString, FString> ExistingEntries;
	{
		FString Existing;
		if (FFileHelper::LoadFileToString(Existing, *CSVPath))
		{
			TArray<FString> Lines;
			Existing.ParseIntoArrayLines(Lines);
			for (int32 i = 1; i < Lines.Num(); i++)
			{
				TArray<FString> Fields = ParseCSVLine(Lines[i]);
				if (Fields.Num() >= 2)
					ExistingEntries.Add(UnescapeCSV(Fields[0]), UnescapeCSV(Fields[1]));
			}
		}
	}

	// Merge new translations
	int32 Count = 0;
	for (const auto& KV : TranslationMap)
	{
		ExistingEntries.Add(KV.Key, KV.Value);
		Count++;
	}

	// Write the string table CSV (UE format: Key,SourceString)
	FString TableCSV = TEXT("Key,SourceString\n");
	for (const auto& KV : ExistingEntries)
	{
		TableCSV += EscapeCSV(KV.Key) + TEXT(",") + EscapeCSV(KV.Value) + TEXT("\n");
	}

	// Ensure directory exists
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(CSVPath), true);

	if (!FFileHelper::SaveStringToFile(TableCSV, *CSVPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Error, TEXT("[NarrativeLoc] Failed to write string table: %s"), *CSVPath);
		return 0;
	}

	UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Wrote %d entries to string table: %s"), Count, *CSVPath);

	// Now assign LocalizationKeys to the actual assets
	AssignAllLocalizationKeys();

	return Count;
}

// ── AssignAllLocalizationKeys ────────────────────────────────────────────────

int32 FNarrativeLocalizationManager::AssignAllLocalizationKeys()
{
	int32 Total = 0;

	for (UConversationAsset* Conv : FindAllAssetsOfClass<UConversationAsset>())
	{
		const FString AssetName = Conv->GetName();
		bool bModified = false;

		for (int32 pi = 0; pi < Conv->Pages.Num(); pi++)
		{
			FNB_DialoguePage& Page = Conv->Pages[pi];
			const FString PageStr = Page.PageId.ToString();

			for (int32 li = 0; li < Page.Lines.Num(); li++)
			{
				FNB_DialogueLine& Line = Page.Lines[li];
				if (Line.Text.IsEmpty()) continue;

				FString NewKey = FString::Printf(TEXT("CONV_%s_%s_%03d"), *AssetName, *PageStr, li);
				if (Line.LocalizationKey != NewKey)
				{
					Line.LocalizationKey = NewKey;
					bModified = true;
					Total++;
				}
			}

			for (int32 ci = 0; ci < Page.Choices.Num(); ci++)
			{
				FNB_DialogueChoice& Choice = Page.Choices[ci];
				if (Choice.Text.IsEmpty()) continue;

				FString NewKey = FString::Printf(TEXT("CONV_%s_%s_Choice_%03d"), *AssetName, *PageStr, ci);
				if (Choice.LocalizationKey != NewKey)
				{
					Choice.LocalizationKey = NewKey;
					bModified = true;
					Total++;
				}
			}
		}

		if (bModified)
			Conv->MarkPackageDirty();
	}

	for (UBarkSet* Set : FindAllAssetsOfClass<UBarkSet>())
	{
		const FString AssetName = Set->GetName();
		bool bModified = false;

		for (int32 i = 0; i < Set->Entries.Num(); i++)
		{
			FNB_BarkEntry& Entry = Set->Entries[i];
			if (Entry.Text.IsEmpty()) continue;

			FString NewKey = FString::Printf(TEXT("BARK_%s_%03d"), *AssetName, i);
			if (Entry.LocalizationKey != NewKey)
			{
				Entry.LocalizationKey = NewKey;
				bModified = true;
				Total++;
			}
		}

		if (bModified)
			Set->MarkPackageDirty();
	}

	UE_LOG(LogTemp, Log, TEXT("[NarrativeLoc] Assigned %d localization keys."), Total);
	return Total;
}
