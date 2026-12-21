// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NarrativeGameContext.h"

/**
 * Additive merge of one Game Context into another.
 *
 * Used by chapter and full-book import, and by "Merge From Context": nothing in
 * the base asset is ever replaced. Entries are matched by name, empty fields are
 * filled, and free-text fields only gain sentences they do not already contain.
 */
class NARRATIVECORE_API FNarrativeContextMerger
{
public:
	/** Merge Incoming into Base. Base is modified in place; the caller marks it dirty. */
	static void Merge(UNarrativeGameContext* Base, const UNarrativeGameContext* Incoming);

	static void MergeCharacters(TArray<FNB_CharacterEntry>& Base, const TArray<FNB_CharacterEntry>& Incoming);
	static void MergeFactions(TArray<FNB_FactionEntry>& Base, const TArray<FNB_FactionEntry>& Incoming);
	static void MergeGlossary(TArray<FNB_GlossaryEntry>& Base, const TArray<FNB_GlossaryEntry>& Incoming);
	static void MergeLocations(TArray<FNB_LocationEntry>& Base, const TArray<FNB_LocationEntry>& Incoming);
	static void MergeEvents(TArray<FNB_EventEntry>& Base, const TArray<FNB_EventEntry>& Incoming);
	static void MergeScenes(TArray<FNB_SceneEntry>& Base, const TArray<FNB_SceneEntry>& Incoming);

	/** Lower-cased, punctuation-free form used when comparing names and sentences. */
	static FString Normalize(const FString& In);

	/** True when two strings are the same once normalized, or share most of their words. */
	static bool IsSimilar(const FString& A, const FString& B);

	/** Appends the sentences of Incoming that Target does not already contain. */
	static void AppendIfMissing(FString& Target, const FString& Incoming);
};
