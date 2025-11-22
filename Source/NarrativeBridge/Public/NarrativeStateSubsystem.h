 #pragma once
 #include "CoreMinimal.h"
 #include "Subsystems/GameInstanceSubsystem.h"
 #include "GameplayTagContainer.h"
 #include "NarrativeStateSubsystem.generated.h"
 DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNarrativeChanged, FName, KeyOrTag);
 USTRUCT(BlueprintType)
 struct NARRATIVEBRIDGE_API FNB_Facts {
  GENERATED_BODY()
  UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName,int32> Ints;
  UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName,float> Floats;
  UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName,bool>  Bools;
  UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName,FString> Strings;
 };
 UCLASS()
 class NARRATIVEBRIDGE_API UNarrativeStateSubsystem : public UGameInstanceSubsystem
 {
  GENERATED_BODY()
 public:
  UPROPERTY(BlueprintReadOnly) FGameplayTagContainer Tags;
  UPROPERTY(BlueprintReadOnly) FNB_Facts Facts;
  UFUNCTION(BlueprintCallable) bool HasTag(FGameplayTag Tag) const { return Tags.HasTag(Tag); }
  UFUNCTION(BlueprintCallable) void AddTag(FGameplayTag Tag) { Tags.AddTag(Tag); OnChanged.Broadcast(Tag.GetTagName()); }
  UFUNCTION(BlueprintCallable) void RemoveTag(FGameplayTag Tag) { Tags.RemoveTag(Tag); OnChanged.Broadcast(Tag.GetTagName()); }
  UFUNCTION(BlueprintCallable) void SetBool(FName K, bool V){ Facts.Bools.FindOrAdd(K)=V; OnChanged.Broadcast(K); }
  UFUNCTION(BlueprintPure)  bool  GetBool(FName K) const { if (auto P=Facts.Bools.Find(K)) return *P; return false; }
  UFUNCTION(BlueprintCallable) void SetInt(FName K, int32 V){ Facts.Ints.FindOrAdd(K)=V; OnChanged.Broadcast(K); }
  UFUNCTION(BlueprintPure)  int32 GetInt(FName K) const { if (auto P=Facts.Ints.Find(K)) return *P; return 0; }
  UFUNCTION(BlueprintCallable) void SetFloat(FName K, float V){ Facts.Floats.FindOrAdd(K)=V; OnChanged.Broadcast(K); }
  UFUNCTION(BlueprintPure)  float GetFloat(FName K) const { if (auto P=Facts.Floats.Find(K)) return *P; return 0.f; }
  UFUNCTION(BlueprintCallable) void SetStr(FName K, const FString& V){ Facts.Strings.FindOrAdd(K)=V; OnChanged.Broadcast(K); }
  UFUNCTION(BlueprintPure)  FString GetStr(FName K) const { if (auto P=Facts.Strings.Find(K)) return *P; return TEXT(""); }
  // Tiny expression parser for "require" conditions
  UFUNCTION(BlueprintPure) bool EvaluateSimple(const FString& Expr) const;
  bool EvalComparison(const FString& Expr) const;
  bool EvalExpr(const FString& Expr) const;
  UPROPERTY(BlueprintAssignable) FOnNarrativeChanged OnChanged;
 };
