# Narrative Bridge — 1.0 Readiness Audit

**Audited:** 132 source files, ~31k LOC, across `NarrativeCore` (runtime) and `NarrativeDialogueEditor` (editor).
**Method:** four independent static audits (data-asset field coverage, correctness/crash, commercial/Fab readiness, WYSIWYG-vs-JSON parity), then cross-verification of every top-tier finding against the source.
**Not done:** nothing was compiled or run in PIE. All findings are static. Items marked *unverified* need a build to confirm.

---

## The short version

The plugin has more real functionality than most paid narrative tools on Fab — importers for four formats, TTS across three providers, AI generation, localization, barks, quests, a graph editor. The feature list is genuinely competitive.

The problem is that **several of the headline features do not survive contact with a normal editing session.** Three findings in particular would each, on their own, sink the review average:

1. Pages authored in the Craft tab are **deleted by Ctrl+S**.
2. The graph editor **has no pins and no wires** — connections cannot be drawn, and would not be read back if they could.
3. The Game Context asset's Overview UI is **dead code**, so a customer cannot set their game's title, genre, setting, tone, or lore.

None of these are hard to fix. All three are the kind of bug that only shows up when someone uses the tool the way a customer would rather than the way its author does.

Separately, there is a **security issue that would need treating as an incident if this had already shipped** (§C1), and a **business-model problem where cost scales with sales but revenue doesn't** (§C2).

---

## A. Data loss — fix before anything else

### A1. Ctrl+S deletes every page created in the Craft tab
`ConversationAssetEditor.cpp:1898`, `SConversationCrafterWidget.cpp:1332`

`SyncGraphBackToConversation()` empties `Conversation->Pages` and rebuilds it **purely from graph nodes**:

```cpp
TMap<FName, FNB_DialoguePage> ExistingPages;
for (FNB_DialoguePage& Page : Conversation->Pages)
    ExistingPages.Add(Page.PageId, MoveTemp(Page));
Conversation->Pages.Empty();
for (UEdGraphNode* RawNode : ConversationGraph->Nodes)   // <-- graph is the only source
```

The Craft tab's `OnAddPage()` adds to `Pages` and never creates a node. `BuildGraphFromConversation()` is latched by `bGraphBuilt` and runs once at init, so it never catches up. Any page without a node is not re-added.

**Repro:** open a conversation → the Craft tab is the default foreground tab → "+ Add Page" → write three pages → Ctrl+S. All three are erased before the `.uasset` is written. No warning, no undo.

Same wipe fires from Paste (`:845`), Rename (`:952`), Arrange Nodes (`:1692`), Preview Play (`:2073`), and Sync JSON (`:2819`) — eleven call sites total. The inverse also holds: `OnDeletePage` removes the page but leaves the node, so the next sync resurrects it as an empty stub.

**Fix:** either make `OnAddPage`/`OnDeletePage` create and destroy the matching node, or make the sync merge orphaned pages instead of dropping them. The second is safer — it's defensive against every future path that adds a page.

### A2. Renaming a page node destroys all lines except the first
`ConversationAssetEditor.cpp:913` → `:952` → `:1905`

`RequestRenameNode` sets `Node->PageId = NewName` and *then* syncs. The merge map is keyed by the **old** ID, so the lookup misses and control falls into the "brand-new node" branch, which builds the page as exactly one line from the node's cached `DialogueText`. Lines 2..N, every per-line `Sound`, `LocalizationKey`, and line-level tag are gone.

The comment at `:1921` — *"Lines[1..N] are fully preserved"* — is true for the merge path and false for the path users actually hit. Also reachable from "Set as Start Page" (`:1546`) and from editing `PageId` in the Details panel.

### A3. Duplicate PageIds silently collapse
`ConversationAssetEditor.cpp:1896`

`TMap::Add` overwrites on duplicate key, so the first page's Lines/Choices/Sound/Tags are destroyed before the array is rebuilt; the second node then moves from an already-moved-from entry and gets an empty shell. Reachable through normal use: `OnAddPage` names pages `Page_%d` from `Pages.Num()`, so delete-then-add collides. Blanking two node titles also collides (both become `NAME_None`).

