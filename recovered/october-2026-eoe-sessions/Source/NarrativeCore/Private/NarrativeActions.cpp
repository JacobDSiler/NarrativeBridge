// Copyright Jacob Siler. All rights reserved.

#include "NarrativeActions.h"
#include "NarrativeEventSubsystem.h"

#include "Stats/Stats.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogNarrativeActions, Log, All);

namespace
{
	UNarrativeActionSubsystem* GetSub(const UObject* Ctx)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(Ctx, EGetWorldErrorMode::ReturnNull) : nullptr;
		return World ? World->GetSubsystem<UNarrativeActionSubsystem>() : nullptr;
	}

	float Smooth(float A) { A = FMath::Clamp(A, 0.f, 1.f); return A * A * (3.f - 2.f * A); }

	FString OptOr(const TMap<FString, FString>& O, const TCHAR* Key, const FString& Def = FString())
	{
		const FString* V = O.Find(Key);
		return V ? *V : Def;
	}
	float OptF(const TMap<FString, FString>& O, const TCHAR* Key, float Def)
	{
		const FString* V = O.Find(Key);
		return (V && V->IsNumeric()) ? FCString::Atof(**V) : Def;
	}

	void ParseScript(const FString& Script, TArray<FNarrativeActionStep>& Out)
	{
		FString Normalised = Script;
		Normalised.ReplaceInline(TEXT("\r"), TEXT(""));
		Normalised.ReplaceInline(TEXT("\n"), TEXT(";"));
		TArray<FString> Parts;
		Normalised.ParseIntoArray(Parts, TEXT(";"), true);
		for (FString Part : Parts)
		{
			Part.TrimStartAndEndInline();
			if (Part.IsEmpty()) continue;
			TArray<FString> Tokens;
			Part.ParseIntoArrayWS(Tokens);
			if (Tokens.Num() == 0) continue;

			const FString Verb = Tokens[0].ToLower();
			TArray<FString> Pos;
			TMap<FString, FString> Opt;
			for (int32 i = 1; i < Tokens.Num(); ++i)
			{
				FString K, V;
				if (Tokens[i].Split(TEXT("="), &K, &V) && !K.IsEmpty() && !Tokens[i].StartsWith(TEXT("/")))
				{
					Opt.Add(K.ToLower(), V);
				}
				else
				{
					Pos.Add(Tokens[i]);
				}
			}

			FNarrativeActionStep S;
			S.Radius = OptF(Opt, TEXT("radius"), 110.f);
			S.Speed = OptF(Opt, TEXT("speed"), 1.f);
			S.Timeout = OptF(Opt, TEXT("timeout"), 10.f);
			S.Rate = FMath::Max(0.05f, OptF(Opt, TEXT("rate"), 1.f));
			S.EventAt = OptF(Opt, TEXT("at"), 0.35f);
			S.Distance = OptF(Opt, TEXT("cm"), 45.f);
			S.bWait = !OptOr(Opt, TEXT("wait"), TEXT("true")).Equals(TEXT("false"), ESearchCase::IgnoreCase);
			const FString Ev = OptOr(Opt, TEXT("event"));
			if (!Ev.IsEmpty()) S.EventName = FName(*Ev);
			S.TargetName = OptOr(Opt, TEXT("target"));

			const FString LocStr = OptOr(Opt, TEXT("loc"));
			if (!LocStr.IsEmpty())
			{
				TArray<FString> C;
				LocStr.ParseIntoArray(C, TEXT(","), true);
				if (C.Num() >= 3)
				{
					S.Loc = FVector(FCString::Atof(*C[0]), FCString::Atof(*C[1]), FCString::Atof(*C[2]));
					S.bHasLoc = true;
				}
			}

			if (Verb == TEXT("moveto") || Verb == TEXT("walkto"))
			{
				S.Verb = FNarrativeActionStep::EVerb::MoveTo;
				if (Pos.Num() > 0) S.WhoName = Pos[0];
				if (Pos.Num() > 1) S.TargetName = Pos[1];
			}
			else if (Verb == TEXT("face") || Verb == TEXT("pointto"))
			{
				S.Verb = FNarrativeActionStep::EVerb::Face;
				S.Seconds = OptF(Opt, TEXT("seconds"), 0.4f);
				if (Pos.Num() > 0) S.WhoName = Pos[0];
				if (Pos.Num() > 1) S.TargetName = Pos[1];
			}
			else if (Verb == TEXT("anim") || Verb == TEXT("play"))
			{
				S.Verb = FNarrativeActionStep::EVerb::Anim;
				if (Pos.Num() > 0) S.WhoName = Pos[0];
				if (Pos.Num() > 1) S.AssetPath = Pos[1];
			}
			else if (Verb == TEXT("lunge"))
			{
				S.Verb = FNarrativeActionStep::EVerb::Lunge;
				S.Seconds = OptF(Opt, TEXT("seconds"), 0.3f);
				if (Pos.Num() > 0) S.WhoName = Pos[0];
				if (Pos.Num() > 1) S.TargetName = Pos[1];
			}
			else if (Verb == TEXT("wait"))
			{
				S.Verb = FNarrativeActionStep::EVerb::Wait;
				S.Seconds = Pos.Num() > 0 ? FCString::Atof(*Pos[0]) : 0.5f;
			}
			else if (Verb == TEXT("event"))
			{
				S.Verb = FNarrativeActionStep::EVerb::Event;
				if (Pos.Num() > 0) S.EventName = FName(*Pos[0]);
			}
			else
			{
				UE_LOG(LogNarrativeActions, Warning, TEXT("Unknown action verb '%s' in script '%s'."), *Verb, *Script);
				continue;
			}
			Out.Add(MoveTemp(S));
		}
	}
}

