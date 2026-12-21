// Copyright Jacob Siler. All rights reserved.

#include "NarrativeInspectCamera.h"
#include "NarrativeStateSubsystem.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogNarrativeInspect, Log, All);

static EViewTargetBlendFunction ToEngineBlend(ENarrativeInspectBlend In)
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

// ── Subsystem ───────────────────────────────────────────────────────────────

bool UNarrativeInspectSubsystem::IsInspecting(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UNarrativeInspectSubsystem* Sub = World ? World->GetSubsystem<UNarrativeInspectSubsystem>() : nullptr;
	return Sub && Sub->Active.IsValid() && Sub->Active->IsInspecting();
}

bool UNarrativeInspectSubsystem::RequestExit(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	UNarrativeInspectSubsystem* Sub = World ? World->GetSubsystem<UNarrativeInspectSubsystem>() : nullptr;
	if (!Sub || !Sub->Active.IsValid() || !Sub->Active->IsInspecting())
	{
		return false;
	}
	Sub->Active->ExitInspect(false);
	return true;
}

// ── Camera actor ────────────────────────────────────────────────────────────

ANarrativeInspectCamera::ANarrativeInspectCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SceneRoot);
	Camera->bUsePawnControlRotation = false;
	Camera->FieldOfView = 65.f;

	ExitKeys = { EKeys::E, EKeys::Escape, EKeys::Gamepad_FaceButton_Right };
	ExitHint = NSLOCTEXT("NarrativeBridge", "InspectExitHint", "Step back");
	BlockedMessage = NSLOCTEXT("NarrativeBridge", "InspectBlocked", "You can't get a good look at that yet.");
}

bool ANarrativeInspectCamera::CanEnter() const
{
	if (bInspecting)
	{
		return false;
	}
	if (!RequiredBoolKey.IsNone())
	{
		const UGameInstance* GI = GetGameInstance();
		const UNarrativeStateSubsystem* State = GI ? GI->GetSubsystem<UNarrativeStateSubsystem>() : nullptr;
		if (!State || !State->GetBool(RequiredBoolKey))
		{
			return false;
		}
	}
	return true;
}

void ANarrativeInspectCamera::BindInput()
{
	if (bInputBound || !InputComponent)
	{
		return;
	}
	bInputBound = true;
	for (const FKey& Key : ExitKeys)
	{
		if (Key.IsValid())
		{
			InputComponent->BindKey(Key, IE_Pressed, this, &ANarrativeInspectCamera::OnExitKeyPressed);
		}
	}
	InputComponent->BindAxisKey(EKeys::MouseX, this, &ANarrativeInspectCamera::OnLookYaw);
	InputComponent->BindAxisKey(EKeys::MouseY, this, &ANarrativeInspectCamera::OnLookPitch);
	InputComponent->BindAxisKey(EKeys::Gamepad_RightX, this, &ANarrativeInspectCamera::OnLookYaw);
	InputComponent->BindAxisKey(EKeys::Gamepad_RightY, this, &ANarrativeInspectCamera::OnLookPitch);
}

bool ANarrativeInspectCamera::EnterInspect(APlayerController* PlayerController)
{
	if (!PlayerController || bInspecting || !CanEnter())
	{
		return false;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	Controller = PlayerController;
	InspectingPawn = PlayerController->GetPawn();
	PreviousViewTarget = PlayerController->GetViewTarget();
	if (!PreviousViewTarget.IsValid())
	{
		PreviousViewTarget = InspectingPawn.Get();
	}

	bInspecting = true;
	bExiting = false;
	EnteredAtTime = World->GetTimeSeconds();
	TargetYaw = TargetPitch = CurrentYaw = CurrentPitch = 0.f;
	Camera->SetRelativeRotation(FRotator::ZeroRotator);

	if (bLockPlayerInput)
	{
		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);
		bLockedInput = true;
	}

	EnableInput(PlayerController);
	BindInput();

	PlayerController->SetViewTargetWithBlend(this, BlendInSeconds, ToEngineBlend(BlendFunction), BlendExponent, false);
	SetActorTickEnabled(true);
	StartAmbience();

	if (UNarrativeInspectSubsystem* Sub = World->GetSubsystem<UNarrativeInspectSubsystem>())
	{
		Sub->SetActive(this);
	}

	if (bShowExitHint)
	{
		World->GetTimerManager().SetTimer(HintTimer, this, &ANarrativeInspectCamera::ShowHint, FMath::Max(0.05f, BlendInSeconds * 0.8f), false);
	}
	if (bHidePawnWhileInspecting && InspectingPawn.IsValid())
	{
		World->GetTimerManager().SetTimer(HideTimer, this, &ANarrativeInspectCamera::HidePawnNow, FMath::Max(0.05f, BlendInSeconds), false);
	}

	if (!SetsBoolOnEnter.IsNone())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UNarrativeStateSubsystem* State = GI->GetSubsystem<UNarrativeStateSubsystem>())
			{
				State->SetBool(SetsBoolOnEnter, true);
			}
		}
	}

	UE_LOG(LogNarrativeInspect, Log, TEXT("'%s' entered (blend %.2fs)."), *GetName(), BlendInSeconds);
	OnInspectEntered.Broadcast(InspectingPawn.Get());
	return true;
}