`UConversationAsset::PostEditChangeProperty` does check for duplicates — but it never fires, because the custom editors bypass the property system entirely.

### A4. Sync-from-JSON clobbers live assets with no confirmation
`QuestEditor.cpp:123`, `BarkSetEditor.cpp:149`, `NarrativeRegistryEditor.cpp:472`

These call `NarrativeSidecarUtils::LoadSidecar()` with no `Modify()`, no transaction, and no prompt. `NarrativeSidecarUtils.cpp:63` applies JSON in place and returns `false` on failure — by which point the asset is already partly overwritten, and the failure path skips the UI refresh, so the editor shows stale data over corrupted state. One misclick against a day-old sidecar is unrecoverable.

`ConversationAssetEditor::LoadSidecarJson` (`:2805`) does this correctly with a transaction and `Modify()`. The other three should copy it.

### A5. Sync JSON fabricates dialogue into empty pages
`ConversationAssetEditor.cpp:1785` + `:1918`

A hand-authored page with `"lines": []` gets `DialogueText = "(Empty page)"` on graph build, and the sync then materialises that placeholder as a real line. Sync runs after every JSON import and before every save, so the literal string `(Empty page)` is written back into the sidecar and shown to players. **Choice-only hub pages are corrupted by the act of opening and saving them.**

### A6. Quest state is not saved
`NarrativeSaveGame.h:22`, `NarrativeStateSubsystem.cpp:211`

`NarrativeSaveGame` holds only `SavedFacts` and `SavedTags`. `UNarrativeQuestSubsystem::QuestStates` is never written or read, despite the header contract at `NarrativeStateSubsystem.h:117` promising "facts + tags + quest states". A player completes 20 quests, saves, reloads — every quest reverts to `None` and every `require: QuestState_X==Completed` gate silently re-locks. `LoadState` also broadcasts fact changes but not tag changes.

---

## B. Crashes

### B1. Use-after-free in the Game Context AI import
`NarrativeGameContextEditor.cpp:734, 754, 855, 890, 1202, 1258, 1285, 2110`

`FNarrativeGameContextEditor` binds HTTP completion with `BindLambda` and captures raw `this` throughout a multi-stage pipeline. `RunChunkExtraction` loops up to 10 chunks with a 13-second rate-limit delay between each (`:1305`), so the pipeline stays live for two-plus minutes. Close the tab mid-import and the next completion calls `ShowImportError` / `ApplyExtractionToContext` / `Context->Scenes.Add()` on freed memory. `AsyncTask(GameThread, [this, Json])` at `:754` is the same.

**Fix:** capture `TWeakPtr` via `AsShared()` and bail if invalid.

*Worth noting:* the Slate AI widgets — `SConversationAIWidget`, `SQuestAIWidget`, `SBarkAIWidget` — all use `BindSP`, which weak-binds and auto-skips if the widget died. Closing an asset editor mid-generation **there** is safe. `NarrativeTTSManager` and `NarrativeLocalizationManager` are also clean. The Game Context editor is the sole offender.

### B2. Shared `static` tab state across Game Context editors
`NarrativeGameContextEditor.cpp:1453, 1550, 1643, 1778, 1943, 2000`

```cpp
static FNB_TabState<FNB_CharacterEntry> Tab;   // function-local static
Tab.Source = &Context->Characters;
```

All six tabs do this, and `NarrativeEditorTabBuilder.h` captures `[&Tab]` by reference. Open two Game Context assets and the second repoints the shared state — the first editor's still-live widgets now read and write the **other asset's** array, and its "−" button deletes rows from the wrong asset. `Tab.BuildDetails` also holds the newest toolkit's `this`, so closing that toolkit leaves the older editor invoking a dangling lambda.

Compounding it: `FNB_TabItem<T>::Data` is a raw `T*` into the array, read every frame by `Text_Lambda`, and `OnContextModified()` only refreshes the Events and Scenes tabs. After an AI import reallocates `Context->Characters`, the Characters list reads freed memory every tick.