// ── Entry points ────────────────────────────────────────────────────────────

void UNarrativeActionSubsystem::RunScript(const UObject* WorldContext, const FString& Script, TFunction<void()> OnDone)
{
	UNarrativeActionSubsystem* Sub = GetSub(WorldContext);
	TArray<FNarrativeActionStep> Steps;
	ParseScript(Script, Steps);
	if (!Sub || Steps.Num() == 0)
	{
		if (!Sub) UE_LOG(LogNarrativeActions, Warning, TEXT("No world/subsystem for script '%s'."), *Script);
		if (OnDone) OnDone();
		return;
	}
	Sub->StartRun(MoveTemp(Steps), MoveTemp(OnDone));
}

bool UNarrativeActionSubsystem::IsBusy(const UObject* WorldContextObject)
{
	const UNarrativeActionSubsystem* Sub = GetSub(WorldContextObject);
	return Sub && Sub->Runs.Num() > 0;
}

void UNarrativeActionSubsystem::RunNarrativeScript(const UObject* WorldContextObject, const FString& Script, FNarrativeActionsDone OnDone)
{
	RunScript(WorldContextObject, Script, [OnDone]() { OnDone.ExecuteIfBound(); });
}

void UNarrativeActionSubsystem::MoveActorTo(const UObject* WorldContextObject, AActor* Who, AActor* Target, float Radius, FNarrativeActionsDone OnDone)
{
	UNarrativeActionSubsystem* Sub = GetSub(WorldContextObject);
	if (!Sub) { OnDone.ExecuteIfBound(); return; }
	TArray<FNarrativeActionStep> Steps;
	FNarrativeActionStep S;
	S.Verb = FNarrativeActionStep::EVerb::MoveTo;
	S.Who = Who; S.Target = Target; S.Radius = Radius;
	Steps.Add(MoveTemp(S));
	Sub->StartRun(MoveTemp(Steps), [OnDone]() { OnDone.ExecuteIfBound(); });
}

void UNarrativeActionSubsystem::FaceActorTo(const UObject* WorldContextObject, AActor* Who, AActor* Target, float Seconds, FNarrativeActionsDone OnDone)
{
	UNarrativeActionSubsystem* Sub = GetSub(WorldContextObject);
	if (!Sub) { OnDone.ExecuteIfBound(); return; }
	TArray<FNarrativeActionStep> Steps;
	FNarrativeActionStep S;
	S.Verb = FNarrativeActionStep::EVerb::Face;
	S.Who = Who; S.Target = Target; S.Seconds = Seconds;
	Steps.Add(MoveTemp(S));
	Sub->StartRun(MoveTemp(Steps), [OnDone]() { OnDone.ExecuteIfBound(); });
}

