// DialogueDebugHelpers.h

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DialogueRunnerComponent.h"   // wherever FNB_DialogueLine is declared
#include "DialogueDebugHelpers.generated.h"

UCLASS()
class NARRATIVEBRIDGE_API UDialogueDebugHelpers : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable, Category="Dialogue|Debug")
	static void PrintDialogueLine(
		UPARAM(ref) const FNB_DialogueLine& Line,
		bool bPrintSpeaker = true,
		bool bPrintLineText = true,
		bool bPrintTags = true);

	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContext"), Category="Dialogue|Debug")
	static void PrintNarrativeStore(
		UObject* WorldContext,
		bool bPrintAll,
		bool bPrintKey,
		FName VariableName);

	UFUNCTION(BlueprintCallable, meta=(WorldContext="WorldContextObject"), Category="Dialogue|Debug")
	static void PrintQuestDebug(
		UObject* WorldContextObject,
		bool bPrintAll,
		bool bPrintQuest,
		FName QuestID);
};
