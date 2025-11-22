// NarrativeStateStore.cpp
#include "NarrativeStateStore.h"
#include "Engine/GameInstance.h"

UNarrativeStateStore* UNarrativeStateStore::Get(UWorld* World)
{
    static UNarrativeStateStore* Singleton = nullptr;

    if (!Singleton)
    {
        Singleton = NewObject<UNarrativeStateStore>(GetTransientPackage());
        Singleton->AddToRoot(); // 🔒 prevent GC
        UE_LOG(LogTemp, Log, TEXT("[NarrativeStateStore] Created global store singleton."));
    }

    return Singleton;
}

void UNarrativeStateStore::ResetAll()
{
    BoolVars.Empty();
    IntVars.Empty();
    StrVars.Empty();

    UE_LOG(LogTemp, Log, TEXT("[NarrativeStateStore] ResetAll called - store cleared"));
}



bool UNarrativeStateStore::GetBool(FName Key, bool& bFound) const
{
    if (const bool* V = BoolVars.Find(Key)) { bFound = true; return *V; }
    bFound = false; return false;
}
int32 UNarrativeStateStore::GetInt(FName Key, bool& bFound) const
{
    if (const int32* V = IntVars.Find(Key)) { bFound = true; return *V; }
    bFound = false; return 0;
}
FString UNarrativeStateStore::GetStr(FName Key, bool& bFound) const
{
    if (const FString* V = StrVars.Find(Key)) { bFound = true; return *V; }
    bFound = false; return TEXT("");
}

#include "NarrativeStateStore.h"
#include "Misc/OutputDeviceDebug.h"

