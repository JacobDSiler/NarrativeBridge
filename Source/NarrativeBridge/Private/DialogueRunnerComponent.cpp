 #include "DialogueRunnerComponent.h"
 #include "NarrativeStateSubsystem.h"
 #include "NarrativeEventSubsystem.h"
 #include "Kismet/GameplayStatics.h"

// --- CONTEXT ---
//
// Unreal Engine 5 C++ project using NarrativeBridge dialogue system.
//
// I have these classes & files existing in the runtime module:
//
// ─ UDialogueRunnerComponent          (DialogueRunnerComponent.h / .cpp)
//     • Runs a UConversationMock (pages, lines, choices)
//     • Fires event delegates when a conversation starts, finishes, shows a line, etc.
//
// ─ ADialoguePlayerController         (DialoguePlayerController.h / .cpp)
//     • Custom PlayerController for dialogue sequences.
//     • Owns a UDialogueUIManager instance (created with NewObject<UDialogueUIManager>(this)).
//     • Should receive notifications from the DialogueRunner and call ShowDialogue(Runner) / HideDialogue().
//
// ─ UDialogueUIManager                (DialogueUIManager.h / .cpp)
//     • UObject wrapper for the SDialogueMenu Slate widget.
//     • Handles creation of the UI + input‑mode switching.
//
// ─ ANBTestBootstrap                  (NBTestBootstrap.h / .cpp)
//     • Spawns a DialogueRunnerComponent in BeginPlay.
//     • Binds its events to the current ADialoguePlayerController.
//     • Calls StartConversation(NAME_None) to begin a test dialogue.
//
// Currently the output log prints:
//     "PlayerController: DialogueStarted from None"
// meaning that the UDialogueRunnerComponent pointer passed through the event is null,
// so the UI never appears.
//
// --- INSTRUCTIONS FOR COPILOT ---
//
// 1. In UDialogueRunnerComponent.h:
//      • Declare dynamic multicast delegates that carry the Runner instance:
//
//            DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationStarted, UDialogueRunnerComponent*, Runner);
//            DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FNB_OnConversationFinished, UDialogueRunnerComponent*, Runner);
//
//      • Add them as UPROPERTY(BlueprintAssignable) members of the class.
//
// 2. In UDialogueRunnerComponent.cpp:
//      • At the top of StartConversation(), broadcast the non‑null Runner pointer:
//
//            OnConversationStarted.Broadcast(this);
//
//      • When the conversation ends (Current == nullptr), broadcast:
//
//            OnConversationFinished.Broadcast(this);
//
// 3. In DialoguePlayerController.h:
//      • Add these two handler functions with matching signatures:
//
//            UFUNCTION()
//            void HandleDialogueStarted(UDialogueRunnerComponent* Runner);
//
//            UFUNCTION()
//            void HandleDialogueFinished(UDialogueRunnerComponent* Runner);
//
//      • Ensure there are already public BlueprintCallable methods:
//
//            void ShowDialogue(UDialogueRunnerComponent* Runner);
//            void HideDialogue();
//
//      • Keep a private UPROPERTY()
//            UDialogueUIManager* DialogueUIManager;
//        for reuse between conversations.
//
// 4. In DialoguePlayerController.cpp:
//      • Implement the handlers:
//
//            void ADialoguePlayerController::HandleDialogueStarted(UDialogueRunnerComponent* Runner)
//            {
//                UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueStarted from %s"), *GetNameSafe(Runner));
//                if (!DialogueUIManager)
//                {
//                    DialogueUIManager = NewObject<UDialogueUIManager>(this);
//                    DialogueUIManager->Initialize(this);
//                }
//                if (DialogueUIManager && Runner)
//                {
//                    DialogueUIManager->ShowDialogue(Runner);
//                }
//            }
//
//            void ADialoguePlayerController::HandleDialogueFinished(UDialogueRunnerComponent* Runner)
//            {
//                UE_LOG(LogTemp, Warning, TEXT("DialoguePlayerController: DialogueFinished from %s"), *GetNameSafe(Runner));
//                if (DialogueUIManager)
//                {
//                    DialogueUIManager->HideDialogue();
//                }
//            }
//
// 5. In NBTestBootstrap.cpp:
//      • Before calling StartConversation(NAME_None), bind the delegates:
//
//            RunnerComponent->OnConversationStarted.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueStarted);
//            RunnerComponent->OnConversationFinished.AddDynamic(MPC, &ADialoguePlayerController::HandleDialogueFinished);
//
//      • "MPC" is the ADialoguePlayerController* you get from casting
//            Cast<ADialoguePlayerController>(UGameplayStatics::GetPlayerController(this, 0))
//
// 6. Do NOT introduce any singleton, static global manager, or GameState variable for dialogue.
//    Keep everything event‑driven between the runner, the DialoguePlayerController, and the UI manager.
//
// 7. Add UE_LOG lines as shown to confirm the invocation chain:
//
//        UDialogueRunnerComponent::StartConversation()
//            → ADialoguePlayerController::HandleDialogueStarted()
//                  → DialogueUIManager::ShowDialogue(Runner)
//                      → SDialogueMenu::Construct()
//
// --- TASK ---
//
// Apply all the above changes or additions so that when StartConversation()
// is called on a UDialogueRunnerComponent,
// the ADialoguePlayerController receives a valid non‑null Runner pointer
// and successfully calls ShowDialogue(Runner), causing the dialogue UI to appear.
//
// Do not add singletons, replication code, or client/server GameState logic here;
// the concern is strictly local UI interaction.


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
