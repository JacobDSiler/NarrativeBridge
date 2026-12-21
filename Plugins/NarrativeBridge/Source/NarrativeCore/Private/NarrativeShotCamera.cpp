// Copyright Jacob Siler. All rights reserved.
//
// Rewritten in December 2026 from the recorded design and the recovered public API.
// The original source for this file was lost; behaviour follows the design notes, but the
// code has not been compiled or play-tested yet.

#include "NarrativeShotCamera.h"
#include "NarrativeStateSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNarrativeShot, Log, All);

namespace
{
	EViewTargetBlendFunction NB_ShotToEngineBlend(ENarrativeInspectBlend In)
	{
		switch (In)
		{
		case ENarrativeInspectBlend::Linear:    return VTBlend_Linear;
		case ENarrativeInspectBlend::Cubic:     return VTBlend_Cubic;
		case ENarrativeInspectBlend::EaseIn:    return VTBlend_EaseIn;
		case ENarrativeInspectBlend::EaseOut:   return VTBlend_EaseOut;
		default:                                return VTBlend_EaseInOut;
		}
	}

	UNarrativeShotSubsystem* NB_GetShotSubsystem(const UObject* WorldContextObject)
	{
		const UWorld* World = GEngine
			? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull)
			: nullptr;
		return World ? World->GetSubsystem<UNarrativeShotSubsystem>() : nullptr;
	}
}

// ── Shot camera ─────────────────────────────────────────────────────────────

ANarrativeShotCamera::ANarrativeShotCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SceneRoot);
}

void ANarrativeShotCamera::BeginPlay()
{
	Super::BeginPlay();

	AuthoredRotation = Camera ? Camera->GetComponentRotation() : GetActorRotation();
	AuthoredLocation = Camera ? Camera->GetComponentLocation() : GetActorLocation();
	AuthoredFov = Camera ? Camera->FieldOfView : 90.f;
}

void ANarrativeShotCamera::PlayGlance(float Seconds, bool bLockPlayerInput)
{
	if (UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(this))
	{
		Sub->PlayGlance(this, Seconds, bLockPlayerInput);
	}
}

bool ANarrativeShotCamera::IsActiveShot() const
{
	const UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(this);
	return Sub && Sub->GetCurrentShot() == this;
}

void ANarrativeShotCamera::NotifyShotBegan()
{
	ActiveSeconds = 0.f;
	bShotRunning = true;

	// Every time the shot takes the view it starts from its authored framing.
	if (Camera)
	{
		Camera->SetWorldLocationAndRotation(AuthoredLocation, AuthoredRotation);
		Camera->SetFieldOfView(AuthoredFov);
	}
	SetActorTickEnabled(true);
}

void ANarrativeShotCamera::NotifyShotEnded()
{
	bShotRunning = false;
	SetActorTickEnabled(false);
}

bool ANarrativeShotCamera::ComputeAimPoint(FVector& OutPoint) const
{
	const APawn* PlayerPawn = nullptr;
	if (const UWorld* World = GetWorld())
	{
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			PlayerPawn = PC->GetPawn();
		}
	}

	const bool bHasPlayer = bTrackPlayer && PlayerPawn != nullptr;
	const bool bHasFocus = FocusActor != nullptr && FocusWeight > KINDA_SMALL_NUMBER;

	if (bHasPlayer && bHasFocus)
	{
		OutPoint = FMath::Lerp(PlayerPawn->GetActorLocation(), FocusActor->GetActorLocation(),
			FMath::Clamp(FocusWeight, 0.f, 1.f)) + AimOffset;
		return true;
	}
	if (bHasFocus)
	{
		OutPoint = FocusActor->GetActorLocation() + AimOffset;
		return true;
	}
	if (bHasPlayer)
	{
		OutPoint = PlayerPawn->GetActorLocation() + AimOffset;
		return true;
	}
	return false;
}

void ANarrativeShotCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bShotRunning || !Camera)
	{
		return;
	}
	ActiveSeconds += DeltaSeconds;

	FVector AimPoint;
	const bool bHasAim = ComputeAimPoint(AimPoint);

	// Slow push toward whatever the shot is framing (or straight ahead when it frames nothing).
	FVector CameraLocation = AuthoredLocation;
	if (!FMath::IsNearlyZero(PushInCm) && PushInSeconds > KINDA_SMALL_NUMBER)
	{
		const float Alpha = FMath::Clamp(ActiveSeconds / PushInSeconds, 0.f, 1.f);
		const FVector Direction = bHasAim
			? (AimPoint - AuthoredLocation).GetSafeNormal()
			: AuthoredRotation.Vector();
		CameraLocation = AuthoredLocation + Direction * (PushInCm * FMath::SmoothStep(0.f, 1.f, Alpha));
	}
	Camera->SetWorldLocation(CameraLocation);

	// Turn toward the aim point, but never further than the limits from the authored framing.
	if (bHasAim)
	{
		const FRotator Wanted = (AimPoint - CameraLocation).Rotation();
		FRotator Delta = (Wanted - AuthoredRotation).GetNormalized();
		Delta.Yaw = FMath::Clamp(Delta.Yaw, -MaxTrackYaw, MaxTrackYaw);
		Delta.Pitch = FMath::Clamp(Delta.Pitch, -MaxTrackPitch, MaxTrackPitch);
		Delta.Roll = 0.f;

		const FRotator Target = (AuthoredRotation + Delta).GetNormalized();
		const FRotator NewRotation = TrackSmoothing > KINDA_SMALL_NUMBER
			? FMath::RInterpTo(Camera->GetComponentRotation(), Target, DeltaSeconds, TrackSmoothing)
			: Target;
		Camera->SetWorldRotation(NewRotation);
	}

	// Slow zoom.
	if (ZoomToFov > KINDA_SMALL_NUMBER && ZoomSeconds > KINDA_SMALL_NUMBER)
	{
		const float Alpha = FMath::Clamp(ActiveSeconds / ZoomSeconds, 0.f, 1.f);
		Camera->SetFieldOfView(FMath::Lerp(AuthoredFov, ZoomToFov, FMath::SmoothStep(0.f, 1.f, Alpha)));
	}
}

// ── Shot volume ─────────────────────────────────────────────────────────────

ANarrativeShotVolume::ANarrativeShotVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(200.f, 200.f, 150.f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor(255, 170, 0, 255);
	SetRootComponent(Box);
}

void ANarrativeShotVolume::BeginPlay()
{
	Super::BeginPlay();

	Box->OnComponentBeginOverlap.AddDynamic(this, &ANarrativeShotVolume::OnBoxBeginOverlap);
	Box->OnComponentEndOverlap.AddDynamic(this, &ANarrativeShotVolume::OnBoxEndOverlap);

	// The player may already be standing inside the box, in which case no begin-overlap arrives.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(InitialOverlapTimer, this,
			&ANarrativeShotVolume::CheckInitialOverlap, 0.2f, false);
	}
}

void ANarrativeShotVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InitialOverlapTimer);
		if (UNarrativeShotSubsystem* Sub = World->GetSubsystem<UNarrativeShotSubsystem>())
		{
			Sub->PopVolume(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

bool ANarrativeShotVolume::IsLocalPlayerPawn(const AActor* Actor) const
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (!Pawn)
	{
		return false;
	}
	const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	return PC && PC->IsLocalController();
}

bool ANarrativeShotVolume::IsEligible() const
{
	if (!Shot)
	{
		return false;
	}
	if (RequiredBoolKey.IsNone())
	{
		return true;
	}
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UNarrativeStateSubsystem* State = GI ? GI->GetSubsystem<UNarrativeStateSubsystem>() : nullptr;
	return State && State->GetBool(RequiredBoolKey);
}

void ANarrativeShotVolume::CheckInitialOverlap()
{
	TArray<AActor*> Overlapping;
	Box->GetOverlappingActors(Overlapping, APawn::StaticClass());
	for (const AActor* Actor : Overlapping)
	{
		if (IsLocalPlayerPawn(Actor))
		{
			if (UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(this))
			{
				Sub->PushVolume(this);
			}
			return;
		}
	}
}

void ANarrativeShotVolume::OnBoxBeginOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/, bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (IsLocalPlayerPawn(OtherActor))
	{
		if (UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(this))
		{
			Sub->PushVolume(this);
		}
	}
}

void ANarrativeShotVolume::OnBoxEndOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/)
{
	if (IsLocalPlayerPawn(OtherActor))
	{
		if (UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(this))
		{
			Sub->PopVolume(this);
		}
	}
}

// ── Subsystem ───────────────────────────────────────────────────────────────

bool UNarrativeShotSubsystem::IsShotActive(const UObject* WorldContextObject)
{
	const UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(WorldContextObject);
	return Sub && Sub->Current.IsValid();
}

ANarrativeShotCamera* UNarrativeShotSubsystem::GetActiveShot(const UObject* WorldContextObject)
{
	const UNarrativeShotSubsystem* Sub = NB_GetShotSubsystem(WorldContextObject);
	return Sub ? Sub->Current.Get() : nullptr;
}

void UNarrativeShotSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(GlanceTimer);
		World->GetTimerManager().ClearTimer(RetryTimer);
	}
	ActiveVolumes.Reset();
	Current.Reset();
	GlanceShot.Reset();
	Super::Deinitialize();
}

APlayerController* UNarrativeShotSubsystem::GetLocalController() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetFirstPlayerController() : nullptr;
}

void UNarrativeShotSubsystem::PushVolume(ANarrativeShotVolume* Volume)
{
	if (!Volume)
	{
		return;
	}
	// Re-entering moves the volume to the newest position.
	ActiveVolumes.Remove(Volume);
	ActiveVolumes.Add(Volume);
	Refresh();
}