bool ANarrativeInspectCamera::ExitInspect(bool bForce)
{
	UWorld* World = GetWorld();
	if (!bInspecting || bExiting || !World)
	{
		return false;
	}
	if (!bForce && (World->GetTimeSeconds() - EnteredAtTime) < ExitArmDelay)
	{
		return false;
	}

	bExiting = true;
	StopAmbience(false);
	HideHint();
	World->GetTimerManager().ClearTimer(HideTimer);
	if (bPawnHidden && InspectingPawn.IsValid())
	{
		InspectingPawn->SetActorHiddenInGame(false);
		bPawnHidden = false;
	}

	float Wait = 0.f;
	if (APlayerController* PC = Controller.Get())
	{
		AActor* Target = PreviousViewTarget.IsValid() ? PreviousViewTarget.Get() : static_cast<AActor*>(PC->GetPawn());
		if (Target)
		{
			PC->SetViewTargetWithBlend(Target, BlendOutSeconds, ToEngineBlend(BlendFunction), BlendExponent, false);
			Wait = BlendOutSeconds;
		}
	}

	if (Wait <= KINDA_SMALL_NUMBER)
	{
		FinishExit();
	}
	else
	{
		World->GetTimerManager().SetTimer(ExitTimer, this, &ANarrativeInspectCamera::FinishExit, Wait, false);
	}
	return true;
}

void ANarrativeInspectCamera::FinishExit()
{
	if (!bInspecting)
	{
		return;
	}
	UWorld* World = GetWorld();
	APawn* Pawn = InspectingPawn.Get();
	if (APlayerController* PC = Controller.Get())
	{
		DisableInput(PC);
		if (bLockedInput)
		{
			PC->SetIgnoreMoveInput(false);
			PC->SetIgnoreLookInput(false);
		}
	}
	bLockedInput = false;
	bInspecting = false;
	bExiting = false;
	SetActorTickEnabled(false);
	if (World)
	{
		if (UNarrativeInspectSubsystem* Sub = World->GetSubsystem<UNarrativeInspectSubsystem>())
		{
			Sub->ClearActive(this);
		}
	}
	if (!SetsBoolOnExit.IsNone())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UNarrativeStateSubsystem* State = GI->GetSubsystem<UNarrativeStateSubsystem>())
			{
				State->SetBool(SetsBoolOnExit, true);
			}
		}
	}
	UE_LOG(LogNarrativeInspect, Log, TEXT("'%s' exited."), *GetName());
	OnInspectExited.Broadcast(Pawn);
}

void ANarrativeInspectCamera::OnExitKeyPressed()
{
	ExitInspect(false);
}

void ANarrativeInspectCamera::OnLookYaw(float Value)
{
	if (!bInspecting || bExiting || !bAllowLookAround || FMath::IsNearlyZero(Value))
	{
		return;
	}
	TargetYaw = FMath::Clamp(TargetYaw + Value * LookSensitivity, -LookYawLimit, LookYawLimit);
}

void ANarrativeInspectCamera::OnLookPitch(float Value)
{
	if (!bInspecting || bExiting || !bAllowLookAround || FMath::IsNearlyZero(Value))
	{
		return;
	}
	TargetPitch = FMath::Clamp(TargetPitch + Value * LookSensitivity, -LookPitchLimit, LookPitchLimit);
}

void ANarrativeInspectCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bInspecting)
	{
		return;
	}
	if (bExiting)
	{
		// Drift the aim back to centre while blending out so the exit doesn't swing.
		TargetYaw = 0.f;
		TargetPitch = 0.f;
	}
	CurrentYaw = FMath::FInterpTo(CurrentYaw, TargetYaw, DeltaSeconds, LookSmoothing);
	CurrentPitch = FMath::FInterpTo(CurrentPitch, TargetPitch, DeltaSeconds, LookSmoothing);
	Camera->SetRelativeRotation(FRotator(CurrentPitch, CurrentYaw, 0.f));
}

// ── Ambience ────────────────────────────────────────────────────────────────

void ANarrativeInspectCamera::StartAmbience()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	bAmbientWanted = true;
	if (AmbientLoop)
	{
		if (!AmbientComp)
		{
			AmbientComp = UGameplayStatics::CreateSound2D(World, AmbientLoop, AmbientVolume, 1.f, 0.f, nullptr, false, false);
			if (AmbientComp)
			{
				// Restart on finish so the bed loops even if the sound asset isn't flagged as looping.
				AmbientComp->OnAudioFinished.AddDynamic(this, &ANarrativeInspectCamera::OnAmbientFinished);
			}
		}
		if (AmbientComp)
		{
			AmbientComp->SetVolumeMultiplier(AmbientVolume);
			if (AmbientLowPassHz > 0.f)
			{
				AmbientComp->SetLowPassFilterEnabled(true);
				AmbientComp->SetLowPassFilterFrequency(AmbientLowPassHz);
			}
			if (AmbientFadeInSeconds > KINDA_SMALL_NUMBER)
			{
				AmbientComp->FadeIn(AmbientFadeInSeconds, 1.f, 0.f);
			}
			else
			{
				AmbientComp->Play();
			}
		}
	}
	if (RandomSounds.Num() > 0)
	{
		ScheduleRandomSound(RandomFirstDelay);
	}
}

