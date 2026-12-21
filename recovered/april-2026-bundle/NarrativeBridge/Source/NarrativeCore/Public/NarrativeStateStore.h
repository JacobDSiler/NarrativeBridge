// NarrativeStateStore.h  (Runtime)
#pragma once
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "NarrativeStateStore.generated.h"

UCLASS(BlueprintType)
class NARRATIVECORE_API UNarrativeStateStore : public UObject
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

        // Introspection helpers for editor/preview tooling (does not mutate runtime behavior)
        const TMap<FName, bool>&   GetBoolVars() const { return BoolVars; }
        const TMap<FName, int32>&  GetIntVars()  const { return IntVars; }
        const TMap<FName, FString>& GetStrVars() const { return StrVars; }

	// ---- Evaluate simple expression “Var == value / != / > / <” ----
	bool Evaluate(const FString& Expression) const;

private:
	TMap<FName,bool>    BoolVars;
	TMap<FName,int32>   IntVars;
	TMap<FName,FString> StrVars;
};