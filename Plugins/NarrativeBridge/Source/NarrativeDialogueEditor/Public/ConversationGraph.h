// Copyright Jacob Siler. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "ConversationGraph.generated.h"

class UConversationGraphNode;
class UConversationAsset;

// 1. Declare the Delegate Signature
// Note: Ensure this is BEFORE the UCLASS
DECLARE_DELEGATE_TwoParams(FOnRenameNodeRequest, UConversationGraphNode*, const FName&);

UCLASS()
class NARRATIVEDIALOGUEEDITOR_API UConversationGraph : public UEdGraph
{
        GENERATED_BODY()

public:
        UConversationGraph();

        // 2. Add the Delegate Variable
        FOnRenameNodeRequest OnRenameNodeRequest;

        /**
         * The asset this graph is editing.
         *
         * The graph deliberately lives in the transient package, so neither it nor its
         * nodes can reach the conversation through their Outer chain. Without this back
         * pointer, Modify() on a node dirties the transient package and the asset stays
         * clean -- which meant graph edits produced no "unsaved changes" prompt and were
         * silently discarded when the editor closed.
         *
         * Weak so the transient graph can never keep a deleted asset alive.
         */
        UPROPERTY(Transient)
        TWeakObjectPtr<UConversationAsset> OwningConversation;

        /** Marks OwningConversation dirty, if it is still valid. Safe to call at any time. */
        void MarkOwningConversationDirty() const;
};