### B3. `SDialogueMenu` never unbinds `OnConversationFinishedNative`
`SDialogueMenu.cpp:16-26` vs `:195` — the destructor removes `OnLineNative` and `OnChoicesNative` but not the third binding. When `UDialogueUIManager::HideDialogue` resets the widget while the runner lives on, the next broadcast calls a member on freed heap.

### B4. Empty CSV asserts the editor
`CSVImporterFactory.cpp:45` — warns on `Lines.Num() < 2` but does not `return`, then indexes `Lines[0]`. `ParseIntoArrayLines` culls empty lines, so a 0-byte or whitespace-only `.csv` gives `Num()==0` → `RangeCheck` assert. Drag an empty CSV into the Content Browser and the editor dies with unsaved work.

### B5. Null deref on malformed Gemini response
`NarrativeGameContextEditor.cpp:993` — `(*Parts)[0]->AsObject()->TryGetStringField(...)` with no null check. The sibling OpenAI parser eight lines down does check it.

### B6. `SetTimerForNextTick` with raw `this`, never cleared
`DialogueRunnerComponent.cpp:179` — bound with no owning object, so `ClearAllTimersForObject` can't reach it, and neither `EndPlay` nor `BeginDestroy` clears it. Actor spawned and destroyed in one frame (pooling, PIE stop, seamless travel) fires on a destroyed component. It's in `OnRegister` rather than `BeginPlay`, so it queues in the editor world too.

### B7. Unchecked `GetOwner()`
`NarrativeCinematicsComponent.cpp:30` — dereferenced directly; the same function defensively uses `GetNameSafe(GetOwner())` eight lines later.

---

## C. Commercial blockers

### C1. Customer API keys are written into shipped builds — treat as urgent
`NarrativeBridgeSettings.h:29, 73, 83`

`UNarrativeBridgeSettings` is `UCLASS(config=Game, defaultconfig)`, so every `config` property serialises to **`Config/DefaultGame.ini`** — which is cooked into packaged builds and almost universally committed to source control. That includes `AIWorkerKey` and, critically, **`AIDirectKey`: the customer's personal Gemini or OpenAI key.**

The doc comment on line 79 reads *"Never shipped with builds."* That is false as written. A customer who follows the BYOK instructions ships their live OpenAI key inside their released game and pushes it to GitHub.

The correct pattern is already in the codebase — `NarrativeTTSSettings.h:11` uses `Config=EditorPerProjectUserSettings` with `meta=(PasswordField=true)`. Move both AI keys there.

### C2. The AI backend model breaks as sales grow

Hardcoded fallback key `NB_SHARED_KEY_REDACTED` appears in five files (`SConversationAIWidget.cpp:120`, `SQuestAIWidget.cpp:410`, `SBarkAIWidget.cpp:586`, `NarrativeLocalizationManager.cpp:352`, `NarrativeGameContextEditor.cpp:1057`), pointing at your personal Cloudflare Worker, which `NarrativeBridgeSettings.h:37` makes the **default** provider.

Four compounding problems:

- **BYOK doesn't actually work.** `AIProvider` and `AIDirectKey` are read in exactly one file — `NarrativeGameContextEditor.cpp:936, 997`. Conversation, quest, bark and localization generation all ignore the setting and go straight to your worker. A customer who selects "Gemini (BYOK)" and pastes their own key still routes four of five AI features through your account, while the settings UI hides the worker fields (`EditConditionHides`) so they can't see where their data is going.
- **The upstream is a free tier.** Your own comment at `NarrativeGameContextEditor.cpp:1303` says *"Gemini free tier: 5 RPM"*. That's ~300 requests/hour shared across all customers. Three active users exhaust it.
- **The key ships as plaintext source.** Fab requires distributing the `.cpp` files. No reverse-engineering needed — it's `grep`. Anyone who buys once has a permanent free proxy, and abuse by one party can get the upstream key suspended for all paying customers simultaneously.
- **Every prompt passes through your server**, including `ToPromptSummary()` game bibles and, via the import path, entire unpublished manuscripts. No studio under NDA can use the default configuration, and nothing currently discloses this.

