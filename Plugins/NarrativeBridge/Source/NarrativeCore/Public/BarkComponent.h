// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Sound/SoundAttenuation.h"
#include "BarkSet.h"
#include "NarrativeEventSubsystem.h"
#include "BarkComponent.generated.h"

class USoundBase;
class USoundAttenuation;
class UAudioComponent;

/** Payload broadcast when a bark fires. */
USTRUCT(BlueprintType)
struct FNB_BarkPlayedInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category="Bark")
	FText Text;

	UPROPERTY(BlueprintReadOnly, Category="Bark")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(BlueprintReadOnly, Category="Bark")
	float AudioDuration = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="Bark")
	int32 Priority = 0;

	/** The actor that owns this bark component (the NPC). */
	UPROPERTY(BlueprintReadOnly, Category="Bark")
	TObjectPtr<AActor> BarkSource = nullptr;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBarkPlayed, const FNB_BarkPlayedInfo&, Info);

/**
 * Attach to any NPC actor to give it ambient bark dialogue.
 *
 * Barks fire automatically via proximity, narrative events, or manual calls.
 * Barks are suppressed while any DialogueRunnerComponent on the same actor
 * (or the player) is actively running a conversation.
 *
 * Bind OnBarkPlayed in Blueprint to display speech bubbles, subtitles, or
 * trigger animations when a bark fires.
 */
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent), DisplayName="Bark")
class NARRATIVECORE_API UBarkComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBarkComponent();

	/** The bark set(s) this component draws from. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark")
	TArray<TObjectPtr<UBarkSet>> BarkSets;

	/** If true, plays the entry's Sound automatically via PlaySoundAtLocation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Audio")
	bool bAutoPlaySound = true;

	/**
	 * Sound attenuation asset for bark audio. Controls how bark sounds fade with distance.
	 * Ignored if bOverrideAttenuation is true.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Audio", meta=(EditCondition="!bOverrideAttenuation"))
	TObjectPtr<USoundAttenuation> BarkAttenuation = nullptr;

	/** If true, uses the inline AttenuationOverrides instead of BarkAttenuation asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Audio")
	bool bOverrideAttenuation = false;

	/** Inline attenuation settings. Only used when bOverrideAttenuation is true. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Audio", meta=(EditCondition="bOverrideAttenuation"))
	FSoundAttenuationSettings AttenuationOverrides;

	/** Enable automatic bark firing when the player enters proximity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Proximity")
	bool bUseProximityTrigger = false;

	/** Distance (in units) at which proximity barks trigger. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Proximity", meta=(EditCondition="bUseProximityTrigger", ClampMin="0.0"))
	float ProximityRadius = 400.f;

	/** How often (seconds) to check player distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Proximity", meta=(EditCondition="bUseProximityTrigger", ClampMin="0.05"))
	float ProximityCheckInterval = 0.5f;

	/** Minimum seconds between proximity-triggered barks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark|Proximity", meta=(EditCondition="bUseProximityTrigger", ClampMin="0.0"))
	float ProximityCooldown = 10.f;

	/**
	 * If true, barks are suppressed while any DialogueRunnerComponent on this actor
	 * or the player's pawn is actively running a conversation.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Bark")
	bool bSuppressDuringDialogue = true;

	/**
	 * Fires whenever a bark is successfully played. Bind this in Blueprint to show
	 * speech bubbles, subtitles, or trigger animations. The Info struct contains the
	 * text, optional sound, priority, and source actor.
	 */
	UPROPERTY(BlueprintAssignable, Category="Bark")
	FOnBarkPlayed OnBarkPlayed;

	/**
	 * Attempt to play a bark. Automatically reads world context tags from
	 * NarrativeStateSubsystem. Returns false if suppressed by dialogue, no entry
	 * eligible, or on cooldown.
	 */
	UFUNCTION(BlueprintCallable, Category="Bark")
	bool TryPlayBark(FText& OutText);

	/** Resets all play counts and cooldowns across every assigned BarkSet. */
	UFUNCTION(BlueprintCallable, Category="Bark")
	void ResetAllBarks();

	/** Returns true if barks are currently suppressed (dialogue is active). */
	UFUNCTION(BlueprintPure, Category="Bark")
	bool IsSuppressed() const;

	/** Stops the bark voice line that is currently playing, if any. Called when a conversation starts. */
	UFUNCTION(BlueprintCallable, Category="Bark")
	void StopActiveBarkAudio();

	/** Play a bark drawn only from the given set (used for event-triggered sets). */
	bool TryPlayBarkFromSet(const UBarkSet* Set, FText& OutText);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleNarrativeEvent(FName Name, const FNB_EventPayload& Payload);

	void CheckProximity();

	/** Picks an entry from the candidate sets and plays it. */
	bool PlayFromSets(const TArray<const UBarkSet*>& Sets, FText& OutText);

	/** The bark voice line that is currently playing, so a conversation can cut it off. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveBarkAudio = nullptr;

	FTimerHandle ProximityTimer;
	double NextProximityBarkTime = 0.0;
	bool bPlayerWasInRange = false;
};