void ANarrativeInspectCamera::StopAmbience(bool bImmediate)
{
	bAmbientWanted = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RandomSoundTimer);
	}
	if (AmbientComp)
	{
		AmbientComp->OnAudioFinished.RemoveDynamic(this, &ANarrativeInspectCamera::OnAmbientFinished);
		if (bImmediate || AmbientFadeOutSeconds <= KINDA_SMALL_NUMBER)
		{
			AmbientComp->Stop();
		}
		else
		{
			AmbientComp->FadeOut(AmbientFadeOutSeconds, 0.f);
		}
	}
}

void ANarrativeInspectCamera::OnAmbientFinished()
{
	if (bAmbientWanted && AmbientComp)
	{
		AmbientComp->Play();
	}
}

void ANarrativeInspectCamera::ScheduleRandomSound(float Delay)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(RandomSoundTimer, this, &ANarrativeInspectCamera::PlayRandomSound, FMath::Max(0.05f, Delay), false);
	}
}

void ANarrativeInspectCamera::PlayRandomSound()
{
	UWorld* World = GetWorld();
	if (!World || !bAmbientWanted || RandomSounds.Num() == 0)
	{
		return;
	}
	int32 Index = FMath::RandRange(0, RandomSounds.Num() - 1);
	if (RandomSounds.Num() > 1 && Index == LastRandomIndex)
	{
		Index = (Index + 1 + FMath::RandRange(0, RandomSounds.Num() - 2)) % RandomSounds.Num();
	}
	LastRandomIndex = Index;
	if (USoundBase* Sound = RandomSounds[Index])
	{
		const float V = FMath::FRandRange(1.f - RandomVariation, 1.f + RandomVariation);
		const float P = FMath::FRandRange(1.f - RandomVariation, 1.f + RandomVariation);
		if (UAudioComponent* Gull = UGameplayStatics::CreateSound2D(World, Sound, RandomVolume * V, P, 0.f, nullptr, false, true))
		{
			if (RandomLowPassHz > 0.f)
			{
				Gull->SetLowPassFilterEnabled(true);
				Gull->SetLowPassFilterFrequency(RandomLowPassHz);
			}
			Gull->Play();
		}
	}
	const float Lo = FMath::Min(RandomMinInterval, RandomMaxInterval);
	const float Hi = FMath::Max(RandomMinInterval, RandomMaxInterval);
	ScheduleRandomSound(FMath::FRandRange(Lo, Hi));
}

void ANarrativeInspectCamera::HidePawnNow()
{
	if (bInspecting && !bExiting && InspectingPawn.IsValid())
	{
		InspectingPawn->SetActorHiddenInGame(true);
		bPawnHidden = true;
	}
}

void ANarrativeInspectCamera::ShowHint()
{
	if (!bInspecting || bExiting || HintWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	FText KeyLabel = FText::GetEmpty();
	for (const FKey& Key : ExitKeys)
	{
		if (Key.IsValid() && !Key.IsGamepadKey())
		{
			KeyLabel = Key.GetDisplayName();
			break;
		}
	}
	const FText Line = KeyLabel.IsEmpty() ? ExitHint : FText::Format(NSLOCTEXT("NarrativeBridge", "InspectHintFmt", "[{0}]  {1}"), KeyLabel, ExitHint);
	HintWidget = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 90.f))
		[
			SNew(STextBlock)
			.Text(Line)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
			.ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.92f))
			.ShadowOffset(FVector2D(1.5f, 1.5f))
			.ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f))
		];
	GEngine->GameViewport->AddViewportWidgetContent(HintWidget.ToSharedRef(), 40);
}

void ANarrativeInspectCamera::HideHint()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HintTimer);
	}
	if (HintWidget.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(HintWidget.ToSharedRef());
		}
		HintWidget.Reset();
	}
}

void ANarrativeInspectCamera::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopAmbience(true);
	if (bInspecting)
	{
		HideHint();
		if (bPawnHidden && InspectingPawn.IsValid())
		{
			InspectingPawn->SetActorHiddenInGame(false);
		}
		if (APlayerController* PC = Controller.Get())
		{
			if (bLockedInput)
			{
				PC->SetIgnoreMoveInput(false);
				PC->SetIgnoreLookInput(false);
			}
		}
		bInspecting = false;
		bLockedInput = false;
		if (UWorld* World = GetWorld())
		{
			if (UNarrativeInspectSubsystem* Sub = World->GetSubsystem<UNarrativeInspectSubsystem>())
			{
				Sub->ClearActive(this);
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