The structural issue: revenue is one-time, cost is perpetual and unbounded, and the worker can't tell customers apart, so your only lever is switching it off for everyone.

**Recommendation:** make BYOK real (wire `AIProvider` through all five call sites, delete every hardcoded fallback, default to direct-to-provider) and add a first-run key setup wizard. Optionally keep a metered trial via per-customer redemption tokens, which caps exposure at a budgetable number and gives you per-customer identity so you can ban one abuser instead of everyone. Fab explicitly permits subscription tiers if the base product stands alone — so a hosted-AI tier sold outside Fab is viable later, but it's a SaaS commitment.

### C3. The editor module depends on a module that isn't in the plugin
`NarrativeDialogueEditor.Build.cs:22` lists `"NarrativeBridge"` in `PublicDependencyModuleNames`. There is no such module inside the plugin — only `NarrativeCore` and `NarrativeDialogueEditor`.

It builds on your machine, almost certainly because your **game project** has a module by that name that UBT resolves against. Customers installing the plugin standalone won't have it, and Epic compiles submissions in their own toolchain. `NarrativeCore` is already correctly listed at line 55, so the entry is redundant — delete it.

*Unverified:* I lost access to your project's `Source/` folder mid-session and couldn't confirm the game module exists. Worth a two-minute check.

### C4. Include-case mismatch breaks Mac and Linux builds
Files on disk are `NBTestBootStrap.h` / `.cpp` (capital **S**), but `NBTestBootStrap.h:7` includes `NBTestBootstrap.generated.h` and `NBTestBootStrap.cpp:3` includes `NBTestBootstrap.h` (lowercase). Compiles on NTFS, fails everywhere else.

The class itself — `ANarrativeBridgeQuickStart` — is a genuinely good onboarding feature (drop-in actor that plays a built-in demo conversation if no asset is assigned). Keep it, rename it to `NarrativeQuickStartActor`, and document it, since right now nothing mentions it.

### C5. Fab submission gaps

| Item | Status |
|---|---|
| `EngineVersion: 5.4` | Fab requires support for the latest engine version and at least one of the three latest. 5.4 fails both. Needs a port and per-version submissions. |
| `PlatformAllowList` / `PlatformDenyList` | Mandatory per module. Absent from both. |
| `FabURL` | Mandatory. Absent. (`MarketplaceURL` is the legacy key and is empty anyway.) |
| `Config/`, `Content/`, `Resources/` | All three are required folders. None exist in the plugin root. |
| `Config/FilterPlugin.ini` | Without it, `Docs/` is silently dropped from the package. |
| `EnabledByDefault: true` | Fab plugins install as *engine* plugins, so this force-loads into every project on the machine. Set false. |
| Third-Party Software declaration | Mandatory — you integrate four external APIs. Meanwhile `LaunchGuide:81` and `:170` instruct you to claim *"No third-party dependencies"*, which is false and would be a false statement to Epic. Remove it. |
| `DocsURL` / `SupportURL` | Must resolve before submission. Reviewers click them. |
| Copyright headers | Missing on 9 files. `NarrativeGameContextEditor.cpp:1` currently reads `// FULL, CLEAN, MERGED IMPLEMENTATION — NO DUPLICATES, NO TRUNCATION`. |
| Demo content | `Content/` doesn't exist. A dialogue system is all demonstrable elements, so expect a demo map to be treated as required. Fab also strongly encourages a separate Example Project that depends on but doesn't contain the plugin. |

**Must not ship in the zip:** `NarrativeBridge_ProjectContext.md` (contains your Windows username, Firebase project ID, the worker URL, **the API key in plaintext**, your rate-limit config, and a list of unfinished features) and `LaunchGuide_MarketingAndScreenshots.md` (your internal go-to-market plan, including first-person draft Reddit posts).

**Packaging hygiene is otherwise clean** — no `Binaries/`, `Intermediate/`, `.vs/`, `.idea/` in the tree, longest path 80 chars, 1.5 MB total.