void UNarrativeActionSubsystem::PlayAnimationOnActor(const UObject* WorldContextObject, AActor* Who, UAnimationAsset* Animation, float Rate, FName EventName, float EventTime, FNarrativeActionsDone OnDone)
{
	UNarrativeActionSubsystem* Sub = GetSub(WorldContextObject);
	if (!Sub) { OnDone.ExecuteIfBound(); return; }
	TArray<FNarrativeActionStep> Steps;
	FNarrativeActionStep S;
	S.Verb = FNarrativeActionStep::EVerb::Anim;
	S.Who = Who; S.Asset = Animation; S.Rate = FMath::Max(0.05f, Rate);
	S.EventName = EventName; S.EventAt = EventTime;
	Steps.Add(MoveTemp(S));
	Sub->StartRun(MoveTemp(Steps), [OnDone]() { OnDone.ExecuteIfBound(); });
}

void UNarrativeActionSubsystem::StartRun(TArray<FNarrativeActionStep>&& Steps, TFunction<void()> OnDone)
{
	TSharedPtr<FNarrativeActionRun> Run = MakeShared<FNarrativeActionRun>();
	Run->Steps = MoveTemp(Steps);
	Run->OnDone = MoveTemp(OnDone);
	Runs.Add(Run);
	if (StepRun(*Run, 0.f))
	{
		Runs.Remove(Run);
		if (Run->OnDone) Run->OnDone();
	}
}

void UNarrativeActionSubsystem::Tick(float DeltaTime)
{
	if (Runs.Num() == 0) return;
	TArray<TSharedPtr<FNarrativeActionRun>> Copy = Runs;
	for (const TSharedPtr<FNarrativeActionRun>& Run : Copy)
	{
		if (StepRun(*Run, DeltaTime))
		{
			Runs.Remove(Run);
			if (Run->OnDone) Run->OnDone();
		}
	}
}

// ── Stepping ────────────────────────────────────────────────────────────────

bool UNarrativeActionSubsystem::StepRun(FNarrativeActionRun& Run, float Dt)
{
	int32 Guard = 0;
	while (Run.Index < Run.Steps.Num() && Guard++ < 32)
	{
		FNarrativeActionStep& S = Run.Steps[Run.Index];
		if (!S.bStarted)
		{
			S.bStarted = true;
			BeginStep(S);
		}
		if (!UpdateStep(S, Dt))
		{
			return false;
		}
		EndStep(S);
		++Run.Index;
		Dt = 0.f;
	}
	return Run.Index >= Run.Steps.Num();
}

AActor* UNarrativeActionSubsystem::ResolveActor(const FString& Name) const
{
	UWorld* World = GetWorld();
	if (!World || Name.IsEmpty()) return nullptr;
	if (Name.Equals(TEXT("player"), ESearchCase::IgnoreCase) || Name.Equals(TEXT("me"), ESearchCase::IgnoreCase))
	{
		return UGameplayStatics::GetPlayerPawn(World, 0);
	}
	const FName AsName(*Name);
	AActor* ByName = nullptr;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* A = *It;
		if (A->ActorHasTag(AsName)) return A;
		if (!ByName)
		{
			if (A->GetFName().ToString().Equals(Name, ESearchCase::IgnoreCase)
#if WITH_EDITOR
				|| A->GetActorLabel().Equals(Name, ESearchCase::IgnoreCase)
#endif
				)
			{
				ByName = A;
			}
		}
	}
	return ByName;
}

void UNarrativeActionSubsystem::FireEvent(FName Name)
{
	if (Name.IsNone()) return;
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UNarrativeEventSubsystem* Bus = GI ? GI->GetSubsystem<UNarrativeEventSubsystem>() : nullptr)
	{
		FNB_EventPayload P;
		Bus->BroadcastEvent(Name, P);
	}
}

void UNarrativeActionSubsystem::SetYaw(AActor* A, float Yaw) const
{
	if (!A) return;
	FRotator R = A->GetActorRotation();
	R.Yaw = Yaw;
	A->SetActorRotation(R);
	if (const APawn* P = Cast<APawn>(A))
	{
		if (AController* C = P->GetController())
		{
			FRotator CR = C->GetControlRotation();
			CR.Yaw = Yaw;
			C->SetControlRotation(CR);
		}
	}
}

