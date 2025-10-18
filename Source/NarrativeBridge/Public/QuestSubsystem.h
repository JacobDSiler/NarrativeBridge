 #pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "QuestAsset.h"
#include "QuestSubsystem.generated.h"
UCLASS()
class NARRATIVEBRIDGE_API UQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	UPROPERTY() TMap<FName, int32> ObjectiveIndex;
	UPROPERTY() TSet<TObjectPtr<UQuestAsset>> ActiveQuests;
	
	UFUNCTION(BlueprintCallable)
	void StartQuest(UQuestAsset* Q);
	
	UFUNCTION(BlueprintPure)
	int32 GetObjectiveIndex(FName QuestId) const { if (auto P=ObjectiveIndex.Find(QuestId)) return *P; return INDEX_NONE; }
	
	virtual void Initialize(FSubsystemCollectionBase& Coll) override;
	
	UFUNCTION()
	void OnEvent(FName Name, const FNB_EventPayload& Payload);
	
	UFUNCTION()
	void OnStateChanged(FName Key);
	
private:
	void CheckAll();
	bool ConditionsPass(const FNB_QuestObjective& Obj) const;
	void ApplyActions(const TMap<FName,FString>& Actions) const;
};