bool UNarrativeStateStore::Evaluate(const FString& Expr) const
{
    FString Full = Expr;
    Full.TrimStartAndEndInline();

    if (Full.IsEmpty())
        return true;

    // --- OR blocks:  A || B || C  -----------------------------------------
    TArray<FString> OrBlocks;
    Full.ParseIntoArray(OrBlocks, TEXT("||"), true);
    if (OrBlocks.Num() == 0)
        OrBlocks.Add(Full);

    for (FString OrBlock : OrBlocks)
    {
        OrBlock.TrimStartAndEndInline();
        bool bAndOk = true;

        // --- AND terms inside this OR block:  X && Y && Z -----------------
        TArray<FString> AndTerms;
        OrBlock.ParseIntoArray(AndTerms, TEXT("&&"), true);
        if (AndTerms.Num() == 0)
            AndTerms.Add(OrBlock);

        for (FString Term : AndTerms)
        {
            Term.TrimStartAndEndInline();
            if (Term.IsEmpty())
                continue;

            // Parse operator
            FString Left, Right, Op;
            auto TrySplit = [&](const TCHAR* Token) -> bool
            {
                if (Term.Contains(Token))
                {
                    Term.Split(Token, &Left, &Right);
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
                UE_LOG(LogTemp, Warning, TEXT("[Narrative] No operator in term '%s'"), *Term);
                bAndOk = false;
                break;
            }

            Left.TrimStartAndEndInline();
            Right.TrimStartAndEndInline();

            bool bThisTerm = false;

            // -----------------------------------------------------------------
            // 1) QuestState_*  (string, default "None" if never set)
            // -----------------------------------------------------------------
            if (Left.StartsWith(TEXT("QuestState_")))
            {
                bool bFoundStr = false;
                FString CurrentState;

                if (StrVars.Contains(*Left))
                {
                    CurrentState = GetStr(*Left, bFoundStr);
                }
                else
                {
                    // For untouched quests, treat as "None"
                    CurrentState = TEXT("None");
                }

                if (Op == TEXT("=="))
                    bThisTerm = CurrentState.Equals(Right, ESearchCase::IgnoreCase);
                else if (Op == TEXT("!="))
                    bThisTerm = !CurrentState.Equals(Right, ESearchCase::IgnoreCase);
                else
                    bThisTerm = false; // we only support == / != for quest states

                UE_LOG(LogTemp, Log,
                    TEXT("[Narrative] QuestState compare: %s (%s) %s %s => %s"),
                    *Left, *CurrentState, *Op, *Right,
                    bThisTerm ? TEXT("true") : TEXT("false"));
            }
            // -----------------------------------------------------------------
            // 2) INT vars
            // -----------------------------------------------------------------
            else if (IntVars.Contains(*Left))
            {
                bool bFound = false;
                int32 A = GetInt(*Left, bFound);
                int32 B = FCString::Atoi(*Right);

                if      (Op == TEXT("==")) bThisTerm = (A == B);
                else if (Op == TEXT("!=")) bThisTerm = (A != B);
                else if (Op == TEXT(">"))  bThisTerm = (A >  B);
                else if (Op == TEXT("<"))  bThisTerm = (A <  B);
                else if (Op == TEXT(">=")) bThisTerm = (A >= B);
                else if (Op == TEXT("<=")) bThisTerm = (A <= B);

                UE_LOG(LogTemp, Log,
                    TEXT("[Narrative] INT compare: %s (%d) %s %s => %s"),
                    *Left, A, *Op, *Right,
                    bThisTerm ? TEXT("true") : TEXT("false"));
            }
            // -----------------------------------------------------------------
            // 3) BOOL vars  (unknown bools default to false)
            // -----------------------------------------------------------------
            else if (BoolVars.Contains(*Left) ||
                     Right.Equals(TEXT("true"), ESearchCase::IgnoreCase) ||
                     Right.Equals(TEXT("false"), ESearchCase::IgnoreCase) ||
                     Right == TEXT("1") || Right == TEXT("0"))
            {
                bool bFound = false;
                bool A = false;

                if (BoolVars.Contains(*Left))
                {
                    A = GetBool(*Left, bFound);
                }
                else
                {
                    // Unknown bool like HasRing -> assume false by default
                    A = false;
                    UE_LOG(LogTemp, Log,
                        TEXT("[Narrative] Bool var '%s' missing, defaulting to false"), *Left);
                }

                bool B = Right.Equals(TEXT("true"), ESearchCase::IgnoreCase) || Right == TEXT("1");

                if      (Op == TEXT("==")) bThisTerm = (A == B);
                else if (Op == TEXT("!=")) bThisTerm = (A != B);
                else                       bThisTerm = false; // others unsupported for bool

                UE_LOG(LogTemp, Log,
                    TEXT("[Narrative] BOOL compare: %s (%s) %s %s => %s"),
                    *Left, A ? TEXT("true") : TEXT("false"),
                    *Op, *Right,
                    bThisTerm ? TEXT("true") : TEXT("false"));
            }
            // -----------------------------------------------------------------
            // 4) STRING vars
            // -----------------------------------------------------------------
            else if (StrVars.Contains(*Left))
            {
                bool bFound = false;
                FString A = GetStr(*Left, bFound);

                if      (Op == TEXT("==")) bThisTerm = A.Equals(Right, ESearchCase::IgnoreCase);
                else if (Op == TEXT("!=")) bThisTerm = !A.Equals(Right, ESearchCase::IgnoreCase);

                UE_LOG(LogTemp, Log,
                    TEXT("[Narrative] STR compare: %s ('%s') %s '%s' => %s"),
                    *Left, *A, *Op, *Right,
                    bThisTerm ? TEXT("true") : TEXT("false"));
            }
            // -----------------------------------------------------------------
            // 5) Unknown variable
            // -----------------------------------------------------------------
            else
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("[Narrative] Unknown variable '%s' in term '%s'"),
                    *Left, *Term);
                bThisTerm = false;
            }

            UE_LOG(LogTemp, Log,
                TEXT("[Narrative] Term '%s' => %s"),
                *Term, bThisTerm ? TEXT("true") : TEXT("false"));

            if (!bThisTerm)
            {
                bAndOk = false;
                break; // this OR block fails, try next OR block
            }
        }

        if (bAndOk)
            return true; // one OR block passed
    }

    return false;
}

