// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "SGraphPin.h"
#include "EdGraph/EdGraphNode.h"
#include "Camera/CameraShakeBase.h"
#include "ConversationGraphNode.generated.h"

struct FNB_DialogueChoice;
class USoundBase;


/**
 * A single node in the Conversation Graph Editor.
 * Holds dialogue preview text + page ID + speaker + tags.
 * Pins: Exec In / Exec Out.
 */
UCLASS()
class UConversationGraphNode : public UEdGraphNode
{
        GENERATED_BODY()

public:

        /** ID of the dialogue page this node represents */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FName PageId;

        /**
         * The PageId this node had immediately before the most recent rename.
         *
         * SyncGraphBackToConversation() merges graph nodes onto existing asset pages by
         * PageId. When a node is renamed, the asset page still carries the OLD id, so a
         * lookup by the new id misses and the page would be rebuilt from scratch --
         * silently discarding Lines[1..N], per-line Sound/LocalizationKey, and line-level
         * tags. Recording the previous id lets the merge find its page and rename it in
         * place instead.
         *
         * Transient and cleared by the sync once consumed. Set by RequestRenameNode() and
         * by PreEditChange() so Details-panel edits are covered too.
         */
        UPROPERTY(Transient)
        FName PreviousPageId;

        /** Editable  Speaker name shown in preview/editor */
        UPROPERTY(EditAnywhere, Category="Conversation")
        FName Speaker;

        // Editable list of tags
        UPROPERTY(EditAnywhere)
        TMap<FName, FString> Tags;
        
        // Editable list of choices
        UPROPERTY(EditAnywhere, Category="Conversation")
        TArray<FNB_DialogueChoice> Choices;


        /** Optional audio that plays when this page begins (ambient, music, narration). */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        USoundBase* Sound = nullptr;

        // ─── Cinematic ──────────────────────────────────
        /** Actor tag of the camera to switch to when this page starts. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        FName CameraTag;

        /** Blend time in seconds. 0 = hard cut. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        float CameraBlendTime = 0.f;

        /** Optional camera shake class to play on page start. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        TSubclassOf<UCameraShakeBase> CameraShake;

        /** Shake intensity multiplier. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        float CameraShakeScale = 1.f;

        /** Actor tags to make visible when this page starts. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        TArray<FName> ShowActorTags;

        /** Actor tags to hide when this page starts. */
        UPROPERTY(EditAnywhere, Category = "Conversation|Cinematic")
        TArray<FName> HideActorTags;

        /** First line of text on this page (preview aid) */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FString DialogueText;

        /** Tags attached to the page (summary only) */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        FString TagSummary;

        /** Highlighted when preview selects this page */
        UPROPERTY(EditAnywhere, Category = "Conversation")
        bool bIsActiveNode = false;

public:

        // ─────────────────────────────────────────────
        // Required EdGraphNode overrides
        // ─────────────────────────────────────────────

        /** Creates the input/output pins */
        virtual void AllocateDefaultPins() override;

        /** Title shown on the Slate node */
        virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;

        /** Highlights the node when active in preview */
        virtual FLinearColor GetNodeTitleColor() const override;

        virtual void NodeConnectionListChanged() override
        {
                Modify();
        }

        /** Captures the outgoing PageId before a Details-panel edit overwrites it. */
        virtual void PreEditChange(FProperty* PropertyAboutToChange) override;

        /**
         * Also dirties the conversation asset this node's graph belongs to.
         *
         * The graph lives in the transient package, so the inherited Modify() only ever
         * dirtied that -- leaving the asset clean no matter how much dialogue was typed
         * into the graph. Routing through the graph's OwningConversation back pointer
         * means every existing Node->Modify() call site now marks the asset unsaved,
         * with no changes needed at those call sites.
         */
        virtual bool Modify(bool bAlwaysMarkDirty = true) override;

        virtual void PostEditImport() override;
        virtual void PostDuplicate(bool bDuplicateForPIE) override;

};
