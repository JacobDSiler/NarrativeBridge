# NarrativeBridge Plugin — Full Analysis, Structure & Finishing Plan

---

## 1. Plugin Overview

**NarrativeBridge** is a UE5 dialogue, quest, and event plugin with three modules:

| Module | Type | Purpose |
|---|---|---|
| `NarrativeCore` | Runtime | Dialogue runner, state, quests, events, bark, replication |
| `NarrativeDialogueEditor` | Editor | Custom graph editor, importers, preview system |
| `NarrativeQuestEditor` | Editor | Stub — registered but empty |

**Version:** 1.0 · **Engine:** UE5 · **Plugin file:** `NarrativeBridge.uplugin`

---

## 2. Current File Tree (Source)

```
NarrativeBridge/
├── NarrativeBridge.uplugin
└── Source/
    ├── NarrativeCore/
    │   ├── NarrativeCore.Build.cs
    │   ├── Public/
    │   │   ├── NarrativeBridge.h              (empty module header)
    │   │   ├── DialogueRunnerComponent.h       (core runner + UConversationMock + delegates)
    │   │   ├── DialoguePlayerController.h      (optional PC subclass)
    │   │   ├── DialogueUIManager.h             (BP-friendly UI wrapper)
    │   │   ├── DialogueStyle.h                 (UDataAsset: position/color/font)
    │   │   ├── SDialogueMenu.h                 (runtime Slate widget)
    │   │   ├── BarkComponent.h                 (one-shot ambient line component)
    │   │   ├── BarkSet.h                       (priority/weighted bark data asset)
    │   │   ├── NarrativeEventSubsystem.h       (game-instance event bus)
    │   │   ├── NarrativeStateSubsystem.h       (facts/tags subsystem + expression eval)
    │   │   ├── NarrativeStateStore.h           (legacy singleton store)
    │   │   ├── NarrativeQuestSubsystem.h       (quest lifecycle: start/complete/fail/abandon)
    │   │   ├── NarrativePreviewQuestStore.h    (editor-only preview quest/var store)
    │   │   ├── NarrativeReplicator.h           (multiplayer state replication actor)
    │   │   ├── NarrativeTagEventListenerComponent.h (listens for tag events)
    │   │   ├── NarrativeTriggerComponent.h     (box trigger → quest/dialogue)
    │   │   ├── QuestAsset.h                    (UDataAsset: quest + objectives)
    │   │   └── NBTestBootStrap.h               (test actor for in-editor validation)
    │   └── Private/
    │       ├── NarrativeCore.cpp               (module startup stub)
    │       ├── DialogueRunnerComponent.cpp     (conversation execution engine)
    │       ├── DialoguePlayerController.cpp
    │       ├── DialogueUIManager.cpp
    │       ├── SDialogueMenu.cpp               (runtime Slate UI)
    │       ├── BarkComponent.cpp
    │       ├── NarrativeStateSubsystem.cpp     (EvaluateSimple expression parser)
    │       ├── NarrativeStateStore.cpp
    │       ├── NarrativeQuestSubsystem.cpp
    │       ├── NarrativePreviewQuestStore.cpp
    │       ├── NarrativeReplicator.cpp
    │       ├── NarrativeTagEventListenerComponent.cpp
    │       ├── NarrativeTriggerComponent.cpp
    │       └── NBTestBootStrap.cpp
    │
    ├── NarrativeDialogueEditor/
    │   ├── NarrativeDialogueEditor.Build.cs
    │   ├── Public/
    │   │   ├── ConversationAssetEditor.h       (FAssetEditorToolkit — graph + preview + state tabs)
    │   │   ├── ConversationAssetTypeActions.h  (registers asset double-click handler)
    │   │   ├── ConversationGraph.h             (UEdGraph subclass)
    │   │   ├── ConversationGraphNode.h         (UEdGraphNode — page + speaker + choices + tags)
    │   │   ├── ConversationGraphSchema.h       (UEdGraphSchema — pin rules + context menu)
    │   │   ├── ConversationGraphNodeFactory.h  (FGraphPanelNodeFactory)
    │   │   ├── ConversationGraphGlobals.h      (static speaker/tag autocomplete registry)
    │   │   ├── SConversationGraphNode.h        (Slate node widget — inline editing)
    │   │   ├── SConversationChoiceRow.h        (single choice row with goto/tags/delete)
    │   │   ├── SConversationGraphPin.h         (custom pin widget)
    │   │   ├── CSVImporterFactory.h
    │   │   ├── JSONImporterFactory.h
    │   │   ├── InkImporterFactory.h
    │   │   └── YarnImporterFactory.h
    │   └── Private/
    │       ├── NarativeDialogueEditor.cpp      (module startup: style, customization, menus)
    │       ├── ConversationAssetEditor.cpp     (95 KB — main editor logic)
    │       ├── ConversationAssetTypeActions.cpp
    │       ├── ConversationGraph.cpp
    │       ├── ConversationGraphNode.cpp
    │       ├── ConversationGraphSchema.cpp
    │       ├── ConversationGraphNodeFactory.cpp
    │       ├── SConversationGraphNode.cpp      (46 KB — inline node editor widget)
    │       ├── SConversationChoiceRow.cpp
    │       ├── SConversationGraphPin.cpp
    │       ├── CSVImporterFactory.cpp
    │       ├── JSONImporterFactory.cpp
    │       ├── InkImporterFactory.cpp
    │       └── YarnImporterFactory.cpp
    │
    └── NarrativeQuestEditor/
        ├── NarrativeQuestEditor.Build.cs
        ├── Public/
        │   └── NarrativeQuestEditor.h
        └── Private/
            └── NarrativeQuestEditor.cpp       (stub — StartupModule empty)
```

