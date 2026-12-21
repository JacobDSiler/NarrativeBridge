 #include "BarkComponent.h"
#include "NarrativeStateSubsystem.h"
#include "Kismet/GameplayStatics.h"
bool UBarkComponent::TryPlayBark(const FGameplayTagContainer& WorldContextTags, FText& OutText)
{
	if (!BarkSet) return false;
	const double Now = FPlatformTime::Seconds();
	auto* GI = UGameplayStatics::GetGameInstance(this);
	auto* State = GI ? GI->GetSubsystem<UNarrativeStateSubsystem>() : nullptr;
	// Require global context tags first
	if (!BarkSet->ContextTags.IsEmpty())
	{
		bool bAllPresent = true;
		for (const FGameplayTag& T : BarkSet->ContextTags)
		{
			if (!WorldContextTags.HasTag(T))
			{
				bAllPresent = false;
				break;
			}
		}
		if (!bAllPresent) return false;
	}
	// Collect valid candidates
	TArray<int32> Candidates;
	int32 TotalWeight = 0;
	for (int32 i=0; i<BarkSet->Entries.Num(); ++i){
		const auto& E = BarkSet->Entries[i];
		if (Now < E.NextAllowedTime) continue;
		if (const FString* Req = E.Tags.Find("require"))
			if (State && !State->EvaluateSimple(*Req)) continue;
		Candidates.Add(i);
		TotalWeight += FMath::Max(1, E.Weight);
	}
	if (Candidates.Num()==0) return false;
	// Weighted pick
	int32 Ticket = FMath::RandRange(1, TotalWeight);
	int32 Picked = Candidates[0];
	for (int32 Idx : Candidates){
		const int32 W = FMath::Max(1, BarkSet->Entries[Idx].Weight);
		Ticket -= W;
		if (Ticket <= 0){ Picked = Idx; break; }
	}
	auto& Chosen = BarkSet->Entries[Picked];
	Chosen.NextAllowedTime = Now + Chosen.CooldownSeconds;
	OutText = Chosen.Text;
	return true;
}