void UNarrativeShotSubsystem::PopVolume(ANarrativeShotVolume* Volume)
{
	if (ActiveVolumes.Remove(Volume) > 0)
	{
		Refresh();
	}
}

void UNarrativeShotSubsystem::PlayGlance(ANarrativeShotCamera* Shot, float Seconds, bool bLockPlayerInput)
{
	UWorld* World = GetWorld();
	APlayerController* PC = GetLocalController();
	if (!World || !PC || !Shot)
	{
		return;
	}

	// A second glance replaces the first; release the first one's input lock before taking a new one.
	if (GlanceShot.IsValid() && bGlanceLockedInput)
	{
		PC->SetIgnoreMoveInput(false);
		bGlanceLockedInput = false;
	}

	GlanceShot = Shot;
	if (bLockPlayerInput)
	{
		PC->SetIgnoreMoveInput(true);
		bGlanceLockedInput = true;
	}

	World->GetTimerManager().ClearTimer(GlanceTimer);
	World->GetTimerManager().SetTimer(GlanceTimer, this, &UNarrativeShotSubsystem::EndGlance,
		FMath::Max(0.05f, Seconds), false);

	Refresh();
}

void UNarrativeShotSubsystem::EndGlance()
{
	if (bGlanceLockedInput)
	{
		if (APlayerController* PC = GetLocalController())
		{
			PC->SetIgnoreMoveInput(false);
		}
		bGlanceLockedInput = false;
	}
	GlanceShot.Reset();
	Refresh();
}

void UNarrativeShotSubsystem::Refresh()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// While an inspect camera owns the view, wait. It restores its previous view target on exit,
	// and this retry then puts the right shot back.
	if (UNarrativeInspectSubsystem::IsInspecting(this))
	{
		World->GetTimerManager().SetTimer(RetryTimer, this, &UNarrativeShotSubsystem::Refresh, 0.25f, false);
		return;
	}

	ANarrativeShotCamera* Wanted = GlanceShot.Get();
	if (!Wanted)
	{
		// Highest priority wins, then the newest entry.
		int32 BestPriority = MIN_int32;
		for (int32 i = ActiveVolumes.Num() - 1; i >= 0; --i)
		{
			const ANarrativeShotVolume* Volume = ActiveVolumes[i].Get();
			if (!Volume)
			{
				ActiveVolumes.RemoveAt(i);
				continue;
			}
			if (Volume->IsEligible() && Volume->Priority > BestPriority)
			{
				BestPriority = Volume->Priority;
				Wanted = Volume->Shot;
			}
		}
	}

	ANarrativeShotCamera* Previous = Current.Get();
	if (Wanted == Previous)
	{
		return;
	}

	if (Previous)
	{
		Previous->NotifyShotEnded();
	}

	if (Wanted)
	{
		ApplyShot(Wanted);
	}
	else if (Previous)
	{
		Current.Reset();
		ReleaseToPlayer(Previous->BlendOutSeconds, Previous->BlendFunction, Previous->BlendExponent);
	}
	else
	{
		Current.Reset();
	}
}

void UNarrativeShotSubsystem::ApplyShot(ANarrativeShotCamera* Shot)
{
	APlayerController* PC = GetLocalController();
	if (!PC || !Shot)
	{
		return;
	}

	Current = Shot;
	Shot->NotifyShotBegan();

	if (Shot->bAlignMovement)
	{
		// Movement becomes relative to what the player sees: lock look input and face the shot's yaw.
		if (!bLookInputLocked)
		{
			PC->SetIgnoreLookInput(true);
			bLookInputLocked = true;
		}
		FRotator Control = PC->GetControlRotation();
		Control.Yaw = Shot->GetAuthoredYaw();
		PC->SetControlRotation(Control);
	}
	else if (bLookInputLocked)
	{
		PC->SetIgnoreLookInput(false);
		bLookInputLocked = false;
	}

	PC->SetViewTargetWithBlend(Shot, Shot->BlendInSeconds, NB_ShotToEngineBlend(Shot->BlendFunction),
		Shot->BlendExponent, false);

	UE_LOG(LogNarrativeShot, Verbose, TEXT("Shot applied: %s"), *GetNameSafe(Shot));
}

void UNarrativeShotSubsystem::ReleaseToPlayer(float BlendSeconds, ENarrativeInspectBlend BlendFunction,
	float BlendExponent)
{
	APlayerController* PC = GetLocalController();
	if (!PC)
	{
		return;
	}

	if (bLookInputLocked)
	{
		PC->SetIgnoreLookInput(false);
		bLookInputLocked = false;
	}

	if (APawn* Pawn = PC->GetPawn())
	{
		PC->SetViewTargetWithBlend(Pawn, BlendSeconds, NB_ShotToEngineBlend(BlendFunction), BlendExponent, false);
	}
}
