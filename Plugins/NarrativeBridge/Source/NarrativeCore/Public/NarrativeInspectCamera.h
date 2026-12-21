// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"
#include "NarrativeInspectCamera.generated.h"

class UCameraComponent;
class APlayerController;
class APawn;
class SWidget;
class USoundBase;
class UAudioComponent;

/** Easing used when the view blends between the player camera and the inspect camera. */
UENUM(BlueprintType)
enum class ENarrativeInspectBlend : uint8
{
	Linear,
	Cubic,
	EaseIn,
	EaseOut,
	EaseInOut
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeInspectEntered, APawn*, Pawn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeInspectExited, APawn*, Pawn);

/**
 * A fixed "look closer" camera. Call EnterInspect from anything (an interact prompt, a trigger volume,
 * a dialogue event, Sequencer) and the player's view blends smoothly into this camera; the player's
 * movement is locked, they can optionally look around within a small cone, and pressing the exit key
 * (E / Escape / gamepad B by default) blends the view back to the player.
 *
 *  - Place the actor in the level, position/aim it like any camera (the details panel exposes the
 *    Camera component: field of view, depth of field and other post-process settings).
 *  - Tune BlendInSeconds / BlendOutSeconds / BlendFunction for the transition.
 *  - Optional narrative gate and flags use the same UNarrativeStateSubsystem bool store as quest items.
 *
 * Games that already route "E" through their own interaction code should call
 * UNarrativeInspectSubsystem::RequestExit at the top of that handler so the same key steps back out.
 */
UCLASS(BlueprintType, Blueprintable, ClassGroup = (Narrative), DisplayName = "Narrative Inspect Camera")
class NARRATIVECORE_API ANarrativeInspectCamera : public AActor
{
	GENERATED_BODY()

public:
	ANarrativeInspectCamera();

	// ── Transition ────────────────────────────────────────────────────────────

	/** Seconds to blend from the player's camera into this one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (ClampMin = "0.0"))
	float BlendInSeconds = 0.9f;

	/** Seconds to blend back to the player's camera. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (ClampMin = "0.0"))
	float BlendOutSeconds = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition")
	ENarrativeInspectBlend BlendFunction = ENarrativeInspectBlend::EaseInOut;

	/** Curve steepness for the ease functions (2-3 feels natural; ignored for Linear). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transition", meta = (ClampMin = "1.0", ClampMax = "8.0"))
	float BlendExponent = 2.5f;

	// ── Player control while inspecting ───────────────────────────────────────

	/** Block the player's movement and camera input while inspecting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect")
	bool bLockPlayerInput = true;

	/** Hide the player's pawn once the blend-in has finished (useful when the camera looks back at it). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect")
	bool bHidePawnWhileInspecting = false;

	/** Let the player nudge the view with the mouse / right stick, within the limits below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect|Look Around")
	bool bAllowLookAround = true;

	/** Maximum horizontal deviation from the camera's aim, in degrees each way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect|Look Around", meta = (ClampMin = "0.0", ClampMax = "90.0", EditCondition = "bAllowLookAround"))
	float LookYawLimit = 16.f;

	/** Maximum vertical deviation from the camera's aim, in degrees each way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect|Look Around", meta = (ClampMin = "0.0", ClampMax = "60.0", EditCondition = "bAllowLookAround"))
	float LookPitchLimit = 9.f;

	/** Degrees of camera motion per unit of mouse / stick input. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect|Look Around", meta = (ClampMin = "0.0", EditCondition = "bAllowLookAround"))
	float LookSensitivity = 0.5f;

	/** How quickly the view follows the input (higher = snappier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inspect|Look Around", meta = (ClampMin = "0.1", EditCondition = "bAllowLookAround"))
	float LookSmoothing = 7.f;

	// ── Exit ──────────────────────────────────────────────────────────────────

	/** Keys that step back out of the inspect view. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit")
	TArray<FKey> ExitKeys;

	/** Show a small "[E] Step back" hint along the bottom of the screen while inspecting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit")
	bool bShowExitHint = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit", meta = (EditCondition = "bShowExitHint"))
	FText ExitHint;

	/** Ignore exit presses for this long after entering, so the key that opened the view can't also close it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit", meta = (ClampMin = "0.0"))
	float ExitArmDelay = 0.5f;

	// ── Narrative gate / flags ────────────────────────────────────────────────

	/** If set, this Narrative State bool must be true before the view can be entered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative")
	FName RequiredBoolKey;

	/** Shown by callers (see CanEnter) when the gate fails. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative")
	FText BlockedMessage;

	/** Narrative State bool set to true when the view is entered (e.g. "inspected_window"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative")
	FName SetsBoolOnEnter;

	/** Narrative State bool set to true when the view is left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Narrative")
	FName SetsBoolOnExit;

	// ── Ambience while inspecting ─────────────────────────────────────────────

	/** Looping bed that fades in while this view is active (a river, wind, a crowd...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TObjectPtr<USoundBase> AmbientLoop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float AmbientVolume = 1.f;

	/** Low-pass cutoff (Hz) that muffles the loop so it reads as distant, e.g. a river heard through a wall. 0 = off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float AmbientLowPassHz = 2200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float AmbientFadeInSeconds = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float AmbientFadeOutSeconds = 1.0f;

	/** Played at random intervals only while the loop is running (gulls over a river, a distant bell...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience")
	TArray<TObjectPtr<USoundBase>> RandomSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.1"))
	float RandomMinInterval = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.1"))
	float RandomMaxInterval = 11.f;

	/** Delay before the first random sound after entering. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float RandomFirstDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float RandomVolume = 0.8f;

	/** Low-pass cutoff (Hz) for the random sounds, so they sound far off too. 0 = off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0"))
	float RandomLowPassHz = 3200.f;

	/** Each play picks a volume/pitch within +/- this fraction so repeats don't sound identical. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ambience", meta = (ClampMin = "0.0", ClampMax = "0.5"))
	float RandomVariation = 0.12f;

	// ── Events ────────────────────────────────────────────────────────────────

	/** Fired as the blend-in begins. */
	UPROPERTY(BlueprintAssignable, Category = "Inspect")
	FOnNarrativeInspectEntered OnInspectEntered;