void UNarrativeActionSubsystem::BeginStep(FNarrativeActionStep& S)
{
	if (!S.Who.IsValid() && !S.WhoName.IsEmpty()) S.Who = ResolveActor(S.WhoName);
	if (!S.Target.IsValid() && !S.TargetName.IsEmpty()) S.Target = ResolveActor(S.TargetName);

	const bool bNeedsWho = S.Verb != FNarrativeActionStep::EVerb::Wait && S.Verb != FNarrativeActionStep::EVerb::Event;
	if (bNeedsWho && !S.Who.IsValid())
	{
		UE_LOG(LogNarrativeActions, Warning, TEXT("Action skipped: actor '%s' not found."), *S.WhoName);
		S.bFailed = true;
		return;
	}
	const bool bNeedsTarget = S.Verb == FNarrativeActionStep::EVerb::MoveTo || S.Verb == FNarrativeActionStep::EVerb::Face || S.Verb == FNarrativeActionStep::EVerb::Lunge;
	if (bNeedsTarget && !S.Target.IsValid() && !S.bHasLoc)
	{
		UE_LOG(LogNarrativeActions, Warning, TEXT("Action skipped: target '%s' not found."), *S.TargetName);
		S.bFailed = true;
		return;
	}

	AActor* A = S.Who.Get();
	if (A) { S.StartYaw = A->GetActorRotation().Yaw; S.StartLoc = A->GetActorLocation(); }

	switch (S.Verb)
	{
	case FNarrativeActionStep::EVerb::Anim:
	{
		if (!S.Asset.IsValid() && !S.AssetPath.IsEmpty())
		{
			S.Asset = Cast<UAnimationAsset>(StaticLoadObject(UAnimationAsset::StaticClass(), nullptr, *S.AssetPath));
		}
		USkeletalMeshComponent* Mesh = A ? A->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
		UAnimationAsset* Anim = S.Asset.Get();
		if (Anim && Mesh)
		{
			UAnimInstance* AI = Mesh->GetAnimInstance();
			if (UAnimMontage* Montage = Cast<UAnimMontage>(Anim))
			{
				if (AI)
				{
					AI->Montage_Play(Montage, S.Rate);
					S.Duration = Montage->GetPlayLength() / S.Rate;
				}
			}
			else if (UAnimSequenceBase* Seq = Cast<UAnimSequenceBase>(Anim))
			{
				if (AI && Mesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint)
				{
					AI->PlaySlotAnimationAsDynamicMontage(Seq, FName("DefaultSlot"), 0.1f, 0.1f, S.Rate);
				}
				else
				{
					S.PrevAnimMode = (uint8)Mesh->GetAnimationMode();
					S.bSingleNode = true;
					Mesh->PlayAnimation(Seq, false);
					Mesh->SetPlayRate(S.Rate);
				}
				S.Duration = Seq->GetPlayLength() / S.Rate;
			}
		}
		if (S.Duration <= 0.f)
		{
			// Nothing playable: still give the beat a body so the story reads.
			S.Duration = FMath::Max(0.4f, S.EventAt + 0.15f);
			S.bFallbackLunge = S.Target.IsValid();
			if (!Anim) UE_LOG(LogNarrativeActions, Log, TEXT("Animation '%s' not available - %s."), *S.AssetPath, S.bFallbackLunge ? TEXT("using a lunge") : TEXT("holding the beat"));
		}
		break;
	}
	case FNarrativeActionStep::EVerb::Lunge:
		S.Duration = FMath::Max(0.05f, S.Seconds);
		break;
	case FNarrativeActionStep::EVerb::Wait:
		S.Duration = FMath::Max(0.f, S.Seconds);
		break;
	default:
		break;
	}
}

void UNarrativeActionSubsystem::ApplyLunge(FNarrativeActionStep& S, float Alpha)
{
	AActor* A = S.Who.Get();
	if (!A || !S.Target.IsValid()) return;
	FVector Dir = S.Target->GetActorLocation() - S.StartLoc;
	Dir.Z = 0.f;
	if (!Dir.Normalize()) return;
	const float Out = 0.4f;
	const float Offset = Alpha < Out ? Smooth(Alpha / Out) : 1.f - Smooth((Alpha - Out) / (1.f - Out));
	A->SetActorLocation(S.StartLoc + Dir * S.Distance * Offset, true);
}

