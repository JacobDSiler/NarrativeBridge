// NarrativeRegistrySeeder.cpp
// Drop into NarrativeCore/Private/

#include "NarrativeStateSubsystem.h"
#include "NarrativeVariableRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/ObjectLibrary.h"

void UNarrativeStateSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	FAssetRegistryModule& AssetRegistryModule =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	if (AssetRegistryModule.Get().IsLoadingAssets())
	{
		// Asset registry hasn't finished scanning yet — wait for it
		AssetRegistryModule.Get().OnFilesLoaded().AddUObject(
			this, &UNarrativeStateSubsystem::SeedFromRegistries);
		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] Asset registry still loading — seeding deferred."));
	}
	else
	{
		// Already ready — seed immediately
		SeedFromRegistries();
	}
}

void UNarrativeStateSubsystem::SeedFromRegistries()
{
	FAssetRegistryModule& AssetRegistry =
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");

	FARFilter Filter;
	Filter.ClassPaths.Add(UNarrativeVariableRegistry::StaticClass()->GetClassPathName());
	Filter.bRecursivePaths = true;
	Filter.PackagePaths.Add("/Game");

	TArray<FAssetData> RegistryAssets;
	AssetRegistry.Get().GetAssets(Filter, RegistryAssets);

	if (RegistryAssets.Num() == 0)
	{
		UE_LOG(LogTemp, Log,
			TEXT("[NarrativeBridge] No Variable Registries found. Skipping default seeding."));
		return;
	}

	// Sort globals first so local registries can override them
	RegistryAssets.Sort([](const FAssetData& A, const FAssetData& B)
	{
		const FAssetTagValueRef ATag = A.TagsAndValues.FindTag(FName("bIsGlobal"));
		return ATag.IsSet() && ATag.GetValue() == TEXT("True");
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
					UE_LOG(LogTemp, Log,
						TEXT("[NarrativeBridge] Seeded bool %s = %s"),
						*Key.ToString(), V ? TEXT("true") : TEXT("false"));
				}
				break;

			case ENB_VarType::Int:
				if (!Facts.Ints.Contains(Key))
				{
					Facts.Ints.Add(Key, FCString::Atoi(*Entry.DefaultValue));
					SeededCount++;
					UE_LOG(LogTemp, Log,
						TEXT("[NarrativeBridge] Seeded int %s = %s"),
						*Key.ToString(), *Entry.DefaultValue);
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
