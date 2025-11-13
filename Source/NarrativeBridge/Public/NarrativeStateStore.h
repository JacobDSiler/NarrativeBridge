// NarrativeStateStore.h  (Runtime)
#pragma once
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "NarrativeStateStore.generated.h"

UCLASS(BlueprintType)
class NARRATIVEBRIDGE_API UNarrativeStateStore : public UObject
{
	GENERATED_BODY()
public:
	// Global store you can grab from anywhere
	static UNarrativeStateStore* Get(UWorld* World);

	// ---- Sets ----
	UFUNCTION(BlueprintCallable)
	void SetBool(FName Key, bool Value)  { BoolVars.FindOrAdd(Key) = Value; }
	UFUNCTION(BlueprintCallable)
	void SetInt (FName Key, int32 Value) { IntVars.FindOrAdd(Key)  = Value; }
	UFUNCTION(BlueprintCallable)
	void SetStr (FName Key, const FString& Value) { StrVars.FindOrAdd(Key) = Value; }

	// ---- Gets ----
	UFUNCTION(BlueprintCallable)
	bool  GetBool(FName Key, bool& bFound) const;
	UFUNCTION(BlueprintCallable)
	int32 GetInt (FName Key, bool& bFound) const;
	UFUNCTION(BlueprintCallable)
	FString GetStr(FName Key, bool& bFound) const;

	// ---- Evaluate simple expression “Var == value / != / > / <” ----
	bool Evaluate(const FString& Expression) const;

private:
	TMap<FName,bool>    BoolVars;
	TMap<FName,int32>   IntVars;
	TMap<FName,FString> StrVars;
};