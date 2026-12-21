#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "NarrativeReplicator.generated.h"

class UNarrativeStateSubsystem;

// --- NEW: simple pair structs for replication ---
USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_NameIntPair
{
	GENERATED_BODY()

	UPROPERTY() FName Key;
	UPROPERTY() int32 Value = 0;
};

USTRUCT(BlueprintType)
struct NARRATIVECORE_API FNB_NameBoolPair
{
	GENERATED_BODY()

	UPROPERTY() FName Key;
	UPROPERTY() bool  bValue = false;
};

UCLASS()
class NARRATIVECORE_API ANarrativeReplicator : public AActor
{
	GENERATED_BODY()
public:
	ANarrativeReplicator();

	// Gameplay tags can replicate directly
	UPROPERTY(ReplicatedUsing=OnRep_State)
	FGameplayTagContainer ReplicatedTags;

	// --- CHANGED: arrays instead of TMap ---
	UPROPERTY(ReplicatedUsing=OnRep_State)
	TArray<FNB_NameIntPair>  RepInts;

	UPROPERTY(ReplicatedUsing=OnRep_State)
	TArray<FNB_NameBoolPair> RepBools;

	UFUNCTION() void OnRep_State();

	// Server authority mutations
	UFUNCTION(BlueprintCallable, Server, Reliable) void ServerSetBool(FName Key, bool Value);
	UFUNCTION(BlueprintCallable, Server, Reliable) void ServerSetInt(FName Key, int32 Value);
	UFUNCTION(BlueprintCallable, Server, Reliable) void ServerAddTag(FGameplayTag Tag);
	UFUNCTION(BlueprintCallable, Server, Reliable) void ServerRemoveTag(FGameplayTag Tag);

protected:
virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


private:
	void PullFromSubsystem(); // server → replicated members
	void PushToSubsystem();   // client  → local subsystem (optional mirror)
	UNarrativeStateSubsystem* GetState() const;
};
