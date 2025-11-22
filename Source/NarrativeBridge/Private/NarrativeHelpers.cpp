#include "NarrativeHelpers.h"
#include "Kismet/GameplayStatics.h"

class UNarrativeStateStore;

void UNarrativeHelpers::SetNarrativeBool(UObject* WorldContext, FName Name, bool bValue)
{
	if (!WorldContext) return;

	UWorld* World = WorldContext->GetWorld();
	if (!World) return;

	if (UNarrativeStateStore* Store = UNarrativeStateStore::Get(World))
	{
		Store->SetBool(Name, bValue);
		UE_LOG(LogTemp, Log, TEXT("[NarrativeHelpers] %s = %s"),
			   *Name.ToString(), bValue ? TEXT("true") : TEXT("false"));
	}
}
