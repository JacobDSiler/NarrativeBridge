#pragma once
#include "CoreMinimal.h"

// Global registries for auto-complete
struct FConversationGlobals
{
	static TArray<TSharedPtr<FString>> AllSpeakers;
	static TArray<TSharedPtr<FString>> AllTags;

	static void ScanProjectForSpeakers();

	static void AddSpeaker(const FString& Name)
	{
		if (Name.IsEmpty()) return;
		for (const auto& Opt : AllSpeakers)
		{
			if (Opt.IsValid() && *Opt == Name)
			{
				return; // already exists
			}
		}
		AllSpeakers.Add(MakeShared<FString>(Name));
	}

	static void AddTag(const FString& Tag)
	{
		if (Tag.IsEmpty()) return;
		for (const auto& Opt : AllTags)
		{
			if (Opt.IsValid() && *Opt == Tag)
			{
				return; // already exists
			}
		}
		AllTags.Add(MakeShared<FString>(Tag));
	}
};
