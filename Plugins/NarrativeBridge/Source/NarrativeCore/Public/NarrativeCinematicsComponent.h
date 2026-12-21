// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DialogueRunnerComponent.h"
#include "NarrativeCinematicsComponent.generated.h"

/**
 * Drop-in component that handles camera switching, blending, camera shake,
 * and actor visibility toggling during dialogue. Place on any actor that
 * also has a DialogueRunnerComponent (or assign one explicitly).
 *
 * Supports two modes simultaneously:
 *  1. Per-page — FNB_CinematicDirective fields on each dialogue page,
 *     fired automatically via OnCinematic.
 *  2. Event-driven — custom tags on lines/choices (camera=, show=, hide=,
 *     shake=, blend=) processed via OnTag.
 *
 * All key functions are virtual so you can subclass for custom behaviour.
 */
UCLASS(ClassGroup=(Narrative), meta=(BlueprintSpawnableComponent))
class NARRATIVECORE_API UNarrativeCinematicsComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UNarrativeCinematicsComponent();

	// ------------------------------------------------------------------
	// Configuration
	// ------------------------------------------------------------------

	/**
	 * The DialogueRunnerComponent to listen to.
	 * If null, the component auto-discovers one on the same actor at BeginPlay.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Cinematics",
		meta=(ToolTip="Leave empty to auto-find a DialogueRunnerComponent on this actor."))
	UDialogueRunnerComponent* DialogueRunner = nullptr;

	/** Default blend time used by event-driven camera tags when no explicit blend= tag is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Cinematics",
		meta=(ToolTip="Default blend time for event-driven 'camera=' tags.", ClampMin="0.0"))
	float DefaultBlendTime = 0.f;

	/** Default shake scale used by event-driven shake= tags when no shakeScale= tag is set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Cinematics",
		meta=(ToolTip="Default shake scale for event-driven 'shake=' tags.", ClampMin="0.0"))
	float DefaultShakeScale = 1.f;

	/**
	 * When true, hides previously-shown actors when a new directive's ShowActorTags
	 * replaces them. When false, show/hide operations only add — nothing auto-reverts.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Narrative|Cinematics",
		meta=(ToolTip="Auto-revert visibility from the previous directive before applying the new one."))
	bool bAutoRevertVisibility = false;

	// ------------------------------------------------------------------
	// Virtual interface — override in subclasses for custom behaviour
	// ------------------------------------------------------------------

	/** Called for each per-page cinematic directive. Orchestrates camera + visibility. */
	UFUNCTION(BlueprintNativeEvent, Category="Narrative|Cinematics")
	void HandleCinematicDirective(const FNB_CinematicDirective& Directive);

	/** Switch to a camera actor found by its tag, with the given blend time. */
	UFUNCTION(BlueprintNativeEvent, Category="Narrative|Cinematics")
	void SwitchCamera(FName ActorTag, float BlendTime);

	/** Play a camera shake on the local player. */
	UFUNCTION(BlueprintNativeEvent, Category="Narrative|Cinematics")
	void PlayShake(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale);

	/** Set visibility on all actors in the world that carry the given tag. */
	UFUNCTION(BlueprintNativeEvent, Category="Narrative|Cinematics")
	void SetActorTagVisibility(FName ActorTag, bool bVisible);

	/** Restore the camera to the player's default view target. */
	UFUNCTION(BlueprintCallable, Category="Narrative|Cinematics")
	virtual void RestoreDefaultCamera();

	// ------------------------------------------------------------------
	// Lifecycle
	// ------------------------------------------------------------------

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	/** Callback bound to DialogueRunner->OnCinematic (per-page directives). */
	UFUNCTION()
	void OnCinematicReceived(const FNB_CinematicDirective& Directive);

	/** Callback bound to DialogueRunner->OnTag (event-driven camera/visibility). */
	UFUNCTION()
	void OnTagReceived(FName Key, const FString& Value);

	/** Callback: restore camera when conversation ends. */
	UFUNCTION()
	void OnConversationEnded(UDialogueRunnerComponent* Runner);

	/** Tracks the previous directive's show/hide tags for auto-revert. */
	TArray<FName> PreviousShowTags;
	TArray<FName> PreviousHideTags;

	/** Tracks whether we switched camera so we know to restore on conversation end. */
	bool bCameraSwitched = false;

	/**
	 * The view target in effect before the first camera switch of a conversation.
	 *
	 * RestoreDefaultCamera used to hard-code the player's pawn, which is only right
	 * when the camera lives on the pawn. A fixed CameraActor in the level -- the
	 * standard setup for a 2D game, and common in 3D too -- was never restored, so
	 * after any dialogue camera cut the view snapped to the pawn and the framing was
	 * lost for the rest of the session.
	 */
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CachedViewTarget;

	/** Cached event-driven blend time (set by 'blend=' tag, reset per conversation). */
	float EventBlendOverride = -1.f;
};
