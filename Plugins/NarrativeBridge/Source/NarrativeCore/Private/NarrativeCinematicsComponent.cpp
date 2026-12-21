// Copyright Jacob Siler. All rights reserved.

#include "NarrativeCinematicsComponent.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "EngineUtils.h"


// ===========================================================================
// Constructor
// ===========================================================================
UNarrativeCinematicsComponent::UNarrativeCinematicsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}


// ===========================================================================
// BeginPlay — auto-discover runner, bind delegates
// ===========================================================================
void UNarrativeCinematicsComponent::BeginPlay()
{
	Super::BeginPlay();

	// Auto-discover DialogueRunnerComponent on the same actor
	if (!DialogueRunner)
	{
		DialogueRunner = GetOwner()->FindComponentByClass<UDialogueRunnerComponent>();
	}

	if (!DialogueRunner)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[NarrativeCinematics] No DialogueRunnerComponent found on '%s'. "
				"Assign one manually or add both components to the same actor."),
			*GetNameSafe(GetOwner()));
		return;
	}

	// Bind to per-page cinematic directive
	DialogueRunner->OnCinematic.AddDynamic(this, &UNarrativeCinematicsComponent::OnCinematicReceived);

	// Bind to tag-driven events for event-based camera/visibility control
	DialogueRunner->OnTag.AddDynamic(this, &UNarrativeCinematicsComponent::OnTagReceived);

	// Restore camera when conversation ends
	DialogueRunner->OnConversationFinished.AddDynamic(this, &UNarrativeCinematicsComponent::OnConversationEnded);
}


// ===========================================================================
// EndPlay — unbind delegates
// ===========================================================================
void UNarrativeCinematicsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (DialogueRunner)
	{
		DialogueRunner->OnCinematic.RemoveDynamic(this, &UNarrativeCinematicsComponent::OnCinematicReceived);
		DialogueRunner->OnTag.RemoveDynamic(this, &UNarrativeCinematicsComponent::OnTagReceived);
		DialogueRunner->OnConversationFinished.RemoveDynamic(this, &UNarrativeCinematicsComponent::OnConversationEnded);
	}

	Super::EndPlay(EndPlayReason);
}


// ===========================================================================
// Per-page cinematic directive callback
// ===========================================================================
void UNarrativeCinematicsComponent::OnCinematicReceived(const FNB_CinematicDirective& Directive)
{
	HandleCinematicDirective(Directive);
}


// ===========================================================================
// HandleCinematicDirective — orchestrates camera + visibility
// ===========================================================================
void UNarrativeCinematicsComponent::HandleCinematicDirective_Implementation(const FNB_CinematicDirective& Directive)
{
	// --- Auto-revert previous visibility ---
	if (bAutoRevertVisibility)
	{
		for (const FName& Tag : PreviousShowTags)
			SetActorTagVisibility(Tag, false);
		for (const FName& Tag : PreviousHideTags)
			SetActorTagVisibility(Tag, true);
	}

	// --- Camera switch ---
	if (!Directive.CameraTag.IsNone())
	{
		SwitchCamera(Directive.CameraTag, Directive.BlendTime);
	}

	// --- Camera shake ---
	if (Directive.CameraShake)
	{
		PlayShake(Directive.CameraShake, Directive.CameraShakeScale);
	}

	// --- Visibility: show ---
	for (const FName& Tag : Directive.ShowActorTags)
	{
		SetActorTagVisibility(Tag, true);
	}

	// --- Visibility: hide ---
	for (const FName& Tag : Directive.HideActorTags)
	{
		SetActorTagVisibility(Tag, false);
	}

	// Track for auto-revert
	PreviousShowTags = Directive.ShowActorTags;
	PreviousHideTags = Directive.HideActorTags;
}


// ===========================================================================
// SwitchCamera — find camera actor by tag, blend to it
// ===========================================================================
void UNarrativeCinematicsComponent::SwitchCamera_Implementation(FName ActorTag, float BlendTime)
{
	UWorld* World = GetWorld();
	if (!World) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;

	// Find an actor with the matching tag, PREFERRING one that is actually a camera.
	//
	// This used to take the first tagged actor of any type. Tags get reused liberally
	// on scenery, so a tag collision would point the view at a prop and wreck the
	// shot with no warning.
	AActor* TargetCamera = nullptr;
	AActor* TaggedFallback = nullptr;

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (!It->ActorHasTag(ActorTag))
		{
			continue;
		}

		if (It->FindComponentByClass<UCameraComponent>())
		{
			TargetCamera = *It;
			break;
		}

		if (!TaggedFallback)
		{
			TaggedFallback = *It;
		}
	}

	if (!TargetCamera && TaggedFallback)
	{
		TargetCamera = TaggedFallback;
		UE_LOG(LogTemp, Warning,
			TEXT("[NarrativeCinematics] Actor '%s' has tag '%s' but no camera component. "
				 "Using it anyway; if the shot looks wrong, check for a tag collision."),
			*GetNameSafe(TaggedFallback), *ActorTag.ToString());
	}

	if (!TargetCamera)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[NarrativeCinematics] No actor found with tag '%s' for camera switch."),
			*ActorTag.ToString());
		return;
	}

	// Remember what we are cutting away from, so it can be restored exactly.
	// Only on the FIRST switch of a sequence, or a second cut would cache the
	// dialogue camera as the thing to return to.
	if (!bCameraSwitched)
	{
		CachedViewTarget = PC->GetViewTarget();
	}

	// Blend or hard cut
	if (BlendTime <= 0.f)
	{
		PC->SetViewTargetWithBlend(TargetCamera, 0.f);
	}
	else
	{
		PC->SetViewTargetWithBlend(TargetCamera, BlendTime, EViewTargetBlendFunction::VTBlend_EaseInOut);
	}

	bCameraSwitched = true;

	UE_LOG(LogTemp, Log,
		TEXT("[NarrativeCinematics] Camera → '%s' (tag: %s, blend: %.2fs)"),
		*GetNameSafe(TargetCamera), *ActorTag.ToString(), BlendTime);
}


