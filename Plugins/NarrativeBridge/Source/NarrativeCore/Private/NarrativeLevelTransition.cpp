// Copyright Jacob Siler. All rights reserved.
//
// Rewritten in December 2026 from the recovered public API and its comments.
// The original source for this file was lost; not yet compiled or play-tested.

#include "NarrativeLevelTransition.h"
#include "NarrativeStateSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNarrativeTransition, Log, All);

ANarrativeLevelTransition::ANarrativeLevelTransition()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetBoxExtent(FVector(100.f, 100.f, 120.f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->ShapeColor = FColor(120, 220, 120, 255);
	SetRootComponent(Trigger);

	BlockedMessage = FText::FromString(TEXT("You can't leave yet."));
}

void ANarrativeLevelTransition::BeginPlay()
{
	Super::BeginPlay();

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &ANarrativeLevelTransition::OnTriggerBeginOverlap);

	if (ArmDelaySeconds > KINDA_SMALL_NUMBER)
	{
		GetWorldTimerManager().SetTimer(ArmTimer, this, &ANarrativeLevelTransition::Arm, ArmDelaySeconds, false);
	}
	else
	{
		bArmed = true;
	}
}

void ANarrativeLevelTransition::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ArmTimer);
	GetWorldTimerManager().ClearTimer(TravelTimer);
	Super::EndPlay(EndPlayReason);
}

void ANarrativeLevelTransition::Arm()
{
	bArmed = true;
}

bool ANarrativeLevelTransition::CanTransition() const
{
	if (!bEnabled || TargetLevel.IsNull())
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

void ANarrativeLevelTransition::OnTriggerBeginOverlap(UPrimitiveComponent* /*OverlappedComp*/, AActor* OtherActor,
	UPrimitiveComponent* /*OtherComp*/, int32 /*OtherBodyIndex*/, bool /*bFromSweep*/,
	const FHitResult& /*SweepResult*/)
{
	if (!bArmed || bTravelling)
	{
		return;
	}
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn)
	{
		return;
	}
	if (bPlayerOnly && !Pawn->IsPlayerControlled())
	{
		return;
	}
	TriggerTransition(Pawn);
}

bool ANarrativeLevelTransition::TriggerTransition(APawn* InstigatorPawn)
{
	if (bTravelling)
	{
		return false;
	}

	const FString Label = DebugLabel.IsEmpty() ? GetName() : DebugLabel;

	if (!CanTransition())
	{
		// A disabled exit or one with no target stays silent; only a failed gate tells the player.
		if (bEnabled && !TargetLevel.IsNull())
		{
			const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
			if (Now - LastBlockedMessageTime > 2.0)
			{
				LastBlockedMessageTime = Now;
				UE_LOG(LogNarrativeTransition, Log, TEXT("[%s] Blocked: '%s' is not set."),
					*Label, *RequiredBoolKey.ToString());
				OnTransitionBlocked.Broadcast(BlockedMessage);
			}
		}
		return false;
	}

	bTravelling = true;
	const FName LevelName(*TargetLevel.ToSoftObjectPath().GetLongPackageName());
	UE_LOG(LogNarrativeTransition, Log, TEXT("[%s] Travelling to %s (spawn tag '%s')."),
		*Label, *LevelName.ToString(), *TargetSpawnTag.ToString());
	OnTransitionStarted.Broadcast(LevelName);

	if (FadeSeconds > KINDA_SMALL_NUMBER)
	{
		APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr;
		if (!PC)
		{
			PC = UGameplayStatics::GetPlayerController(this, 0);
		}
		if (PC && PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, FadeSeconds, FLinearColor::Black, true, true);
		}
		GetWorldTimerManager().SetTimer(TravelTimer, this, &ANarrativeLevelTransition::DoTravel, FadeSeconds, false);
	}
	else
	{
		DoTravel();
	}
	return true;
}

void ANarrativeLevelTransition::DoTravel()
{
	TravelToLevel(this, TargetLevel, TargetSpawnTag);
}

void ANarrativeLevelTransition::TravelToLevel(const UObject* WorldContextObject, TSoftObjectPtr<UWorld> InTargetLevel,
	FName SpawnTag)
{
	if (InTargetLevel.IsNull())
	{
		UE_LOG(LogNarrativeTransition, Warning, TEXT("TravelToLevel called with no target level."));
		return;
	}

	const FString LevelPackage = InTargetLevel.ToSoftObjectPath().GetLongPackageName();

	// The spawn tag travels as the URL portal ("Map#Tag"). AGameModeBase::FindPlayerStart matches it
	// against each PlayerStart's Player Start Tag in the destination level.
	const FString TravelURL = SpawnTag.IsNone()
		? LevelPackage
		: FString::Printf(TEXT("%s#%s"), *LevelPackage, *SpawnTag.ToString());

	UGameplayStatics::OpenLevel(WorldContextObject, FName(*TravelURL), true);
}