**Runtime/editor separation is correct** — all AI/HTTP/key code lives in the Editor module, nothing phones home from a packaged game, and `NarrativeCore`'s `UnrealEd` deps are properly gated on `Target.bBuildEditor`. Once C3 and C4 are fixed this will package cleanly.

---

## D. Broken or missing features

### D1. The graph editor has no pins and no wires
`SConversationGraphNode.cpp:93, 676, 1344`

`UpdateGraphNode()` resets `LeftNodeBox` and `RightNodeBox` and never re-creates them. `CreatePinWidgets()` is deliberately not called — the comment reads *"NOTE: CreatePinWidgets() intentionally removed."* `AddPin()` early-outs on `LeftNodeBox.IsValid()`, which is permanently null.

So no pin widgets exist, nothing can be dragged, and the links `BuildGraphFromConversation` creates from `goto` tags have no geometry to draw between. **The marquee screenshot feature is a grid of disconnected boxes.**

Even if pins were restored, wires are write-only: `SyncGraphBackToConversation` never reads `Pin->LinkedTo`, and `MakeLinkTo` appears exactly once in the module, in the build path. Connecting nodes could never produce a `goto`. `CanCreateConnection` is also a stub returning `MAKE` unconditionally with all validation commented out, so In→In and self-links would be accepted.

This is the single biggest gap between what the product looks like it does and what it does.

### D2. Graph edits don't dirty the asset
`ConversationAssetEditor.cpp:733` — `OnGraphChanged` is a no-op; the sync is commented out and so is `MarkPackageDirty()`. Node `Modify()` calls hit a graph owned by `GetTransientPackage()`, dirtying the transient package rather than the conversation.

Typing dialogue, changing a speaker, adding tags or choices, or moving nodes leaves the asset clean — so closing the editor produces **no "unsaved changes" prompt and silently discards the work.** Node positions are persisted through `GraphPosition`, but a layout-only session is lost for the same reason.

### D3. The Game Context Overview is dead code
`NarrativeGameContextWidget.cpp` — 1,483 lines, and `SNarrativeGameContextWidget` is **never instantiated anywhere in the plugin**. The live editor registers six tabs (Characters, Locations, Events, Scenes, Factions, Glossary) and no Overview.

Six fields therefore have no editing surface at all:

| Field | Consequence |
|---|---|
| `GameTitle`, `Genre`, `Setting`, `KeyLore`, `WorldTone` | All feed `ToPromptSummary()` — the AI has no world to write in |
| `bIsGlobal` | The mechanism by which all three AI widgets auto-select a context. Unsettable, so it's always `false`. |

A customer cannot name their game. This is the largest single customer-visible defect after A1.

### D4. Adding or deleting a Game Context entry doesn't dirty the asset
`NarrativeEditorTabBuilder.h:111, 132` — `AddDefaulted()` and `RemoveAt()` with no `Modify()` or `MarkPackageDirty()`. Add three characters, close the editor, and UE never prompts to save.

### D5. Quest and Bark "action" editors discard input
`SQuestCrafterWidget.cpp:419`, `SBarkCrafterWidget.cpp:639`

Both render tag values as `SEditableTextBox` with **no `OnTextCommitted`**. The user types, presses Enter, sees the text until the next rebuild, and nothing is written. Worse, `SQuestCrafterWidget.cpp:436` always adds the same `TMap` key `"set"`, so pressing "+ Add Action" twice overwrites rather than adds.

Net: a quest objective can hold exactly one action, always keyed `set`, whose value can never be changed. The "On Complete Actions" feature is non-functional.

### D6. No undo anywhere except the conversation graph

| Editor | `FScopedTransaction` |
|---|---|
| Registry (1,541 lines) | none |
| Game Context Widget | none |
| Bark Crafter | none |
| Quest Crafter | none |
| Conversation Craft tab | none |
| Conversation graph | 5 (partial) |

