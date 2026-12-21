// Copyright Jacob Siler. All rights reserved.

// NarrativeRegistrySeeder.cpp
// Drop into NarrativeCore/Private/
// Implements UNarrativeStateSubsystem::Initialize and SeedFromRegistries.

#include "NarrativeStateSubsystem.h"
#include "NarrativeVariableRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"

void UNarrativeStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	SeedFromRegistries();
}

void UNarrativeStateSubsystem::SeedFromRegistries()
{
	FAssetRegistryModule& AssetRegistry =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	// UE5.1+ uses ClassPaths instead of ClassNames
	FARFilter Filter;
	Filter.ClassPaths.Add(UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	// Search the whole asset tree, not just /Game. Restricting to /Game meant a
	// registry shipped inside a plugin's own Content folder -- including the demo
	// content this plugin ships -- was never found, so its defaults never seeded.
	Filter.PackagePaths.Add(TEXT("/Game"));
	Filter.PackagePaths.Add(TEXT("/NarrativeBridge"));

	TArray<FAssetData> RegistryAssets;
	AssetRegistry.Get().GetAssets(Filter, RegistryAssets);

	if (RegistryAssets.Num() == 0)
	{
		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] No Variable Registries found. Skipping default seeding."));
		return;
	}

	// Sort globals first so local registries can override them
	// Comparator must examine BOTH operands. The previous version ignored B, so
	// Pred(X, X) could return true -- not a strict weak ordering, which lets
	// TArray::Sort's introsort partition loop run off the start of the array.
	// Also reads the real bIsGlobal flag: it is not AssetRegistrySearchable, so the
	// tag lookup never resolved and the intended ordering silently never happened.
	auto IsGlobalRegistry = [](const FAssetData& Data)
	{
		const UNarrativeVariableRegistry* Reg =
			Cast<UNarrativeVariableRegistry>(Data.GetAsset());
		return Reg && Reg->bIsGlobal;
	};

	RegistryAssets.Sort([&IsGlobalRegistry](const FAssetData& A, const FAssetData& B)
	{
		return IsGlobalRegistry(A) && !IsGlobalRegistry(B);
	});

	int32 SeededCount = 0;

	for (const FAssetData& AssetData : RegistryAssets)
	{
		UNarrativeVariableRegistry* Registry =
			Cast<UNarrativeVariableRegistry>(AssetData.GetAsset());

		if (!Registry) continue;

		UE_LOG(LogTemp, Log, TEXT("[NarrativeBridge] Seeding defaults from registry: %s"),
			*Registry->RegistryName);

		for (const FNB_VariableEntry& Entry : Registry->Variables)
		{
			if (!Entry.IsValid() || !Entry.bHasDefault) continue;

			const FName Key = Entry.Name;

			switch (Entry.Type)
			{
			case ENB_VarType::Bool:
				if (!Facts.Bools.Contains(Key))
				{
					const bool V = Entry.DefaultValue.ToBool();
					Facts.Bools.Add(Key, V);
					SeededCount++;
					UE_LOG(LogTemp, Verbose,
						TEXT("[NarrativeBridge] Seeded bool %s = %s"),
						*Key.ToString(), V ? TEXT("true") : TEXT("false"));
				}
				break;

			case ENB_VarType::Int:
				if (!Facts.Ints.Contains(Key))
				{
					Facts.Ints.Add(Key, FCString::Atoi(*Entry.DefaultValue));
					SeededCount++;
				}
				break;

			case ENB_VarType::Float:
				if (!Facts.Floats.Contains(Key))
				{
					Facts.Floats.Add(Key, FCString::Atof(*Entry.DefaultValue));
					SeededCount++;
				}
				break;

			case ENB_VarType::String:
				if (!Facts.Strings.Contains(Key))
				{
					Facts.Strings.Add(Key, Entry.DefaultValue);
					SeededCount++;
				}
				break;
			}
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("[NarrativeBridge] Registry seeding complete. %d default(s) applied."),
		SeededCount);
}

// ===========================================================================
// FNarrativeSpeakerLibrary
//
// Speaker records live in Variable Registry assets, but a dialogue line only
// carries the speaker's FName. This maps one to the other so the UI can find a
// portrait. Cached, because a per-line asset registry scan would be far too slow.
// ===========================================================================

namespace
{
	TMap<FName, FNB_SpeakerEntry> GSpeakerCache;
	bool bGSpeakerCacheBuilt = false;

	void BuildSpeakerCacheIfNeeded()
	{
		if (bGSpeakerCacheBuilt)
		{
			return;
		}

		FAssetRegistryModule& AssetRegistry =
			FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

		// Do NOT mark the cache built while the asset registry is still scanning:
		// the query would return nothing, the cache would be permanently empty, and
		// every speaker would render portrait-less for the whole session. Leaving
		// the flag false makes the next lookup retry.
		if (AssetRegistry.Get().IsLoadingAssets())
		{
			return;
		}

		// Safe to latch now. A project with no registries should not rescan the
		// whole asset tree on every single dialogue line.
		bGSpeakerCacheBuilt = true;
		GSpeakerCache.Empty();

		FARFilter Filter;
		Filter.ClassPaths.Add(UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
		Filter.bRecursivePaths = true;
		Filter.PackagePaths.Add(TEXT("/Game"));
		Filter.PackagePaths.Add(TEXT("/NarrativeBridge"));

		TArray<FAssetData> RegistryAssets;
		AssetRegistry.Get().GetAssets(Filter, RegistryAssets);

		// Non-global registries are applied last so a project-specific registry can
		// override a speaker declared in a global one.
		// The comparator must examine BOTH operands. The previous version ignored B,
		// so Pred(X, X) could be true -- which is not a strict weak ordering and
		// walks TArray::Sort's partition loop off the start of the array.
		//
		// bIsGlobal is not AssetRegistrySearchable, so the tag lookup never resolved
		// anyway; the assets are loaded a few lines below regardless, so read the
		// real flag instead of a tag that is never written.
		auto IsGlobalRegistry = [](const FAssetData& Data)
		{
			const UNarrativeVariableRegistry* Reg =
				Cast<UNarrativeVariableRegistry>(Data.GetAsset());
			return Reg && Reg->bIsGlobal;
		};

		RegistryAssets.Sort([&IsGlobalRegistry](const FAssetData& A, const FAssetData& B)
		{
			return IsGlobalRegistry(A) && !IsGlobalRegistry(B);
		});

		for (const FAssetData& AssetData : RegistryAssets)
		{
			const UNarrativeVariableRegistry* Registry =
				Cast<UNarrativeVariableRegistry>(AssetData.GetAsset());
			if (!Registry)
			{
				continue;
			}

			for (const FNB_SpeakerEntry& Speaker : Registry->Speakers)
			{
				if (Speaker.IsValid())
				{
					GSpeakerCache.Add(Speaker.Name, Speaker);
				}
			}
		}

		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] Speaker cache built: %d speaker(s) from %d registry asset(s)."),
			GSpeakerCache.Num(), RegistryAssets.Num());
	}
}

const FNB_SpeakerEntry* FNarrativeSpeakerLibrary::FindSpeaker(FName SpeakerName)
{
	if (SpeakerName.IsNone())
	{
		return nullptr;
	}

	BuildSpeakerCacheIfNeeded();
	return GSpeakerCache.Find(SpeakerName);
}

UTexture2D* FNarrativeSpeakerLibrary::ResolvePortrait(FName SpeakerName, FName Expression)
{
	const FNB_SpeakerEntry* Speaker = FindSpeaker(SpeakerName);
	return Speaker ? Speaker->ResolvePortrait(Expression) : nullptr;
}

void FNarrativeSpeakerLibrary::Invalidate()
{
	GSpeakerCache.Empty();
	bGSpeakerCacheBuilt = false;
}