---

## 3. System Architecture

### 3.1 Runtime Data Flow

```
UConversationMock (DataAsset)
  └─ Pages[] : FNB_DialoguePage
       ├─ Lines[]   : FNB_DialogueLine  (Speaker, Text, Tags)
       ├─ Choices[] : FNB_DialogueChoice (Text, Tags)
       └─ Tags      : TMap<FName,FString>  ← page-level logic

UDialogueRunnerComponent (ActorComponent)
  ├─ Conversation → UConversationMock
  ├─ StartConversation(PageId)
  ├─ Advance() / Choose(Index)
  ├─ ApplyTags()
  │    ├─ require=expr   → NarrativeStateSubsystem::EvaluateSimple()
  │    ├─ set=Key:Value  → NarrativeStateSubsystem::SetBool/Int/Str
  │    ├─ event=Name     → NarrativeEventSubsystem::BroadcastEvent()
  │    ├─ goto=PageId    → jumps to another page
  │    ├─ QuestStart/QuestComplete/etc → NarrativeQuestSubsystem
  │    └─ Position/HAlign/Color → SDialogueMenu layout tags
  └─ Delegates → SDialogueMenu (Slate) / Blueprint

SDialogueMenu (Slate widget — runtime viewport overlay)
  ├─ BindToRunner(Runner)
  ├─ HandleOnLine() → shows speaker + text
  ├─ HandleOnChoices() → builds choice buttons
  └─ HandleOnTag() → responds to layout tags at runtime
```

### 3.2 State Architecture

There are **two parallel state stores** (needs consolidation — see Issues):

| Class | Scope | Used By |
|---|---|---|
| `UNarrativeStateSubsystem` | GameInstance Subsystem | Runtime, Bark, RunnerComponent |
| `UNarrativeStateStore` | Static singleton (transient) | Legacy; appears unused in practice |
| `UNarrativePreviewQuestStore` | Editor-only, transient | ConversationAssetEditor preview |

### 3.3 Editor Architecture

