// Copyright Jacob Siler. All rights reserved.
//
// Narrative actions: small scripted "stage directions" any narrative game needs - walk an actor to
// another, turn it to face something, play an animation (montage, sequence or single node), a quick
// lunge, a wait, a named event. Run them from Blueprint/C++ or straight from a dialogue choice with a
// `do` tag; the dialogue pauses until the actions finish.
//
//   do: moveto player HeadCaptor radius=110; face player HeadCaptor; anim player /Game/Anims/AM_Punch event=PunchGuard at=0.35 target=HeadCaptor
//
// Verbs (positional args first, then key=value options):
//   moveto <who> <target>        radius=110 speed=1 timeout=10 loc=x,y,z (instead of a target)
//   face   <who> <target>        seconds=0.4            (alias: pointto)
//   anim   <who> <assetPath>     rate=1 event=<Name> at=0.35 wait=true target=<Name>
//                                Montage -> Montage_Play; sequence -> dynamic slot montage (DefaultSlot) or a
//                                single-node play when the mesh has no AnimBP. A missing asset with target=
//                                set falls back to a lunge, so the beat still reads before the art exists.
//   lunge  <who> <target>        cm=45 seconds=0.3 event=<Name> at=0.35
//   wait   <seconds>
//   event  <Name>                fires UNarrativeEventSubsystem::BroadcastEvent
// Actors resolve by "player", then actor Tag, then actor Name (and editor label).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "NarrativeActions.generated.h"

class AActor;
class UAnimationAsset;

DECLARE_DYNAMIC_DELEGATE(FNarrativeActionsDone);

struct FNarrativeActionStep
{
	enum class EVerb : uint8 { MoveTo, Face, Anim, Lunge, Wait, Event };
	EVerb Verb = EVerb::Wait;

	FString WhoName, TargetName, AssetPath;
	TWeakObjectPtr<AActor> Who, Target;
	TWeakObjectPtr<UAnimationAsset> Asset;
	FVector Loc = FVector::ZeroVector;
	bool bHasLoc = false;
	FName EventName;

	float Radius = 110.f, Speed = 1.f, Timeout = 10.f, Seconds = 0.4f, Rate = 1.f, EventAt = 0.35f, Distance = 45.f;
	bool bWait = true;

	// runtime
	bool bStarted = false, bFailed = false, bEventFired = false, bFallbackLunge = false, bSingleNode = false;
	float Elapsed = 0.f, Duration = 0.f, BestDist = 1e9f, StuckTime = 0.f, StartYaw = 0.f;
	FVector StartLoc = FVector::ZeroVector;
	uint8 PrevAnimMode = 0;
};

struct FNarrativeActionRun
{
	TArray<FNarrativeActionStep> Steps;
	int32 Index = 0;
	TFunction<void()> OnDone;
};

UCLASS()
class NARRATIVECORE_API UNarrativeActionSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Run a script (see file header). OnDone is always called exactly once, possibly before this returns. */
	static void RunScript(const UObject* WorldContext, const FString& Script, TFunction<void()> OnDone = nullptr);

	/** Start prebuilt steps. */
	void StartRun(TArray<FNarrativeActionStep>&& Steps, TFunction<void()> OnDone);

	/** True while any run is in progress. */
	UFUNCTION(BlueprintPure, Category = "Narrative|Actions", meta = (WorldContext = "WorldContextObject"))
	static bool IsBusy(const UObject* WorldContextObject);

	// ── Blueprint helpers ──
	UFUNCTION(BlueprintCallable, Category = "Narrative|Actions", meta = (WorldContext = "WorldContextObject"))
	static void RunNarrativeScript(const UObject* WorldContextObject, const FString& Script, FNarrativeActionsDone OnDone);

	/** Walk Who toward Target until within Radius (straight line; stops on timeout or when blocked). */
	UFUNCTION(BlueprintCallable, Category = "Narrative|Actions", meta = (WorldContext = "WorldContextObject"))
	static void MoveActorTo(const UObject* WorldContextObject, AActor* Who, AActor* Target, float Radius, FNarrativeActionsDone OnDone);

	/** Turn Who to face (point at) Target. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|Actions", meta = (WorldContext = "WorldContextObject"))
	static void FaceActorTo(const UObject* WorldContextObject, AActor* Who, AActor* Target, float Seconds, FNarrativeActionsDone OnDone);

	/** Play a montage / sequence on Who's skeletal mesh; optionally fire a named narrative event at EventTime. */
	UFUNCTION(BlueprintCallable, Category = "Narrative|Actions", meta = (WorldContext = "WorldContextObject"))
	static void PlayAnimationOnActor(const UObject* WorldContextObject, AActor* Who, UAnimationAsset* Animation, float Rate, FName EventName, float EventTime, FNarrativeActionsDone OnDone);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UNarrativeActionSubsystem, STATGROUP_Tickables); }

private:
	bool StepRun(FNarrativeActionRun& Run, float Dt);
	void BeginStep(FNarrativeActionStep& S);
	bool UpdateStep(FNarrativeActionStep& S, float Dt);
	void EndStep(FNarrativeActionStep& S);
	void FireEvent(FName Name);
	AActor* ResolveActor(const FString& Name) const;
	void ApplyLunge(FNarrativeActionStep& S, float Alpha);
	void SetYaw(AActor* A, float Yaw) const;

	TArray<TSharedPtr<FNarrativeActionRun>> Runs;
};
