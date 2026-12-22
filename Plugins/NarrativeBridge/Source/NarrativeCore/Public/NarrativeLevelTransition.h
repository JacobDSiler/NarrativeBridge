// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NarrativeLevelTransition.generated.h"

class UBoxComponent;
class APawn;
class UWorld;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeTransitionStarted, FName, TargetLevelName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeTransitionBlocked, const FText&, Message);

/**
 * Level transition volume. Walk the player into it and, if the optional gate passes, travel to
 * another level and arrive at a PlayerStart whose "Player Start Tag" matches TargetSpawnTag.
 *
 *  - Place one in each level at every exit (door, road edge, airship ramp...).
 *  - Pair it with an APlayerStart in the destination level; set that PlayerStart's tag to the
 *    same value as TargetSpawnTag (e.g. "FromFarmhouseDoor").
 *  - Optional gate: RequiredBoolKey is read from UNarrativeStateSubsystem (the same store that
 *    quest items / pickups write to), so a quest can lock an exit until its flag is set.
 *
 * Works for any number of levels - there is no central table to maintain.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Narrative Level Transition"))
class NARRATIVECORE_API ANarrativeLevelTransition : public AActor
{
	GENERATED_BODY()

public:
	ANarrativeLevelTransition();

	/** Level to load when the player enters this volume. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	TSoftObjectPtr<UWorld> TargetLevel;

	/** Matches the 'Player Start Tag' of a PlayerStart in the target level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	FName TargetSpawnTag;

	/** Narrative State bool that must be true (e.g. a quest-complete flag). Leave empty for an always-open exit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition|Gate")
	FName RequiredBoolKey;

	/** Shown when the player walks into a locked exit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition|Gate")
	FText BlockedMessage;

	/** Master switch - lets Blueprints/Sequencer unlock an exit at the right story beat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	bool bEnabled = true;

	/** Seconds the camera fades to black before travelling. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (ClampMin = "0.0"))
	float FadeSeconds = 0.5f;

	/** Ignore overlaps for this long after BeginPlay so spawning inside a volume can't ping-pong. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (ClampMin = "0.0"))
	float ArmDelaySeconds = 1.0f;

	/** Only player-controlled pawns trigger the transition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	bool bPlayerOnly = true;

	/** Optional label, used in logs and the debug text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	FString DebugLabel;

	// ── Events ────────────────────────────────────────────────────────────────

	UPROPERTY(BlueprintAssignable, Category = "Transition")
	FOnNarrativeTransitionStarted OnTransitionStarted;

	UPROPERTY(BlueprintAssignable, Category = "Transition")
	FOnNarrativeTransitionBlocked OnTransitionBlocked;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Transition")
	TObjectPtr<UBoxComponent> Trigger;

	/** Attempt the transition now (also what the overlap calls). Returns true if travel began. */
	UFUNCTION(BlueprintCallable, Category = "Transition")
	bool TriggerTransition(APawn* InstigatorPawn);

	/** Travel directly (no gate, no fade). Handy from Blueprints / Sequencer event tracks. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|Transition", meta = (WorldContext = "WorldContextObject"))
	static void TravelToLevel(const UObject* WorldContextObject, TSoftObjectPtr<UWorld> InTargetLevel, FName SpawnTag);

	/** True when enabled, a target is set and the gate (if any) passes. */
	UFUNCTION(BlueprintPure, Category = "Transition")
	bool CanTransition() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void Arm();
	void DoTravel();

	FTimerHandle ArmTimer;
	FTimerHandle TravelTimer;

	bool bArmed = false;
	bool bTravelling = false;
	double LastBlockedMessageTime = -1000.0;
};