Every mutation in five of six editors goes straight to the struct followed by `MarkPackageDirty()`. Ctrl+Z does nothing — and worse, it pops an *unrelated* prior transaction off the editor's global stack, so undoing a deleted registry variable may undo something in the level instead.

`ApplyExtractionToContext` (`:1381`) opens a transaction but never calls `Context->Modify()` first, so it captures nothing — undoing an AI book import restores nothing.

`FConversationAssetEditor` also doesn't implement `FEditorUndoClient`, and `BuildGraphFromConversation` is hard-locked by `bGraphBuilt`, so after an undo nothing can rebuild the graph. Expect the graph, Craft tab, and asset to show three different states.

### D7. Editing a field on Events/Scenes destroys your selection
`NarrativeGameContextEditor.cpp:1413` → `NarrativeEditorTabBuilder.h:57`

`OnContextModified()` unconditionally refreshes the Events and Scenes tabs, which resets selection and clears the details box — including when the edit came from a different tab. On the Events tab: select an event, type a description, press Enter, and the panel you're editing is torn down from inside its own commit callback. You must re-click before every single field edit.

### D8. Importers report success on garbage
`YarnImporterFactory.cpp:221`, `InkImporterFactory.cpp:276`, `CSVImporterFactory.cpp:125` never return `nullptr` after parsing. A `.yarn` with no `title:` yields a zero-page asset with a green success toast. `JSONImporterFactory.cpp:55` `NewObject`s before validating and then returns `nullptr`, orphaning an `RF_Standalone` object that "Save All" writes to disk.

None populate `AssetImportData` or broadcast pre/post-import, so **Reimport is permanently broken** for every imported conversation.

The CSV importer also parses with `InCullEmpty = true` (`:69`), which drops empty cells and shifts every later column left while indices were computed positionally — `Start,,Hello there` puts "Hello there" in Speaker and drops the text. No quoted-field handling either, so `"Hello, world"` splits mid-quote.

Yarn and Ink use a "colon within 30 chars = Speaker:" heuristic, which turns `http://example.com` into speaker `http` and `Meet me at 12:30` into speaker `Meet me at 12`.

### D9. `StartConversation` wipes every Blueprint binding
`DialogueRunnerComponent.cpp:248` — `OnConversationFinished.Clear()` at the top of `StartConversation`, re-adding only itself. This destroys the `ADialoguePlayerController` binding, `UNarrativeCinematicsComponent::OnConversationEnded`, and every designer BP binding to the `BlueprintAssignable` delegate.

Concretely: **the cinematic camera cuts in on line 1 and never returns to the player pawn.** `SDialogueMenu.cpp:22` has the mirror bug, calling `Clear()` instead of `RemoveAll(this)`.

### D10. Bark cooldowns live on the shared asset
`BarkSet.h:50` — `mutable double NextAllowedTime; mutable int32 PlayCount;` mutated at `BarkComponent.cpp:292`. Ten guards sharing `BS_GuardBarks` share one cooldown, `MaxPlays=1` fires once for the entire level, and `PlayCount` persists across PIE sessions until the editor restarts. This state belongs on the component, not the asset.

### D11. Replication only mirrors state written through its own RPCs
`NarrativeReplicator.cpp:31` — `PullFromSubsystem()` is called only from the four `Server*_Implementation` bodies, but the dialogue runner writes state directly via `State->SetBool()`, bypassing it. Clients never see narrative state produced by actual gameplay. Also: `ANarrativeReplicator` is never `SetOwner`'d, so client→server RPCs are dropped by the net driver; the RPCs have no `WithValidation` and no input checking; and `Facts.Floats` / `Facts.Strings` are never replicated at all.

### D12. Editor hitch every 5 minutes
`NarrativeDirector.cpp:81, 98, 124, 140` — `AD.GetAsset()` synchronously loads packages, driven from an `FTSTicker` on the game thread every 300s, forever. On a project with hundreds of conversations this is a recurring multi-second freeze with no progress UI.

### D13. Variable rename does a naive substring replace
`ConversationAssetEditor.cpp:1016` — renaming `Has` → `Owns` rewrites `HasRing`, `HasKey`, `HasQuestItem` across the whole conversation. The code comment acknowledges the bug and does it anyway.

