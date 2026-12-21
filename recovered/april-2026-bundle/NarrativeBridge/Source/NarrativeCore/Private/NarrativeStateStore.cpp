// NarrativeStateStore.cpp
#include "NarrativeStateStore.h"
#include "Engine/GameInstance.h"

UNarrativeStateStore* UNarrativeStateStore::Get(UWorld* World)
{
    static TWeakObjectPtr<UNarrativeStateStore> Singleton;
    if (!Singleton.IsValid())
        Singleton = NewObject<UNarrativeStateStore>(GetTransientPackage());
    return Singleton.Get();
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

bool UNarrativeStateStore::Evaluate(const FString& Expr) const
{
    // Example mini‑parser: “HasName==true” or “Score>3”
    FString Left, Op, Right;
    if (Expr.Contains(TEXT("==")))      Expr.Split(TEXT("=="), &Left, &Right), Op="==";
    else if (Expr.Contains(TEXT("!="))) Expr.Split(TEXT("!="), &Left, &Right), Op="!=";
    else if (Expr.Contains(TEXT(">="))) Expr.Split(TEXT(">="), &Left, &Right), Op=">=";
    else if (Expr.Contains(TEXT("<="))) Expr.Split(TEXT("<="), &Left, &Right), Op="<=";
    else if (Expr.Contains(TEXT(">")))  Expr.Split(TEXT(">"),  &Left, &Right), Op=">";
    else if (Expr.Contains(TEXT("<")))  Expr.Split(TEXT("<"),  &Left, &Right), Op="<";
    else return false;

    Left.TrimStartAndEndInline(); Right.TrimStartAndEndInline();

    bool bFound; 
    // Basic numeric comparison
    if (IntVars.Contains(*Left))
    {
        int32 A = GetInt(*Left,bFound);
        int32 B = FCString::Atoi(*Right);
        if (Op=="==") return A==B;
        if (Op=="!=") return A!=B;
        if (Op==">")  return A>B;
        if (Op=="<")  return A<B;
        if (Op==">=") return A>=B;
        if (Op=="<=") return A<=B;
    }
    // Bool
    if (BoolVars.Contains(*Left))
    {
        bool A = GetBool(*Left,bFound);
        bool B = Right.Equals(TEXT("true"),ESearchCase::IgnoreCase);
        if (Op=="==") return A==B;
        if (Op=="!=") return A!=B;
    }
    // String
    if (StrVars.Contains(*Left))
    {
        FString A = GetStr(*Left,bFound);
        if (Op=="==") return A.Equals(Right);
        if (Op=="!=") return !A.Equals(Right);
    }
    return false;
}