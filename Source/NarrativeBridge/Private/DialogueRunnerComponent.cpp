 #include "DialogueRunnerComponent.h"
 #include "NarrativeStateSubsystem.h"
 #include "NarrativeEventSubsystem.h"
 #include "Kismet/GameplayStatics.h"

 static UNarrativeStateSubsystem* NB_GetState(const UObject* WorldCtx){
    if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldCtx))
        return GI->GetSubsystem<UNarrativeStateSubsystem>();
    return nullptr;
 }
 static UNarrativeEventSubsystem* NB_GetBus(const UObject* WorldCtx){
    if (const UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldCtx))
        return GI->GetSubsystem<UNarrativeEventSubsystem>();
    return nullptr;
 }
 void UDialogueRunnerComponent::StartConversation(FName PageId)
 {
     if (!Conversation)
     {
         UE_LOG(LogTemp, Warning, TEXT("DialogueRunner: No Conversation set."));
         return;
     }

     OnConversationStarted.Broadcast();

     const FName Start = PageId.IsNone() ? Conversation->StartPageId : PageId;

     Current = Conversation->FindPage(Start);
     LineCursor = 0;

     if (Current)
     {
         ApplyTags(Current->Tags);
         Advance();
     }
 }
 void UDialogueRunnerComponent::Advance()
 {
    if (!Current) return;
    // Emit one visible line at a time
    while (Current && LineCursor < Current->Lines.Num()){
        const FNB_DialogueLine& L = Current->Lines[LineCursor++];
        if (!PassesRequire(L.Tags)) continue;
        ApplySetOrEvent(L.Tags);
        OnLine.Broadcast(L);
        return; // stop after a line (UI drives next Advance)
    }
    // Lines done: show choices or auto-goto
    if (Current->Choices.Num() > 0){
        TArray<FNB_DialogueChoice> Visible;
        Visible.Reserve(Current->Choices.Num());
        for (const auto& C : Current->Choices)
            if (PassesRequire(C.Tags)) Visible.Add(C);
        OnChoices.Broadcast(Visible);
    } else {
        if (const FString* Goto = Current->Tags.Find("goto")){
            Current = Conversation->FindPage(FName(**Goto));
            LineCursor = 0;
            if (Current){ ApplyTags(Current->Tags); Advance(); }
        } else {
            Current = nullptr; // end
        }
    }
     if (!Current)
     {
         OnConversationFinished.Broadcast();
     }
 }
 void UDialogueRunnerComponent::Choose(int32 Index)
 {
    if (!Current || Current->Choices.Num()==0) return;
    // Rebuild the visible list to map UI index correctly
    TArray<const FNB_DialogueChoice*> Visible;
    for (const auto& C : Current->Choices)
        if (PassesRequire(C.Tags)) Visible.Add(&C);
    if (!Visible.IsValidIndex(Index)) return;
    const FNB_DialogueChoice* Choice = Visible[Index];
    ApplySetOrEvent(Choice->Tags);
    if (const FString* Goto = Choice->Tags.Find("goto")){
        Current = Conversation->FindPage(FName(**Goto));
        LineCursor = 0;
        if (Current){ ApplyTags(Current->Tags); Advance(); }
    } else {
        Current = nullptr;
    }
 }
 bool UDialogueRunnerComponent::PassesRequire(const TMap<FName,FString>& Tags) const
 {
    if (const FString* Req = Tags.Find("require"))
        if (const auto* S = NB_GetState(this)) return S->EvaluateSimple(*Req);
    return true;
 }
 void UDialogueRunnerComponent::ApplySetOrEvent(const TMap<FName,FString>& Tags) const
 {
    if (auto* S = NB_GetState(this)){
        if (const FString* Set = Tags.Find("set")){
            // Minimal syntax support: "key=3", "flag=true", "score+=1"
            FString LHS, RHS;
            if (Set->Split(TEXT("="), &LHS, &RHS)){
                LHS.TrimStartAndEndInline(); RHS.TrimStartAndEndInline();
                // +=
                if (LHS.Contains(TEXT("+="))){
                    FString Key = LHS.Replace(TEXT("+="), TEXT(""));
                    const int32 Cur = S->GetInt(*Key);
                    S->SetInt(*Key, Cur + FCString::Atoi(*RHS));
                }
                else if (RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase) || RHS.Equals(TEXT("false"), ESearchCase::IgnoreCase)){
                    S->SetBool(*LHS, RHS.Equals(TEXT("true"), ESearchCase::IgnoreCase));
                }
                else {
                    // int or fallback string
                    if (RHS.IsNumeric()) S->SetInt(*LHS, FCString::Atoi(*RHS));
                    else S->SetStr(*LHS, RHS);
    }
        }
            }
                }
     if (const FString* Ev = Tags.Find("event"))
     {
         if (auto* Bus = NB_GetBus(this))
         {
             FNB_EventPayload Payload;
             // Optional: parse extra tag pairs into Payload.Data.Add(...)
             Bus->BroadcastEvent(FName(**Ev), Payload);
         }
     }

    // Forward all tags to UI
    for (const auto& KVP : Tags) OnTag.Broadcast(KVP.Key, KVP.Value);
 }
 void UDialogueRunnerComponent::ApplyTags(const TMap<FName,FString>& Tags)
 {
    ApplySetOrEvent(Tags);
 }