---

## E. The WYSIWYG promise vs. what ships

There is **no Details panel** on any conversation asset — the toolkit registers only Graph, Preview, State, Craft and AI tabs. So anything the bespoke widgets miss has no generic fallback.

**Reachable only by hand-editing JSON:**

| Feature | Note |
|---|---|
| Line-level `tags` | `require`/`set`/`event` on a single line. Honoured at runtime (`DialogueRunnerComponent.cpp:421`), documented as a headline feature, editable nowhere. |
| `addtag` / `removetag` | No GameplayTag picker anywhere, despite `GameplayTagsManager.h` being included. |
| `AllowInput` page tag | Real runtime feature, no affordance. |
| Choice `localizationKey` | Only *line* loc keys are editable. |
| Cinematic `cameraShake` class | The node exposes Scale but never the class. Hand-writing a UE class path into JSON isn't realistic authoring. |
| Arbitrary `startPageId` | "Set as Start Page" renames the node to literally `Start` and hard-codes the ID. |
| Page-level tags other than `require` | Craft tab offers `pageId` + `require` only; action pills are wired for choices only. |

**Also broken in the Craft tab:**

- The **page search box does nothing** — `SNew(SSearchBox)` with no `OnTextChanged` or `OnTextCommitted` (`SConversationCrafterWidget.cpp:97`).
- The **speaker field is a plain text box**, not the documented combo of NVR speakers + Game Context characters. `SpeakerOptions` is rebuilt every frame and then never bound to any widget (`:411`). The autocomplete exists only on graph nodes.
- **Craft-tab page rename doesn't repair referring `goto` tags** (`:356`), silently breaking every link to that page. The graph rename path does it correctly.
- **`PromptAddToRegistry`** — the "variable not registered, add it?" flow — is a stub that only writes to the log (`:1320`).

---

## F. Version-control friendliness

Mostly better than expected, with one serious flaw.

**Good:** the sidecar is pretty-printed (tab-indented, one field per line). Serialization is a complete reflection dump, so every `UPROPERTY` survives in both directions. Tag map order is insertion-ordered, not hash-ordered, so a load→save cycle with no edits doesn't churn the file.

**The serious flaw:** `ConversationAssetEditor.cpp:2781` calls `FFileHelper::SaveStringToFile` with **no `EEncodingOptions`**, defaulting to `AutoDetect`. Add one curly apostrophe or accented character to any line and the whole file's encoding flips and every byte is rewritten. Your own shared helper does it correctly — `NarrativeSidecarUtils.cpp:32` passes `ForceUTF8WithoutBOM` — so Quest, BarkSet and Registry sidecars are stable while conversation sidecars are not.

**Other gaps:**

- **No schema version field.** A future `UPROPERTY` rename silently drops that field on load, `LoadSidecarJson` reports success, and Ctrl+S writes the truncated data back over the user's file. There's no migration hook and no way to add one without a version field.
- **No staleness detection.** No directory watcher, no timestamp, no hash, no conflict prompt. Edit the JSON in VS Code with the editor open, click anything, Ctrl+S — hand edits gone, no dialog, no undo.
- **The sidecar is only written by the asset editor's Save.** Content Browser save, "Save All", and any cook or CI commit update the `.uasset` and leave the `.json` stale. The two files drift apart in version control with no warning.
- **Tag keys get silently case-rewritten** (`SConversationGraphNode.cpp:922`): typing `require` stores `Require`, `set` → `Set`. Runtime still works (`FName` is case-insensitive) but the file text changes under the author and diverges from the docs, the importer, and the AI output.

---

## G. Polish items

