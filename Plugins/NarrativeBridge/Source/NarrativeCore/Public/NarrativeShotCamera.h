// Copyright Jacob Siler. All rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "NarrativeInspectCamera.h"
#include "NarrativeShotCamera.generated.h"

class UBoxComponent;
class UCameraComponent;
class USceneComponent;
class APlayerController;
class ANarrativeShotVolume;

/**
 * An authored camera angle for level storytelling. Place one per room / beat, aim it like any camera,
 * then either
 *   - pair it with a Narrative Shot Volume (the view eases to this camera while the player is inside), or
 *   - call PlayGlance from anything (an event, a dialogue beat, a trigger) to cut to it for a few
 *     seconds -- "look at the door the guard is about to come through" -- and hand the view back.
 *
 * The camera can keep watching the player (or a point of interest) from its fixed position, frame a
 * point between the two, and push in slowly for tension. Movement stays camera-relative: the player's
 * control yaw is set to the shot's authored yaw when it takes over, so W always means "away from camera".
 */
UCLASS(Blueprintable, meta = (DisplayName = "Narrative Shot Camera"))
class NARRATIVECORE_API ANarrativeShotCamera : public AActor
{
	GENERATED_BODY()

public:
	ANarrativeShotCamera();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FName ShotId;

	/** Seconds to blend into this shot. 0 = hard cut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Blend", meta = (ClampMin = "0.0"))
	float BlendInSeconds = 1.0f;

	/** Seconds to blend back to the player's own camera when the last shot ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Blend", meta = (ClampMin = "0.0"))
	float BlendOutSeconds = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Blend")
	ENarrativeInspectBlend BlendFunction = ENarrativeInspectBlend::EaseInOut;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Blend", meta = (ClampMin = "0.1"))
	float BlendExponent = 2.5f;

	/** Keep turning to follow the player from the fixed camera position. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking")
	bool bTrackPlayer = true;

	/** Optional point of interest (the door, the window, the guard...). With FocusWeight above 0 the camera frames it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking")
	TObjectPtr<AActor> FocusActor = nullptr;

	/** 0 = frame only the player, 1 = frame only the focus actor, in between = a point on the line between them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FocusWeight = 0.0f;

	/** Added to the target's location when aiming (to look at the chest rather than the feet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking")
	FVector AimOffset = FVector(0.f, 0.f, 60.f);

	/** Higher = the camera follows more tightly; lower = a lazier, more filmic pan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking", meta = (ClampMin = "0.0"))
	float TrackSmoothing = 2.5f;

	/** The tracking never turns further than this away from the authored aim (degrees). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxTrackYaw = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Tracking", meta = (ClampMin = "0.0", ClampMax = "89.0"))
	float MaxTrackPitch = 30.0f;

	/** Slow dolly toward the aim point over PushInSeconds, in cm (0 = none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Motion")
	float PushInCm = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Motion", meta = (ClampMin = "0.0"))
	float PushInSeconds = 6.0f;

	/** Slowly zoom to this field of view over ZoomSeconds (0 = off). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Motion", meta = (ClampMin = "0.0", ClampMax = "170.0"))
	float ZoomToFov = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot|Motion", meta = (ClampMin = "0.0"))
	float ZoomSeconds = 6.0f;

	/** Make the player's controls camera-relative to this shot (control yaw = the shot's authored yaw). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	bool bAlignMovement = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shot")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shot")
	TObjectPtr<UCameraComponent> Camera;

	/** Cut to this shot for a few seconds (e.g. to show where a sound came from), then return to whatever was showing. */
	UFUNCTION(BlueprintCallable, Category = "Shot")
	void PlayGlance(float Seconds = 3.0f, bool bLockPlayerInput = true);

	UFUNCTION(BlueprintPure, Category = "Shot")
	bool IsActiveShot() const;

	virtual void Tick(float DeltaSeconds) override;

	/** Called by the shot subsystem when this camera takes or loses the view. */
	void NotifyShotBegan();
	void NotifyShotEnded();

	/** Yaw the shot was authored at. Movement is aligned to this, not to the tracked rotation. */
	float GetAuthoredYaw() const { return AuthoredRotation.Yaw; }

protected:
	virtual void BeginPlay() override;

private:
	/** The world point the camera should be looking at right now. Returns false when there is nothing to aim at. */
	bool ComputeAimPoint(FVector& OutPoint) const;

	FRotator AuthoredRotation = FRotator::ZeroRotator;
	FVector AuthoredLocation = FVector::ZeroVector;
	float AuthoredFov = 90.f;
	float ActiveSeconds = 0.f;
	bool bShotRunning = false;
};

/**
 * Trigger volume that gives the player this shot while they stand inside it. Overlap neighbouring volumes a
 * little so the hand-over is clean; when several volumes overlap the highest Priority wins, then the newest.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Narrative Shot Volume"))
class NARRATIVECORE_API ANarrativeShotVolume : public AActor
{
	GENERATED_BODY()

public:
	ANarrativeShotVolume();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	TObjectPtr<ANarrativeShotCamera> Shot = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	int32 Priority = 0;

	/** If set, this Narrative State bool must be true for the volume to apply (e.g. only show the ambush angle after the key was taken). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shot")
	FName RequiredBoolKey;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shot")
	TObjectPtr<UBoxComponent> Box;

	/** True when the volume has a shot and its gate (if any) passes. */
	bool IsEligible() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Catches the player already standing inside the box at begin play. */
	void CheckInitialOverlap();

	bool IsLocalPlayerPawn(const AActor* Actor) const;

	FTimerHandle InitialOverlapTimer;
};

/** Keeps track of which shot owns the view and blends between them. */
UCLASS()
class NARRATIVECORE_API UNarrativeShotSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Narrative|Shot", meta = (WorldContext = "WorldContextObject"))
	static bool IsShotActive(const UObject* WorldContextObject);

	UFUNCTION(BlueprintPure, Category = "Narrative|Shot", meta = (WorldContext = "WorldContextObject"))
	static ANarrativeShotCamera* GetActiveShot(const UObject* WorldContextObject);

	/** A volume the player entered. Re-evaluates which shot should own the view. */
	void PushVolume(ANarrativeShotVolume* Volume);

	/** A volume the player left (or that was destroyed). */
	void PopVolume(ANarrativeShotVolume* Volume);

	/** Cut to Shot for Seconds, overriding the volume stack, then return to whatever the stack says. */
	void PlayGlance(ANarrativeShotCamera* Shot, float Seconds, bool bLockPlayerInput);

	ANarrativeShotCamera* GetCurrentShot() const { return Current.Get(); }

	virtual void Deinitialize() override;

private:
	/** Works out which shot should be showing and switches the view if it changed. */
	void Refresh();

	void ApplyShot(ANarrativeShotCamera* Shot);
	void ReleaseToPlayer(float BlendSeconds, ENarrativeInspectBlend BlendFunction, float BlendExponent);
	void EndGlance();

	APlayerController* GetLocalController() const;

	/** Volumes the player is inside, in order of entry (newest last). */
	TArray<TWeakObjectPtr<ANarrativeShotVolume>> ActiveVolumes;

	TWeakObjectPtr<ANarrativeShotCamera> Current;
	TWeakObjectPtr<ANarrativeShotCamera> GlanceShot;

	FTimerHandle GlanceTimer;
	FTimerHandle RetryTimer;

	bool bGlanceLockedInput = false;
	bool bLookInputLocked = false;
};