bool UNarrativeActionSubsystem::UpdateStep(FNarrativeActionStep& S, float Dt)
{
	if (S.bFailed) return true;
	AActor* A = S.Who.Get();
	S.Elapsed += Dt;

	switch (S.Verb)
	{
	case FNarrativeActionStep::EVerb::Event:
		FireEvent(S.EventName);
		return true;

	case FNarrativeActionStep::EVerb::Wait:
		return S.Elapsed >= S.Duration;

	case FNarrativeActionStep::EVerb::Face:
	{
		if (!A) return true;
		const FVector To = (S.bHasLoc ? S.Loc : (S.Target.IsValid() ? S.Target->GetActorLocation() : A->GetActorLocation())) - A->GetActorLocation();
		const float TargetYaw = FVector(To.X, To.Y, 0.f).Rotation().Yaw;
		const float Alpha = S.Seconds <= KINDA_SMALL_NUMBER ? 1.f : Smooth(S.Elapsed / S.Seconds);
		SetYaw(A, S.StartYaw + FMath::FindDeltaAngleDegrees(S.StartYaw, TargetYaw) * Alpha);
		return S.Elapsed >= S.Seconds;
	}

	case FNarrativeActionStep::EVerb::MoveTo:
	{
		if (!A) return true;
		const FVector Goal = S.bHasLoc ? S.Loc : (S.Target.IsValid() ? S.Target->GetActorLocation() : A->GetActorLocation());
		FVector To = Goal - A->GetActorLocation();
		To.Z = 0.f;
		const float D = To.Size();
		if (D <= S.Radius)
		{
			return true;
		}
		if (S.Elapsed > S.Timeout)
		{
			UE_LOG(LogNarrativeActions, Warning, TEXT("moveto '%s' timed out %.0fcm short."), *S.WhoName, D - S.Radius);
			return true;
		}
		if (D < S.BestDist - 4.f) { S.BestDist = D; S.StuckTime = 0.f; }
		else if (Dt > 0.f) { S.StuckTime += Dt; }
		if (S.StuckTime > 1.5f)
		{
			UE_LOG(LogNarrativeActions, Warning, TEXT("moveto '%s' blocked %.0fcm short; carrying on."), *S.WhoName, D - S.Radius);
			return true;
		}
		const FVector Dir = To / D;
		const float Yaw = A->GetActorRotation().Yaw;
		const float NewYaw = FMath::FixedTurn(Yaw, Dir.Rotation().Yaw, 540.f * FMath::Max(Dt, 0.001f));
		SetYaw(A, NewYaw);
		if (APawn* P = Cast<APawn>(A))
		{
			P->AddMovementInput(Dir, S.Speed, true);
		}
		else
		{
			A->AddActorWorldOffset(Dir * 200.f * S.Speed * Dt, true);
		}
		return false;
	}

	case FNarrativeActionStep::EVerb::Lunge:
	{
		const float Alpha = S.Elapsed / S.Duration;
		ApplyLunge(S, FMath::Min(Alpha, 1.f));
		if (!S.bEventFired && !S.EventName.IsNone() && S.Elapsed >= S.Duration * 0.4f)
		{
			S.bEventFired = true;
			FireEvent(S.EventName);
		}
		return S.Elapsed >= S.Duration;
	}

	case FNarrativeActionStep::EVerb::Anim:
	{
		if (S.bFallbackLunge)
		{
			ApplyLunge(S, FMath::Min(S.Elapsed / S.Duration, 1.f));
		}
		if (!S.bEventFired && S.Elapsed >= S.EventAt)
		{
			S.bEventFired = true;
			FireEvent(S.EventName);
		}
		if (!S.bWait && S.bEventFired) return true;
		return S.Elapsed >= S.Duration;
	}
	}
	return true;
}

void UNarrativeActionSubsystem::EndStep(FNarrativeActionStep& S)
{
	if (S.Verb == FNarrativeActionStep::EVerb::Anim)
	{
		if (!S.bEventFired && !S.bFailed) { S.bEventFired = true; FireEvent(S.EventName); }
		if (S.bSingleNode && S.Who.IsValid() && S.Elapsed >= S.Duration)
		{
			if (USkeletalMeshComponent* Mesh = S.Who->FindComponentByClass<USkeletalMeshComponent>())
			{
				Mesh->SetAnimationMode((EAnimationMode::Type)S.PrevAnimMode);
				Mesh->InitAnim(true);
			}
		}
	}
	if (S.Verb == FNarrativeActionStep::EVerb::Lunge && S.Who.IsValid() && !S.bFailed)
	{
		ApplyLunge(S, 1.f);
	}
}
