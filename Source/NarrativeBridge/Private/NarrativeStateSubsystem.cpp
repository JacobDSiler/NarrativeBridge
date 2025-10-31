 #include "NarrativeStateSubsystem.h"

#include "DialogueRunnerComponent.h"
#include "GameplayTagsManager.h"
static FString TrimWS(FString S){ S.TrimStartAndEndInline(); return S; }
bool UNarrativeStateSubsystem::EvaluateSimple(const FString& Expr) const
{
	if (Expr.IsEmpty()) return true;
	TArray<FString> OrBlocks; Expr.ParseIntoArray(OrBlocks, TEXT("||"), true);
	if (OrBlocks.Num()==0) OrBlocks.Add(Expr);
	for (FString OrBlock : OrBlocks)
	{
		bool AndOk = true;
		TArray<FString> AndTerms; OrBlock.ParseIntoArray(AndTerms, TEXT("&&"), true);
		if (AndTerms.Num()==0) AndTerms.Add(OrBlock);
		for (FString Term : AndTerms)
		{
			Term = TrimWS(Term);
			if (Term.StartsWith(TEXT("tag:")))
			{
				const FString TagStr = TrimWS(Term.Mid(4));
				if (!Tags.HasTag(FGameplayTag::RequestGameplayTag(*TagStr))) { AndOk=false; break; }
				continue;
			}
			FString LHS, RHS; FString Op;
			if      (Term.Split(TEXT("=="), &LHS, &RHS)) Op="==";
			else if (Term.Split(TEXT(">="), &LHS, &RHS)) Op=">=";
			else if (Term.Split(TEXT("<="), &LHS, &RHS)) Op="<=";
			else if (Term.Split(TEXT(">"),  &LHS, &RHS)) Op=">";
			else if (Term.Split(TEXT("<"),  &LHS, &RHS)) Op="<";
			else { AndOk=false; break; }
			LHS=TrimWS(LHS); RHS=TrimWS(RHS);
			if (Facts.Bools.Contains(*LHS))
			{
				const bool LV = Facts.Bools[*LHS];
				const bool RV = (RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase) || RHS==TEXT("1"));
				if (Op!="==" || LV!=RV) { AndOk=false; break; }
			}
			else if (Facts.Ints.Contains(*LHS))
			{
				const int32 LV = Facts.Ints[*LHS]; const int32 RV = FCString::Atoi(*RHS);
				const bool OK =
				  (Op=="==" && LV==RV) || (Op==">" && LV>RV) || (Op=="<" && LV<RV) ||
				  (Op==">=" && LV>=RV) || (Op=="<=" && LV<=RV);
				if (!OK){ AndOk=false; break; }
			}
			else { AndOk=false; break; }
		}
		if (AndOk) return true;
	}
	return false;
}