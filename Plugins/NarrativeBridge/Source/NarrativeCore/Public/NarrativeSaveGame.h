// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayTagContainer.h"
#include "NarrativeStateSubsystem.h"
#include "NarrativeQuestSubsystem.h"
#include "NarrativeSaveGame.generated.h"

/**
 * SaveGame object used by NarrativeStateSubsystem to persist narrative state.
 * Not intended for direct use — call SaveState/LoadState on the subsystem instead.
 */
UCLASS()
class NARRATIVECORE_API UNarrativeSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bumped when the layout changes so old saves can be migrated. */
	UPROPERTY()
	int32 SaveVersion = 1;

	UPROPERTY()
	FNB_Facts SavedFacts;

	UPROPERTY()
	FGameplayTagContainer SavedTags;

	/** Quest lifecycle states, keyed by quest id. */
	UPROPERTY()
	TMap<FName, FQuestRuntimeState> QuestStates;
};