```
FNarrativeDialogueEditorModule (IModuleInterface)
  ├─ Registers FSlateStyleSet ("NarrativeBridgeStyle")
  ├─ Registers FConversationAssetTypeActions  → opens FConversationAssetEditor
  ├─ Registers FConversationGraphNodeFactory
  ├─ Registers FConversationMockDetails (adds "Preview" button to Details panel)
  └─ Registers importers: CSV, JSON, Ink, Yarn

FConversationAssetEditor (FAssetEditorToolkit)
  ├─ Tab: Graph      → SGraphEditor + UConversationGraph
  ├─ Tab: Preview    → Chat-style list + choice buttons + "Start/Advance/Stop"
  └─ Tab: State      → Live view of PreviewBoolVars, IntVars, StrVars, QuestStates

UConversationGraph   → UEdGraph + FOnRenameNodeRequest delegate
UConversationGraphNode  → UEdGraphNode (PageId, Speaker, DialogueText, Choices, Tags)
SConversationGraphNode  → Slate widget (inline editable speaker/text/choices/tags + wizard)
SConversationChoiceRow  → per-choice row (label, goto dropdown, tag list, delete)
```

---

## 4. What Is Working

- ✅ Full dialogue runtime: StartConversation → Lines → Choices → Advance/Choose
- ✅ Runtime Slate UI (`SDialogueMenu`) with position/hAlign/color layout tag support
- ✅ `NarrativeStateSubsystem` with `EvaluateSimple` (||, &&, ==, >, <, >=, <=, tag:)
- ✅ `NarrativeQuestSubsystem` (Start / Complete / Fail / Abandon / GetState)
- ✅ `NarrativeEventSubsystem` (BroadcastEvent + OnEvent delegate)
- ✅ `UBarkComponent` with weighted random, cooldown, require-expression filtering
- ✅ `UNarrativeTriggerComponent` (box trigger → quest state or dialogue start)
- ✅ `ANarrativeReplicator` (server-authoritative multiplayer state sync)
- ✅ `UNarrativeTagEventListenerComponent` (cross-actor tag event listener)
- ✅ Custom graph editor with 3 tabs (Graph / Preview / State)
- ✅ Inline node editing: speaker combo, dialogue text, choices with goto, tag wizard
- ✅ Node layout commands (Horizontal / Vertical / Grid alignment)
- ✅ Delete node support with undo (ScopedTransaction)
- ✅ Smart rename (renames graph node + all goto references)
- ✅ JSON sidecar save/load (SaveAsset_Execute, SaveSidecarJson, LoadSidecarJson)
- ✅ Asset importers: CSV, JSON, Ink (.ink), Yarn (.yarn/.json)
- ✅ Preview simulation in editor (PassesRequire, ApplySetOrEvent, UpdateActiveNode)
- ✅ Style registration + ConversationMock asset icon
- ✅ `UDialogueStyle` DataAsset (position, hAlign, text color, font, background)
- ✅ `UQuestAsset` DataAsset (objectives with conditions + onComplete tags)
- ✅ `ANBTestBootstrap` actor for quick in-editor validation

---

## 5. Known Issues & Bugs

### CRITICAL

**[C1] Duplicate `SharedDialogueMenu` definition**
`UDialogueRunnerComponent.h` declares `SharedDialogueMenu` as a file-scope `static` AND as a `static` member of `UDialogueRunnerComponent`. The file-scope declaration (`static TSharedPtr<SDialogueMenu> SharedDialogueMenu;`) in the header will cause linker errors in any TU that includes the header. The static member is defined correctly in the .cpp. The free static at the top of the header must be removed.

**[C2] `NarrativeTriggerComponent` — dialogue trigger is commented out**
```cpp
// Runner->StartConversation(DialogueToStart);
```
The dialogue branch finds the runner component but never calls `StartConversation`. The trigger silently does nothing for dialogue. Requires `Runner->Conversation = DialogueToStart; Runner->StartConversation();` or a proper `StartConversation(UConversationMock*)` overload.

**[C3] `UNarrativeStateStore` vs `UNarrativeStateSubsystem` split**
Two separate state stores exist and are not synchronized. `UNarrativeStateStore::Get()` creates a transient singleton that is independent from `UNarrativeStateSubsystem`. `DialogueRunnerComponent` references both in its includes. This creates undefined behavior about which store is the source of truth for `require=` expressions.

**[C4] `NarrativeEventSubsystem` has no .cpp file**
The subsystem is header-only with inline implementations. This is valid C++ but means it cannot be properly excluded from non-editor builds or tested in isolation. More importantly, there is no registration of the subsystem — it relies on UE5 auto-discovery, which is fine, but it should be verified.

