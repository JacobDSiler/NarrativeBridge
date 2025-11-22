#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "NarrativeStateStore.h"
#include "NarrativeHelpers.generated.h"

UCLASS()
class NARRATIVEBRIDGE_API UNarrativeHelpers : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/** Set a Narrative State Bool globally (accessible to Dialogue system) */
	UFUNCTION(BlueprintCallable, Category="Narrative|State")
	static void SetNarrativeBool(UObject* WorldContext, FName Name, bool bValue);
};