#pragma once

#include "CoreMinimal.h"
#include "NarrativeQuestSubsystem.h"
#include "UObject/NoExportTypes.h"
//#include "NarrativeQuestSubsystem.h" // for EQuestStageState and FQuestRuntimeState
#include "NarrativePreviewQuestStore.generated.h"



/**
 * Editor-only preview quest store.
 * Lets asset editors simulate quest lifecycle without requiring a GameInstanceSubsystem.
 */
UCLASS()
class NARRATIVECORE_API UNarrativePreviewQuestStore : public UObject
{

private:
	GENERATED_BODY()
	
	bool CheckSingleCondition(const FString& Condition);

public:

	/** Starts (or restarts) a quest by id */
	void StartQuest(FName QuestID);

	/** Marks the quest complete */
	void CompleteQuest(FName QuestID);

	/** Marks the quest failed */
	void FailQuest(FName QuestID);

	/** Abandons / cancels a quest */
	void AbandonQuest(FName QuestID);

	// Parses a condition string (e.g. "QuestState_Ring==None") and returns true/false
	bool CheckCondition(const FString& Condition);

	/** Retrieve current status */
	EQuestStageState GetQuestState(FName QuestID) const;

	/** Access all quest states (for UI/debugging) */
	const TMap<FName, FQuestRuntimeState>& GetQuestStates() const { return QuestStates; }

	/** Debug print to log */
	void DebugPrintQuests() const;
	
	/** Map of active quest states keyed by quest ID */
	TMap<FName, FQuestRuntimeState> QuestStates;

	void RemoveBool(FName Name)   { BoolVars.Remove(Name); }
	void RemoveInt(FName Name)    { IntVars.Remove(Name); }
	void RemoveString(FName Name) { StrVars.Remove(Name); }
	void RemoveQuest(FName Name)  { QuestStates.Remove(Name); }
    
	// Helper to rename a quest key while keeping its state
	void RenameQuest(FName OldName, FName NewName)
	{
		if (FQuestRuntimeState* OldState = QuestStates.Find(OldName))
		{
			FQuestRuntimeState StateCopy = *OldState;
			QuestStates.Remove(OldName);
			QuestStates.Add(NewName, StateCopy);
		}
	}

public:
	void ResetAllState()
	{
		QuestStates.Empty();
		BoolVars.Empty();
		IntVars.Empty();
		StrVars.Empty();
	}
	
	// Set variables
	void SetBool(FName Name, bool bValue)      { BoolVars.FindOrAdd(Name) = bValue; }
	void SetInt(FName Name, int32 Value)       { IntVars.FindOrAdd(Name) = Value; }
	void SetStr(FName Name, const FString& V)  { StrVars.FindOrAdd(Name) = V; }

	// Runtime evaluate rule syntax (already existed in your earlier code)
	void Evaluate(const FString& CommandText);
	
	// Get variables
	bool GetBool(FName Name) const
	{
		if (const bool* V = BoolVars.Find(Name)) return *V;
		return false;
	}

	int32 GetInt(FName Name) const
	{
		if (const int32* V = IntVars.Find(Name)) return *V;
		return 0;
	}

	FString GetStr(FName Name) const
	{
		if (const FString* V = StrVars.Find(Name)) return *V;
		return FString();
	}

	
	UPROPERTY()
	TMap<FName, bool> BoolVars;

	UPROPERTY()
	TMap<FName, int32> IntVars;

	UPROPERTY()
	TMap<FName, FString> StrVars;


	// --- Lightweight accessors used by the editor UI ---
	const TMap<FName, bool>&   GetBoolVars()  const { return BoolVars;  }
	const TMap<FName, int32>&  GetIntVars()   const { return IntVars;   }
	const TMap<FName, FString>&GetStrVars()   const { return StrVars;   }
	
};