bool UNarrativeStateStore::EvalExpr(const FString& Expr) const
{
    FString E = Expr;
    E.TrimStartAndEndInline();

    // --- Parentheses ---
    int32 OpenIndex;
    while (E.FindChar('(', OpenIndex))
    {
        int32 Depth = 1;
        int32 CloseIndex = OpenIndex + 1;

        while (CloseIndex < E.Len() && Depth > 0)
        {
            if (E[CloseIndex] == '(') Depth++;
            else if (E[CloseIndex] == ')') Depth--;
            CloseIndex++;
        }
        CloseIndex--;

        if (Depth != 0)
        {
            UE_LOG(LogTemp, Error, TEXT("[Narrative] Unbalanced parentheses in \"%s\""), *Expr);
            return false;
        }

        FString Inside = E.Mid(OpenIndex + 1, CloseIndex - OpenIndex - 1);
        bool InsideVal = EvalExpr(Inside);

        FString Before = E.Left(OpenIndex);
        FString After  = E.Mid(CloseIndex + 1);

        E = Before + (InsideVal ? TEXT("true") : TEXT("false")) + After;
        E.TrimStartAndEndInline();
    }

    // --- AND ---
    FString L, R;
    if (E.Split(TEXT("&&"), &L, &R))
    {
        bool A = EvalExpr(L);
        bool B = EvalExpr(R);
        UE_LOG(LogTemp, Warning, TEXT("[Narrative] AND: \"%s\" && \"%s\" => %s"),
            *L, *R, (A && B) ? TEXT("TRUE") : TEXT("FALSE"));
        return A && B;
    }

    // --- OR ---
    if (E.Split(TEXT("||"), &L, &R))
    {
        bool A = EvalExpr(L);
        bool B = EvalExpr(R);
        UE_LOG(LogTemp, Warning, TEXT("[Narrative] OR: \"%s\" || \"%s\" => %s"),
            *L, *R, (A || B) ? TEXT("TRUE") : TEXT("FALSE"));
        return A || B;
    }

    // Otherwise treat this as a simple comparison
    return EvalComparison(E);
}

bool UNarrativeStateStore::EvalComparison(const FString& Expr) const
{
    FString Left, Op, Right;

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

    if ( TrySplit(TEXT("==")) ||
         TrySplit(TEXT("!=")) ||
         TrySplit(TEXT(">=")) ||
         TrySplit(TEXT("<=")) ||
         TrySplit(TEXT(">"))  ||
         TrySplit(TEXT("<")) )
    {
        Left.TrimStartAndEndInline();
        Right.TrimStartAndEndInline();

        // Logging to see each base-level rule attempt
        UE_LOG(LogTemp, Warning, TEXT("[Narrative] Compare: \"%s\" %s \"%s\""),
               *Left, *Op, *Right);

        bool bFound = false;

        // INT
        if (IntVars.Contains(*Left))
        {
            int32 A = GetInt(*Left, bFound);
            int32 B = FCString::Atoi(*Right);

            bool Result = false;
            if (Op == "==") Result = (A == B);
            else if (Op == "!=") Result = (A != B);
            else if (Op == ">")  Result = (A >  B);
            else if (Op == "<")  Result = (A <  B);
            else if (Op == ">=") Result = (A >= B);
            else if (Op == "<=") Result = (A <= B);

            UE_LOG(LogTemp, Warning, TEXT("[Narrative] INT %s => %s"),
                   *Left, Result ? TEXT("TRUE") : TEXT("FALSE"));
            return Result;
        }

        // BOOL
        if (BoolVars.Contains(*Left))
        {
            bool A = GetBool(*Left, bFound);
            bool B = Right.Equals(TEXT("true"), ESearchCase::IgnoreCase);

            bool Result = false;
            if (Op == "==") Result = (A == B);
            else if (Op == "!=") Result = (A != B);

            UE_LOG(LogTemp, Warning, TEXT("[Narrative] BOOL %s => %s"),
                   *Left, Result ? TEXT("TRUE") : TEXT("FALSE"));
            return Result;
        }

        // STRING
        if (StrVars.Contains(*Left))
        {
            FString A = GetStr(*Left, bFound);
            bool Result = false;
            if (Op == "==") Result = A.Equals(Right, ESearchCase::IgnoreCase);
            else if (Op == "!=") Result = !A.Equals(Right, ESearchCase::IgnoreCase);

            UE_LOG(LogTemp, Warning, TEXT("[Narrative] STRING %s => %s"),
                   *Left, Result ? TEXT("TRUE") : TEXT("FALSE"));
            return Result;
        }

        UE_LOG(LogTemp, Warning, TEXT("[Narrative] Unknown variable \"%s\"."), *Left);
        return false;
    }

    UE_LOG(LogTemp, Warning, TEXT("[Narrative] No valid operator found in \"%s\""), *Expr);
    return false;
}