---

### MODERATE

**[M1] `NarrativeQuestEditor` module is an empty stub**
`NarrativeQuestEditor.Build.cs` and the module .cpp/.h exist but `StartupModule()` does nothing. The module is registered in the .uplugin. Either implement it or remove it from the .uplugin to avoid a pointless module load.

**[M2] `UQuestAsset` DataAsset is defined but never used by the runtime**
`QuestAsset.h` defines `UQuestAsset` with objectives and conditions, but `UNarrativeQuestSubsystem` operates entirely on raw `FName` IDs — it never reads a `UQuestAsset`. These two systems are disconnected. The subsystem needs an `OpenQuest(UQuestAsset*)` path, or the asset needs deprecating.

**[M3] Icon path is hardcoded to the game project's Content folder**
```cpp
FString IconPath = FPaths::ProjectContentDir() / TEXT("NarrativeBridge/Dialogue/Icons");
```
This means the icon only works if the user copies assets to their project. For a distributed plugin, the path should use `IPluginManager::Get().FindPlugin("NarrativeBridge")->GetContentDir()`.

**[M4] `UConversationMock` is named "Mock"**
The name implies a temporary test class. For a shipped plugin this should be renamed to `UConversationAsset` or `UDialogueAsset` (with a `CoreRedirects` entry for backwards compatibility).

**[M5] `ADialoguePlayerController` requires subclassing**
Users must subclass `ADialoguePlayerController` to get automatic dialogue show/hide. This is unnecessarily invasive. The same functionality should be achievable via an interface or optional `UDialogueUIManager` without requiring a specific PC base class.

**[M6] Sidecar JSON pattern is fragile**
The editor saves a separate `.json` sidecar file next to the `.uasset`. This creates a two-file-of-truth problem. The preferred approach for a shipped plugin is storing all data inside the UAsset itself (using `PostEditChangeProperty` and `PostLoad` hooks).

**[M7] `LoadingPhase = Default` for editor modules**
Editor modules that register custom graph nodes and asset type actions should use `LoadingPhase = PostEngineInit` or `PreDefault` to avoid race conditions with the asset registry on startup.

---

### MINOR / POLISH

**[m1] `NarativeDialogueEditor.cpp` has a typo in the filename** — "Narative" (one 'r'). Should be `NarrativeDialogueEditor.cpp`.

**[m2] `bRegistered` flag in the module is not thread-safe** — not an issue in practice (editor is single-threaded for module load), but worth noting.

**[m3] `SDialogueMenu` `Style` argument accepts a null weak pointer** — no fallback to default style values if `StyleAsset` is invalid. The widget will render with engine defaults, which may look wrong.

**[m4] `FNB_BarkEntry::NextAllowedTime` is `mutable double`** — declared in a `USTRUCT` which means it won't serialize. Cooldown state is lost on every load. This is probably intentional but should be documented.

**[m5] `ConversationGraphSchema` has commented-out `SupportsDropPinOnNode`** — drag-drop pin support is incomplete.

**[m6] No `UCLASS(meta=(DisplayName=...))` on most classes** — class names will show raw C++ names in the editor.

**[m7] `NarrativeBridge.h` is completely empty** — module header should at minimum include the public module API macro.

**[m8] `NarrativeStateStore.h` includes `Get(UWorld*)` that ignores the `World` parameter** — the singleton is not world-aware, which will break in PIE with multiple worlds.

---

## 6. Missing Features (For Launch Readiness)

### Runtime

| ID | Feature | Priority |
|---|---|---|
| RF1 | Save/Load dialogue state to disk (SaveGame integration) | HIGH |
| RF2 | Audio cue support in `FNB_DialogueLine` (Voice tag → USoundBase) | HIGH |
| RF3 | Localization support — all `FText` fields must go through the string table pipeline | HIGH |
| RF4 | `UQuestAsset` ↔ `UNarrativeQuestSubsystem` integration (drive quests from assets) | HIGH |
| RF5 | Quest objective tracking (advance stage, check objectives via condition eval) | HIGH |
| RF6 | `bAutoStartOnBeginPlay` wiring — the flag exists but `BeginPlay` is not overridden in the runner | MEDIUM |
| RF7 | Typewriter/text-reveal effect option in `SDialogueMenu` | MEDIUM |
| RF8 | Portrait/avatar image support slot in `SDialogueMenu` | MEDIUM |
| RF9 | Input action binding for Advance (keyboard/gamepad) without requiring BP wiring | MEDIUM |
| RF10 | `NarrativeStateSubsystem` save/restore (persist facts between sessions) | MEDIUM |

