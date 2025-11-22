#include "DialogueDebugHelpers.h"

#include "NarrativeQuestSubsystem.h"
#include "NarrativeStateStore.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

void UDialogueDebugHelpers::PrintDialogueLine(const FNB_DialogueLine& Line,
                                              bool bPrintSpeaker,
                                              bool bPrintLineText,
                                              bool bPrintTags)
{
	if (!GEngine) return;

	FString Out;
	if (bPrintSpeaker)
		Out += FString::Printf(TEXT("Speaker: %s "), *Line.Speaker.ToString());

	if (bPrintLineText)
		Out += FString::Printf(TEXT("Line: \"%s\" "), *Line.Text.ToString());

	if (bPrintTags)
	{
		TArray<FString> TagPairs;
		for (const auto& KVP : Line.Tags)
			TagPairs.Add(FString::Printf(TEXT("%s=%s"), *KVP.Key.ToString(), *KVP.Value));
		Out += FString::Printf(TEXT("Tags: {%s} "), *FString::Join(TagPairs, TEXT(", ")));
	}

	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, Out);
	UE_LOG(LogTemp, Log, TEXT("[DialogueDebug] %s"), *Out);
}

void UDialogueDebugHelpers::PrintNarrativeStore(UObject* WorldContext,
                                               bool bPrintAll,
                                               bool bPrintKey,
                                               FName VariableName)
{
	if (!WorldContext) return;

	UWorld* World = WorldContext->GetWorld();
	if (!World || !GEngine) return;

	UNarrativeStateStore* Store = UNarrativeStateStore::Get(World);
	if (!Store)
	{
		UE_LOG(LogTemp, Warning, TEXT("[NarrativeDebug] StateStore not found"));
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("StateStore not found"));
		return;
	}

	// -------------------------------------------------------------------------
	//  Print a single variable
	// -------------------------------------------------------------------------
	if (bPrintKey && !VariableName.IsNone())
	{
		bool bFound = false;
		FString ValueStr;

		bool bVal   = Store->GetBool(VariableName, bFound);
		if (bFound) ValueStr = bVal ? TEXT("true") : TEXT("false");
		else {
			int32 iVal = Store->GetInt(VariableName, bFound);
			if (bFound) ValueStr = FString::FromInt(iVal);
			else {
				FString sVal = Store->GetStr(VariableName, bFound);
				if (bFound) ValueStr = sVal;
				else ValueStr = TEXT("<unset>");
			}
		}

		const FString Out = FString::Printf(TEXT("[NarrativeDebug] %s = %s"),
			*VariableName.ToString(), *ValueStr);
		UE_LOG(LogTemp, Log, TEXT("%s"), *Out);
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Cyan, Out);
		return;
	}

	// -------------------------------------------------------------------------
	//  Print all variables in the store
	// -------------------------------------------------------------------------
	if (bPrintAll)
	{
		TArray<FName> Keys;
		Store->GetAllKeys(Keys);     // your helper that gathers BoolVars / IntVars / StrVars

		UE_LOG(LogTemp, Log, TEXT("------ Narrative State Store ------"));
		for (const FName& Key : Keys)
		{
			bool bFound = false;
			FString ValueStr;

			bool bVal = Store->GetBool(Key, bFound);
			if (bFound)
				ValueStr = bVal ? TEXT("true") : TEXT("false");
			else {
				int32 iVal = Store->GetInt(Key, bFound);
				if (bFound)
					ValueStr = FString::FromInt(iVal);
				else {
					FString sVal = Store->GetStr(Key, bFound);
					if (bFound)
						ValueStr = sVal;
					else
						ValueStr = TEXT("<unset>");
				}
			}

			const FString Out = FString::Printf(TEXT("%s = %s"), *Key.ToString(), *ValueStr);
			UE_LOG(LogTemp, Log, TEXT("%s"), *Out);
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, Out);
		}
		UE_LOG(LogTemp, Log, TEXT("-----------------------------------"));
	}
}

void UDialogueDebugHelpers::PrintQuestDebug(UObject* WorldContextObject,
										   bool bPrintAll,
										   bool bPrintQuest,
										   FName QuestID)
{
	if (!WorldContextObject || !GEngine) return;

	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		if (UNarrativeQuestSubsystem* Quests = GI->GetSubsystem<UNarrativeQuestSubsystem>())
		{
			auto PrintLine = [&](FName Q, EQuestStageState State)
			{
				FString StateName = UEnum::GetValueAsString(State);
				FString Out = FString::Printf(TEXT("%s : %s"), *Q.ToString(), *StateName);
				UE_LOG(LogTemp, Log, TEXT("[QuestDebug] %s"), *Out);
				GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, Out);
			};

			if (bPrintQuest && !QuestID.IsNone())
			{
				EQuestStageState State = Quests->GetQuestState(QuestID);
				PrintLine(QuestID, State);
				return;
			}

			if (bPrintAll)
			{
				UE_LOG(LogTemp, Log, TEXT("------ Quest Subsystem ------"));
				for (const auto& Pair : Quests->GetQuestStates())
				{
					PrintLine(Pair.Key, Pair.Value.State);
				}
				UE_LOG(LogTemp, Log, TEXT("-----------------------------"));
			}
		}
	}
}
