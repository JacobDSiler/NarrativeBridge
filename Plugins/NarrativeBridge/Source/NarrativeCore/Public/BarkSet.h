// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "BarkSet.generated.h"

class USoundBase;

USTRUCT(BlueprintType)
struct FNB_BarkEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark", meta=(MultiLine=true))
	FText Text;

	/** Optional audio to play with this bark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark")
	TObjectPtr<USoundBase> Sound = nullptr;

	/** String table key for localized text. Leave empty to use Text directly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark")
	FString LocalizationKey;

	/** Higher priority entries are chosen first. Among equal priority, weight is used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark")
	int32 Priority = 0;

	/** Relative weight for random selection among same-priority candidates. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark", meta=(ClampMin="1"))
	int32 Weight = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark", meta=(ClampMin="0.0"))
	float CooldownSeconds = 5.f;

	/** Max times this entry can play. 0 = unlimited. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark", meta=(ClampMin="0"))
	int32 MaxPlays = 0;

	/** Require/voice/sfx tags — "require" is evaluated against NarrativeStateSubsystem. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark")
	TMap<FName, FString> Tags;

	// Runtime bookkeeping. Not saved, reset by UBarkComponent::ResetAllBarks.
	mutable double NextAllowedTime = 0.0;
	mutable int32 PlayCount = 0;
};

UCLASS(BlueprintType)
class NARRATIVECORE_API UBarkSet : public UDataAsset
{
	GENERATED_BODY()

public:
	/** The speaker/character who delivers these barks. Used for TTS voice generation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark Set")
	FName Speaker;

	/** World context tags required for any entry in this set to be eligible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark Set")
	FGameplayTagContainer ContextTags;

	/**
	 * If set, this bark set auto-fires when the NarrativeEventSubsystem broadcasts
	 * an event with this name. Leave None for manual-only barks.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark Set")
	FName TriggerEventKey;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Bark Set")
	TArray<FNB_BarkEntry> Entries;

	/** Clears play counts and cooldowns on every entry. */
	void ResetRuntimeState() const
	{
		for (const FNB_BarkEntry& E : Entries)
		{
			E.NextAllowedTime = 0.0;
			E.PlayCount = 0;
		}
	}
};
