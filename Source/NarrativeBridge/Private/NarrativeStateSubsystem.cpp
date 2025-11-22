 #include "NarrativeStateSubsystem.h"

#include "DialogueRunnerComponent.h"
#include "GameplayTagsManager.h"


static FString Trim(const FString& S)
{
    FString Out = S;
    Out.TrimStartAndEndInline();
    return Out;
}

bool UNarrativeStateSubsystem::EvaluateSimple(const FString& Expr) const
{
    FString Clean = Trim(Expr);
    if (Clean.IsEmpty()) return true;

    bool Result = EvalExpr(Clean);

    UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] EvaluateSimple \"%s\" => %s"),
        *Expr, Result ? TEXT("TRUE") : TEXT("FALSE"));

    return Result;
}


// Evaluate a simple comparison like "HasRing == true" or "Score >= 3"
bool UNarrativeStateSubsystem::EvalComparison(const FString& Expr) const
{
    FString Left, Right, Op;

    auto TrySplit = [&](const TCHAR* Token)
    {
        if (Expr.Contains(Token))
        {
            Expr.Split(Token, &Left, &Right);
            Op = Token;
            return true;
        }
        return false;
    };

    if (!( TrySplit(TEXT("==")) ||
           TrySplit(TEXT("!=")) ||
           TrySplit(TEXT(">=")) ||
           TrySplit(TEXT("<=")) ||
           TrySplit(TEXT(">"))  ||
           TrySplit(TEXT("<")) ))
    {
        UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] No operator in \"%s\""), *Expr);
        return false;
    }

    Left  = Trim(Left);
    Right = Trim(Right);

    // TAGS:  tag:TagName == true
    if (Left.StartsWith(TEXT("tag:"), ESearchCase::IgnoreCase))
    {
        FString TagName = Trim(Left.Mid(4));
        bool bHas = Tags.HasTag(FGameplayTag::RequestGameplayTag(*TagName));
        bool RVal = (Right.Equals(TEXT("true"), ESearchCase::IgnoreCase));
        bool OK = (Op == TEXT("==") ? (bHas == RVal) : (bHas != RVal));

        UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] TAG %s => %s"),
            *TagName, OK ? TEXT("TRUE") : TEXT("FALSE"));

        return OK;
    }

    // BOOL
    if (Facts.Bools.Contains(*Left))
    {
        bool LVal = Facts.Bools[*Left];
        bool RVal = Right.Equals(TEXT("true"), ESearchCase::IgnoreCase);

        bool OK = false;
        if (Op == TEXT("==")) OK = LVal == RVal;
        else if (Op == TEXT("!=")) OK = LVal != RVal;

        UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] BOOL %s => %s"),
            *Left, OK ? TEXT("TRUE") : TEXT("FALSE"));
        return OK;
    }

    // INT
    if (Facts.Ints.Contains(*Left))
    {
        int32 LVal = Facts.Ints[*Left];
        int32 RVal = FCString::Atoi(*Right);

        bool OK = false;
        if (Op == TEXT("==")) OK = (LVal == RVal);
        else if (Op == TEXT("!=")) OK = (LVal != RVal);
        else if (Op == TEXT(">"))  OK = (LVal >  RVal);
        else if (Op == TEXT("<"))  OK = (LVal <  RVal);
        else if (Op == TEXT(">=")) OK = (LVal >= RVal);
        else if (Op == TEXT("<=")) OK = (LVal <= RVal);

        UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] INT %s => %s"),
            *Left, OK ? TEXT("TRUE") : TEXT("FALSE"));
        return OK;
    }

    UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] Unknown variable \"%s\""), *Left);
    return false;
}

bool UNarrativeStateSubsystem::EvalExpr(const FString& Expr) const
{
    FString E = Trim(Expr);

    // NOT operator
    if (E.StartsWith(TEXT("!")))
    {
        FString Rest = Trim(E.Mid(1));
        bool Val = EvalExpr(Rest);
        UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] NOT \"%s\" => %s"),
            *Rest, Val ? TEXT("FALSE") : TEXT("TRUE"));
        return !Val;
    }

    // Parentheses
    int32 Open;
    while (E.FindChar('(', Open))
    {
        int32 Depth = 1;
        int32 Close = Open + 1;

        while (Close < E.Len() && Depth > 0)
        {
            if (E[Close] == '(') Depth++;
            else if (E[Close] == ')') Depth--;
            Close++;
        }
        Close--;

        FString Inside = E.Mid(Open+1, Close-Open-1);
        bool Val = EvalExpr(Inside);

        FString Before = E.Left(Open);
        FString After  = E.Mid(Close+1);

        E = Trim(Before + (Val ? TEXT("true") : TEXT("false")) + After);
    }

    // OR
    {
        FString L, R;
        if (E.Split(TEXT("||"), &L, &R))
        {
            bool A = EvalExpr(L);
            bool B = EvalExpr(R);
            UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] OR: \"%s\" || \"%s\" => %s"),
                *L, *R, (A||B) ? TEXT("TRUE") : TEXT("FALSE"));
            return A || B;
        }
    }

    // AND
    {
        FString L, R;
        if (E.Split(TEXT("&&"), &L, &R))
        {
            bool A = EvalExpr(L);
            bool B = EvalExpr(R);
            UE_LOG(LogTemp, Warning, TEXT("[NarrativeSubsystem] AND: \"%s\" && \"%s\" => %s"),
                *L, *R, (A&&B) ? TEXT("TRUE") : TEXT("FALSE"));
            return A && B;
        }
    }

    // Base-level comparison
    return EvalComparison(E);
}