### Editor

| ID | Feature | Priority |
|---|---|---|
| EF1 | Node copy/paste support (Cut, Copy, Paste commands are stubbed) | HIGH |
| EF2 | "New Node" via double-click on empty canvas | HIGH |
| EF3 | Undo/redo for all node edits (currently only deletes are transacted) | HIGH |
| EF4 | Connection validation feedback (show why a pin can't connect) | MEDIUM |
| EF5 | Graph minimap or zoom-to-fit button | MEDIUM |
| EF6 | Bulk-import result feedback (success/fail notification) | MEDIUM |
| EF7 | `NarrativeQuestEditor` implementation (quest visual editor or at minimum asset details customization) | MEDIUM |
| EF8 | Exporter (graph → JSON/CSV/Yarn) — importers exist but no round-trip export | MEDIUM |
| EF9 | Drag-and-drop pin connection between nodes (currently schema has this commented out) | MEDIUM |
| EF10 | "Find in Graph" / search by speaker or text | LOW |

### Distribution / Polish

| ID | Task | Priority |
|---|---|---|
| DP1 | Fix icon path to use plugin content dir (not project content dir) | HIGH |
| DP2 | Rename `UConversationMock` → `UConversationAsset` with CoreRedirects | HIGH |
| DP3 | Write `README.md` and quick-start guide | HIGH |
| DP4 | Add `UPROPERTY(meta=(DisplayName=...))` and tooltips to all public properties | MEDIUM |
| DP5 | Add `Category` metadata to all UFUNCTIONs | MEDIUM |
| DP6 | Enable `bEnableNonInlinedGenCppFiles` in Build.cs for faster compile times | LOW |
| DP7 | Add example content (sample `UConversationAsset`, sample `UQuestAsset`, sample `UBarkSet`) | HIGH |
| DP8 | Write unit test coverage for `EvaluateSimple`, quest transitions, bark selection | MEDIUM |

---

## 7. Prioritized Finishing Plan

### Phase 1 — Bug Fixes (Do First, Blocks Everything)

1. **[C1]** Remove free-standing `static TSharedPtr<SDialogueMenu> SharedDialogueMenu` from `DialogueRunnerComponent.h`
2. **[C2]** Fix `NarrativeTriggerComponent` — uncomment and fix the dialogue call: add a `StartConversation(UConversationMock*)` method or set `Runner->Conversation` before calling `StartConversation()`
3. **[C3]** Decide on one state store: deprecate `UNarrativeStateStore`, route all paths through `UNarrativeStateSubsystem`
4. **[M3]** Fix icon path to use plugin content directory
5. **[M7]** Change editor module `LoadingPhase` to `PostEngineInit`
6. **[m1]** Rename `NarativeDialogueEditor.cpp` → `NarrativeDialogueEditor.cpp`

---

### Phase 2 — Core Feature Completion

7. **[RF6]** Implement `BeginPlay` override in `UDialogueRunnerComponent` to honor `bAutoStartOnBeginPlay`
8. **[RF4+RF5]** Connect `UQuestAsset` to `UNarrativeQuestSubsystem` — add `OpenQuest(UQuestAsset*)`, objective advance logic, and condition evaluation using `EvaluateSimple`
9. **[EF1]** Implement Cut/Copy/Paste for graph nodes (use `FEdGraphUtilities::CopyNodesAndEdges`)
10. **[EF3]** Wrap all in-node edits (speaker change, text commit, tag add/remove, choice add/delete) in `FScopedTransaction`
11. **[RF1]** Add `SaveNarrativeState()` / `LoadNarrativeState()` to `UNarrativeStateSubsystem` using UE `USaveGame`

---

### Phase 3 — UX & Polish

12. **[RF2]** Add `VoiceCue` (`TSoftObjectPtr<USoundBase>`) to `FNB_DialogueLine`; play it in `SDialogueMenu::HandleOnLine()`
13. **[RF7]** Add typewriter reveal to `SDialogueMenu` (active ticker, per-character append)
14. **[RF8]** Add portrait slot to `SDialogueMenu` — optional image brush driven by speaker name lookup in a `UDialogueStyle` map
15. **[EF2]** Add "Create Node" on double-click in empty graph canvas (via `UConversationGraphSchema::GetGraphContextActions`)
16. **[EF5]** Add zoom-to-fit toolbar button
17. **[EF8]** Add JSON/CSV exporter (toolbar button → serialize `UConversationMock` → file)
18. **[M4]** Rename `UConversationMock` → `UConversationAsset` with a `[CoreRedirects]` entry in the plugin's `DefaultEngine.ini`

---

### Phase 4 — Distribution Readiness

19. **[DP7]** Create example content: one sample conversation, one quest chain, one bark set
20. **[DP4/DP5]** Audit all public UPROPERTY/UFUNCTION for DisplayName, ToolTip, Category
21. **[M1]** Either implement `NarrativeQuestEditor` (asset details customization for `UQuestAsset`) or remove the module from the .uplugin
22. **[RF3]** Audit all `FText::FromString()` calls in runtime code — replace with `NSLOCTEXT` macros
23. **[DP3]** Write README, quick-start guide, and Blueprint usage examples
24. **[DP8]** Add automation tests for `EvaluateSimple` and quest state transitions

---

## 8. Architecture Recommendations

**State Store Consolidation**
Route everything through `UNarrativeStateSubsystem`. It is already the richer of the two stores (supports floats, has the expression parser, has the `OnChanged` delegate). `UNarrativeStateStore` should be removed or kept as a `deprecated` thin wrapper that logs a warning and delegates to the subsystem.

**Asset Naming**
Before launch: `UConversationMock` → `UConversationAsset`. Add to `[CoreRedirects]` in the plugin's config so existing projects don't break:
```ini
[CoreRedirects]
+ClassRedirects=(OldName="/Script/NarrativeCore.ConversationMock",NewName="/Script/NarrativeCore.ConversationAsset")
```

**Sidecar JSON**
For a shipped plugin, replace the sidecar pattern with `PostEditChangeProperty` hooks that write graph position data directly into `FNB_DialoguePage::GraphPosition` (this field already exists). The sidecar only needs to exist for external-tool round-tripping (Yarn/CSV/JSON importers), not for the graph editor's own save.

**NarrativeQuestEditor**
If a quest graph editor is not in scope, the module should be removed from the .uplugin `Modules` list and its Build.cs/source archived. Keeping an empty module wastes load time and confuses users.

**`ADialoguePlayerController` Coupling**
Replace the required PC subclass with an optional `UDialogueAutoShowComponent` that attaches to any PlayerController and responds to `OnConversationStarted`/`OnConversationFinished`. This removes the invasive inheritance requirement entirely.

---

## 9. Summary Table

| Category | Status |
|---|---|
| Runtime dialogue execution | ✅ Working |
| State / facts system | ⚠️ Two stores, needs consolidation |
| Quest system | ⚠️ Subsystem works, QuestAsset disconnected |
| Event system | ✅ Working |
| Bark system | ✅ Working |
| Multiplayer replication | ✅ Implemented, untested |
| Trigger component | ⚠️ Quest works, dialogue trigger commented out |
| Graph editor | ✅ Working with known gaps (copy/paste, undo) |
| Importers (CSV/JSON/Ink/Yarn) | ✅ Registered |
| Preview system | ✅ Working |
| Icon / style | ⚠️ Hardcoded path, will break in distributed plugin |
| Quest Editor module | ❌ Empty stub |
| Save/Load persistence | ❌ Not implemented |
| Audio support | ❌ Not implemented |
| Localization | ⚠️ FText used but FromString() calls throughout |
| Example content | ❌ None |
| Documentation | ❌ None |