	/** Fired once the player has their own camera back. */
	UPROPERTY(BlueprintAssignable, Category = "Inspect")
	FOnNarrativeInspectExited OnInspectExited;

	// ── API ───────────────────────────────────────────────────────────────────

	UFUNCTION(BlueprintPure, Category = "Inspect")
	bool CanEnter() const;

	/** Blend the given player's view into this camera. Returns false if already inspecting or the gate fails. */
	UFUNCTION(BlueprintCallable, Category = "Inspect")
	bool EnterInspect(APlayerController* PlayerController);

	/** Blend back to the player's camera. Ignored while the exit arm delay is still running unless bForce. */
	UFUNCTION(BlueprintCallable, Category = "Inspect")
	bool ExitInspect(bool bForce = false);

	UFUNCTION(BlueprintPure, Category = "Inspect")
	bool IsInspecting() const { return bInspecting; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspect")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inspect")
	TObjectPtr<UCameraComponent> Camera;

protected:
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BindInput();
	void OnExitKeyPressed();
	void OnLookYaw(float Value);
	void OnLookPitch(float Value);
	void FinishExit();
	void ShowHint();
	void HideHint();
	void HidePawnNow();
	void StartAmbience();
	void StopAmbience(bool bImmediate);
	void ScheduleRandomSound(float Delay);
	void PlayRandomSound();
	UFUNCTION() void OnAmbientFinished();

	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	TWeakObjectPtr<APawn> InspectingPawn;
	TSharedPtr<SWidget> HintWidget;
	FTimerHandle HintTimer;
	FTimerHandle HideTimer;
	FTimerHandle ExitTimer;
	FTimerHandle RandomSoundTimer;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> AmbientComp;
	bool bAmbientWanted = false;
	int32 LastRandomIndex = -1;
	bool bInspecting = false;
	bool bExiting = false;
	bool bInputBound = false;
	bool bPawnHidden = false;
	bool bLockedInput = false;
	float EnteredAtTime = 0.f;
	float TargetYaw = 0.f;
	float TargetPitch = 0.f;
	float CurrentYaw = 0.f;
	float CurrentPitch = 0.f;
};

/**
 * Tracks the active inspect view for the world so game code (for example a player controller's
 * Interact handler) can step out of it with the same key that is normally used to interact.
 */
UCLASS()
class NARRATIVECORE_API UNarrativeInspectSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** True while any inspect camera is active (entering, held or blending out). */
	UFUNCTION(BlueprintPure, Category = "Narrative|Inspect", meta = (WorldContext = "WorldContextObject"))
	static bool IsInspecting(const UObject* WorldContextObject);

	/**
	 * If an inspect view is active, ask it to exit and return true so the caller can swallow the key
	 * press. Returns true even while the exit arm delay is running (the press is still consumed).
	 */
	UFUNCTION(BlueprintCallable, Category = "Narrative|Inspect", meta = (WorldContext = "WorldContextObject"))
	static bool RequestExit(const UObject* WorldContextObject);

	void SetActive(ANarrativeInspectCamera* Camera) { Active = Camera; }
	void ClearActive(const ANarrativeInspectCamera* Camera) { if (Active.Get() == Camera) { Active.Reset(); } }

private:
	TWeakObjectPtr<ANarrativeInspectCamera> Active;
};