// ===========================================================================
// PlayShake — apply camera shake to local player
// ===========================================================================
void UNarrativeCinematicsComponent::PlayShake_Implementation(TSubclassOf<UCameraShakeBase> ShakeClass, float Scale)
{
	if (!ShakeClass) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;

	PC->PlayerCameraManager->StartCameraShake(ShakeClass, Scale);

	UE_LOG(LogTemp, Log,
		TEXT("[NarrativeCinematics] Camera shake '%s' (scale: %.2f)"),
		*ShakeClass->GetName(), Scale);
}


// ===========================================================================
// SetActorTagVisibility — show/hide all actors with the given tag
// ===========================================================================
void UNarrativeCinematicsComponent::SetActorTagVisibility_Implementation(FName ActorTag, bool bVisible)
{
	UWorld* World = GetWorld();
	if (!World) return;

	int32 Count = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(ActorTag))
		{
			It->SetActorHiddenInGame(!bVisible);
			Count++;
		}
	}

	UE_LOG(LogTemp, Log,
		TEXT("[NarrativeCinematics] %s %d actor(s) with tag '%s'"),
		bVisible ? TEXT("Showed") : TEXT("Hid"), Count, *ActorTag.ToString());
}


// ===========================================================================
// RestoreDefaultCamera — return to the player's pawn
// ===========================================================================
void UNarrativeCinematicsComponent::RestoreDefaultCamera()
{
	// Nothing was ever switched, so there is nothing to restore. Without this the
	// function fell through to PC->GetPawn() and forced the view target onto the
	// pawn even for projects that never use a dialogue camera -- destroying the
	// framing of any game whose camera is a level actor. That is the exact bug this
	// cache was added to fix, so it must not be reintroduced on the no-cut path.
	if (!bCameraSwitched) return;

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;

	// Restore what was actually in effect before the cut, not an assumed pawn camera.
	AActor* RestoreTo = CachedViewTarget.Get();

	if (!RestoreTo)
	{
		// The original target is gone (destroyed, or we were never told about it).
		// Falling back to the pawn is the old behaviour and is right for the common
		// 3D case; for a 2D game with no pawn camera there is nothing better to do,
		// and leaving the dialogue camera in place would be worse.
		RestoreTo = PC->GetPawn();
	}

	if (RestoreTo)
	{
		PC->SetViewTargetWithBlend(RestoreTo, 0.3f, EViewTargetBlendFunction::VTBlend_EaseInOut);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[NarrativeCinematics] No view target to restore to: the original was "
				 "destroyed and the controller has no pawn. The dialogue camera will stay active."));
	}

	CachedViewTarget.Reset();
	bCameraSwitched = false;
}


// ===========================================================================
// Event-driven tag processing (camera=, show=, hide=, shake=, blend=)
// ===========================================================================
void UNarrativeCinematicsComponent::OnTagReceived(FName Key, const FString& Value)
{
	const FString KeyStr = Key.ToString().ToLower();

	if (KeyStr == TEXT("camera"))
	{
		// "camera" tag: value is the actor tag to switch to
		const float Blend = (EventBlendOverride >= 0.f) ? EventBlendOverride : DefaultBlendTime;
		SwitchCamera(FName(*Value), Blend);
		EventBlendOverride = -1.f; // Reset after use
	}
	else if (KeyStr == TEXT("blend"))
	{
		// "blend" tag: set the blend time for the next event-driven camera switch
		EventBlendOverride = FCString::Atof(*Value);
	}
	else if (KeyStr == TEXT("show"))
	{
		// "show" tag: comma-separated actor tags to make visible
		TArray<FString> Tags;
		Value.ParseIntoArray(Tags, TEXT(","), true);
		for (FString& T : Tags)
		{
			T.TrimStartAndEndInline();
			if (!T.IsEmpty()) SetActorTagVisibility(FName(*T), true);
		}
	}
	else if (KeyStr == TEXT("hide"))
	{
		// "hide" tag: comma-separated actor tags to hide
		TArray<FString> Tags;
		Value.ParseIntoArray(Tags, TEXT(","), true);
		for (FString& T : Tags)
		{
			T.TrimStartAndEndInline();
			if (!T.IsEmpty()) SetActorTagVisibility(FName(*T), false);
		}
	}
	else if (KeyStr == TEXT("shake"))
	{
		// "shake" tag: value is the class path of a UCameraShakeBase subclass
		UClass* ShakeClass = LoadClass<UCameraShakeBase>(nullptr, *Value);
		if (ShakeClass)
		{
			PlayShake(ShakeClass, DefaultShakeScale);
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[NarrativeCinematics] Could not load shake class '%s'"), *Value);
		}
	}
	else if (KeyStr == TEXT("restorecamera"))
	{
		RestoreDefaultCamera();
	}
}


// ===========================================================================
// Conversation ended — restore camera if we switched
// ===========================================================================
void UNarrativeCinematicsComponent::OnConversationEnded(UDialogueRunnerComponent* Runner)
{
	if (bCameraSwitched)
	{
		RestoreDefaultCamera();
	}

	// Clear event-driven state
	EventBlendOverride = -1.f;
	PreviousShowTags.Empty();
	PreviousHideTags.Empty();
}
