// Copyright Jacob Siler. All rights reserved.

#include "NarrativeSidecarUtils.h"
#include "JsonObjectConverter.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "UObject/UnrealType.h"

FString NarrativeSidecarUtils::GetSidecarPath(const UObject* Asset)
{
	if (!Asset) return FString();

	const FString PackagePath = Asset->GetOutermost()->GetName();
	FString AbsPath = FPackageName::LongPackageNameToFilename(
		PackagePath, FPackageName::GetAssetPackageExtension());
	return FPaths::ChangeExtension(AbsPath, TEXT(".json"));
}

bool NarrativeSidecarUtils::SaveSidecar(UObject* Asset)
{
	if (!Asset) return false;

	FString JsonOutput;
	if (!FJsonObjectConverter::UStructToJsonObjectString(
		Asset->GetClass(), Asset, JsonOutput, 0, 0))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sidecar] Failed to serialize %s to JSON."), *Asset->GetName());
		return false;
	}

	const FString Path = GetSidecarPath(Asset);
	if (FFileHelper::SaveStringToFile(JsonOutput, *Path, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Log, TEXT("[Sidecar] Saved: %s"), *Path);
		return true;
	}

	UE_LOG(LogTemp, Warning, TEXT("[Sidecar] Failed to write: %s"), *Path);
	return false;
}

bool NarrativeSidecarUtils::LoadSidecar(UObject* Asset)
{
	if (!Asset) return false;

	const FString Path = GetSidecarPath(Asset);
	FString JsonContent;

	if (!FFileHelper::LoadFileToString(JsonContent, *Path))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sidecar] File not found: %s"), *Path);
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonContent);
	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sidecar] Failed to parse JSON: %s"), *Path);
		return false;
	}

	// Deserialise into a throwaway object of the same class FIRST.
	//
	// JsonObjectToUStruct writes fields as it walks them and can fail partway through.
	// Applying it straight to the asset meant a malformed sidecar left the asset
	// half-overwritten -- and because the function then returned false, the caller
	// skipped its refresh, so the UI showed stale data sitting on top of corrupted
	// state. Staging through a scratch object makes the import all-or-nothing.
	UObject* Scratch = NewObject<UObject>(
		GetTransientPackage(), Asset->GetClass(), NAME_None, RF_Transient);

	if (!Scratch)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Sidecar] Could not allocate scratch object for %s."), *Asset->GetName());
		return false;
	}

	if (!FJsonObjectConverter::JsonObjectToUStruct(
		JsonObject.ToSharedRef(), Asset->GetClass(), Scratch))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Sidecar] Failed to apply JSON to %s. Structure mismatch? Asset left unchanged: %s"),
			*Asset->GetName(), *Path);
		return false;
	}

	// Commit only the properties the JSON actually mentioned.
	//
	// Iterating the whole class instead would copy CDO defaults over every field the
	// sidecar happened to omit -- so a hand-trimmed sidecar, or one written before a new
	// UPROPERTY existed, would silently blank the rest of the asset and still report
	// success. Matching the old direct-to-asset behaviour means absent keys are left
	// alone.
	//
	// FJsonObjectConverter lower-cases the first letter of property names when writing,
	// so the lookup has to be case-insensitive to match what SaveSidecar produced.
	int32 AppliedCount = 0;
	for (const TPair<FString, TSharedPtr<FJsonValue>>& Field : JsonObject->Values)
	{
		FProperty* Property = nullptr;

		for (TFieldIterator<FProperty> It(Asset->GetClass()); It; ++It)
		{
			if (It->GetName().Equals(Field.Key, ESearchCase::IgnoreCase))
			{
				Property = *It;
				break;
			}
		}

		if (!Property || Property->HasAnyPropertyFlags(CPF_Transient))
		{
			continue;
		}

		Property->CopyCompleteValue_InContainer(Asset, Scratch);
		++AppliedCount;
	}

	if (AppliedCount == 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[Sidecar] %s contained no fields matching %s. Asset left unchanged."),
			*Path, *Asset->GetClass()->GetName());
		return false;
	}

	UE_LOG(LogTemp, Log, TEXT("[Sidecar] Loaded %d field(s) from: %s"), AppliedCount, *Path);
	return true;
}

bool NarrativeSidecarUtils::ConfirmAndLoadSidecar(UObject* Asset, const FText& AssetLabel)
{
	if (!Asset)
	{
		return false;
	}

	const FString Path = GetSidecarPath(Asset);

	if (!FPaths::FileExists(Path))
	{
		// Two-arg FMessageDialog::Open on purpose throughout this file: the
		// const FText& title overload only exists from UE 5.3, and the FText*
		// form is deprecated in later versions. Putting the heading in the body
		// compiles cleanly on 5.2 and on everything after it.
		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString(FString::Printf(
				TEXT("Narrative Bridge - Sync from JSON\n\n")
				TEXT("No JSON sidecar found for this %s.\n\nExpected it here:\n%s\n\n")
				TEXT("A sidecar is written next to the asset when you save, so save once first."),
				*AssetLabel.ToString(), *Path)));
		return false;
	}

	const EAppReturnType::Type Choice = FMessageDialog::Open(
		EAppMsgType::YesNo,
		FText::FromString(FString::Printf(
			TEXT("Narrative Bridge - Sync from JSON\n\n")
			TEXT("Replace this %s with the contents of its JSON sidecar?\n\n%s\n\n")
			TEXT("Any unsaved changes you have made here will be overwritten."),
			*AssetLabel.ToString(), *Path)));

	if (Choice != EAppReturnType::Yes)
	{
		return false;
	}

	// Transaction + Modify() so this is undoable. Previously it was neither, which made
	// a misclick against a stale sidecar unrecoverable.
	FScopedTransaction Transaction(
		NSLOCTEXT("NarrativeBridge", "SyncSidecar", "Sync from JSON Sidecar"));
	Asset->Modify();

	if (!LoadSidecar(Asset))
	{
		// Nothing was changed, so don't leave a no-op entry in the undo history.
		Transaction.Cancel();

		FMessageDialog::Open(EAppMsgType::Ok,
			FText::FromString(FString::Printf(
				TEXT("Narrative Bridge - Sync from JSON\n\n")
				TEXT("Could not read the JSON sidecar. Your %s has not been changed.\n\n%s\n\n")
				TEXT("Check the Output Log for the parse error."),
				*AssetLabel.ToString(), *Path)));
		return false;
	}

	Asset->MarkPackageDirty();
	return true;
}