- **`EvaluateSimple` doesn't support parentheses, negation, quoted strings, or variable-to-variable comparison.** `(A || B) && C` fails closed. `Name=="John Doe"` compares against the literal including quote marks and never matches. `&&`/`||` precedence *is* correct. Unknown variables log a warning on **every evaluation** — log spam if evaluated per frame. Silently wrong rather than failed: `QuestState_X>=Started` treats any non-`==` operator as `!=`, and string facts do the same with `>`/`<`.
- **`NarrativePreviewQuestStore::CheckSingleCondition` is a separate fork of the parser** used by the editor preview, and its operator handling already diverges — editor previews won't match in-game results.
- **14 customer-facing `UPROPERTY`s have no tooltip**, including `FNB_BarkEntry::Text` (the primary content field of the bark system), `CooldownSeconds`, and all three top-level collections on both the registry and the game context. In each case the nearest preceding comment is a decorative divider, so the rendered tooltip is a row of box-drawing glyphs.
- **`ENB_QuestState` has no `UMETA(DisplayName)` on any entry** — raw identifiers surface in Blueprint pin dropdowns. Same for `EQuestStageState`, `EDialogueBoxPosition`, `EDialogueBoxHorizontal`. The other four `ENB_` enums are clean.
- **No `UPROPERTY`-level clamps** on `FNB_BarkEntry::Priority/Weight/CooldownSeconds/MaxPlays` — the limits exist only inside the Slate spin boxes.
- **172 `UE_LOG` calls, nearly all to `LogTemp`.** Declare a `LogNarrativeBridge` category.
- **Validation exists but is invisible.** The Validate button genuinely checks dangling gotos, unregistered variables, and empty pages — but dumps results into a single message-dialog blob. No node is coloured, nothing is clickable, and there's no unreachable-page or duplicate-ID detection. It also reads `Pages` without syncing first, so it validates stale data.
- **`FNarrativeVariableRegistryEditor` holds a bare `UObject*` with no `FGCObject`**, unlike the conversation, bark and quest toolkits which all implement it correctly.
- **`AssetRegistry` is used without being declared** in `NarrativeCore.Build.cs` — resolves transitively through `Engine` today, fragile under stricter IWYU.
- **`NarrativeRegistrySeeder` filters on `PackagePaths.Add("/Game")`**, so registries shipped inside the plugin are never found. *Unverified* — needs a packaged build to confirm.
- **Docs:** `QuickStart.md` is closest to shippable but references features I couldn't confirm ship and never discloses that AI generation transmits data off-machine. `DemoMap_Setup.md` is a recipe addressed to you for a map that doesn't exist. `LaunchGuide` must not ship. `NarrativeBridge_ProjectContext.md` is stale — it describes a `NarativeDialogueEditor.cpp` typo file and a `NarrativeQuestEditor` module that no longer exist, and calls the asset `UConversationMock` when it's actually `UConversationAsset`.

---

## Suggested order

**Phase 1 — stop the bleeding (nothing else matters until these are done)**

1. A1 — orphaned pages survive sync
2. A2/A3 — rename and duplicate-ID data loss
3. D2 — graph edits dirty the asset
4. C1 — move API keys off `config=Game`
5. C3/C4 — build fixes (bogus module dep, include case)

**Phase 2 — make the headline features real**

6. D1 — restore pins, make wires read/write `goto`
7. D3 — Game Context Overview tab
8. D5 — quest/bark action editors actually commit
9. A4/A5 — safe sidecar sync, no fabricated lines
10. C2 — wire BYOK through all five call sites, delete hardcoded keys

**Phase 3 — the things veterans will notice**

11. D6 — `FScopedTransaction` everywhere (mechanical, high perceived value, subsumes D4)
12. F — UTF-8 encoding, schema version, staleness warning, save hook on the asset
13. E — line-level tags, GameplayTag picker, working search box, speaker combo
14. A6/D9/D10/D11 — quest save, delegate `Clear()`, bark state, replication

**Phase 4 — ship**

15. Demo content + Example Project
16. UE version port, `.uplugin` fields, folder structure, `FilterPlugin.ini`
17. Docs rewrite, live `DocsURL`/`SupportURL`, third-party declaration
18. Tooltips, UMETA, clamps, log category, copyright headers

---

*Findings in sections A–D were independently confirmed against the source. Items marked "unverified" need a build or a look at files I lost access to mid-session.*
