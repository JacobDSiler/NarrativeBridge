# Narrative Bridge — Phase 1 fixes

Data-loss, build, and credential-leakage fixes. 19 files, +727 / −93.

**Not compiled.** There's no Unreal toolchain in this environment, so this is careful static work reviewed adversarially by a second pass, not verified code. Build it before trusting it. Likely failure mode is a missing include or a UE 5.4 API signature drift, not logic.

## Applying

Two copies of the same change, use whichever suits you:

- **`NarrativeBridge_Phase1.patch`** — `git apply` from the plugin root (`Plugins/NarrativeBridge/`). Paths are relative to it. Review with `git apply --stat` / `--check` first.
- **`NarrativeBridge_Phase1_files.zip`** — complete replacement files under `changed-files/`, same tree layout. Use if the patch conflicts because you've edited since.

One new file: `Source/NarrativeCore/Private/NarrativeBridgeSettings.cpp`. Regenerate project files after applying, since a new .cpp and new UCLASS were added.

## What changed and why

### 1. Ctrl+S no longer deletes Craft-tab pages
`ConversationAssetEditor.cpp` — `SyncGraphBackToConversation()`

Was: `Pages.Empty()` then rebuild purely from graph nodes. Any page created in the Craft tab has no node, so it was dropped — and this runs before every save.

Now: pages are matched and consumed one-shot; anything left unclaimed is re-appended, and a graph node is created for it so the two views agree from then on. Rescued nodes are auto-laid-out to the right of existing ones rather than stacking at the origin.

### 2. Renaming a node no longer eats Lines[1..N]
`ConversationGraphNode.h/.cpp`, `ConversationAssetEditor.cpp`

Was: the merge map was keyed by PageId, so after a rename the lookup missed and the page was rebuilt from the node — which only carries the first line. Lines 2..N, per-line Sound, LocalizationKey and line-level tags were lost.

Now: a new transient `UConversationGraphNode::PreviousPageId` records the outgoing id. Set by `RequestRenameNode`, `PerformSmartRename` (both target and collision node) and `PreEditChange`, so Details-panel edits are covered too. Guarded on `IsNone()` so A→B→C still remembers A.

The merge checks `PreviousPageId` **before** `PageId`. That order is deliberate: renaming onto an occupied name is supported, and checking the current id first would let a renamed node steal another node's page.

### 3. Duplicate PageIds no longer collapse
Was: `TMap::Add` overwrote, destroying the first page's content, and the second node then moved from an already-moved-from entry and got an empty shell.

Now: duplicates and blank titles are detected, given fresh ids, and reported in a dialog listing every rename.

Deliberately **not** rewriting `goto` tags or `StartPageId` here — the *first* node keeps the name, so existing references still resolve to it, which is almost certainly what was meant. The dialog tells the author to check.

### 4. `(Empty page)` is no longer written into your dialogue
Was: the display placeholder for a line-less page got materialised as a real line, so choice-only hub pages were corrupted just by being opened and saved.

Now: guarded independently of whether the page has lines — a node's cached text goes stale the moment the Craft tab edits the page, so the naive check wasn't enough.

### 5. Graph edits mark the asset unsaved
`ConversationGraph.h/.cpp`, `ConversationGraphNode.h/.cpp`, `ConversationAssetEditor.cpp`

Was: the graph lives in the transient package, so `Node->Modify()` dirtied *that*. Typing dialogue into a node left the asset clean — no save prompt, work discarded on close.

Now: `UConversationGraph::OwningConversation` (weak back-pointer, set at graph creation) plus an override of `UConversationGraphNode::Modify()` that routes the dirty flag to the asset. All ~20 existing `Node->Modify()` call sites are fixed without touching any of them. `OnGraphChanged` also marks dirty, guarded against re-entry during sync.

### 6. Deleting a node still deletes its page
This one is a bug *introduced by* fix 1 and caught in review: a deleted node's page looks identical to an orphaned Craft-tab page, so the rescue would have resurrected it on the next save.

`FConversationAssetEditor::DeletedPageIds` records deletions (covering Cut, which routes through Delete); the rescue skips them and the set is cleared each sync.

### 7. API keys no longer ship inside customers' games
`NarrativeBridgeSettings.h`, new `NarrativeBridgeSettings.cpp`, 5 call sites, `NarrativeDialogueEditor.cpp`

Was: `AIWorkerKey` and `AIDirectKey` were `config` on a `config=Game, defaultconfig` class, so they serialised into `Config/DefaultGame.ini` — committed to source control and cooked into packaged builds. Anyone following the BYOK instructions was shipping their live Gemini or OpenAI key in their released game. The tooltip claimed "Never shipped with builds."

Now: a new `UNarrativeBridgeUserSettings` (`config=EditorPerProjectUserSettings`, `PasswordField=true`) under Editor Preferences → Plugins → Narrative Bridge Keys. Per-user, never packaged.

`MigrateLegacyKeys()` runs once on module startup and moves any existing keys across. It reads and removes them via `GConfig` against `GetDefaultConfigFilename()` — note that `SaveConfig()` on a `defaultconfig` class writes `Saved/Config/.../Game.ini`, **not** `DefaultGame.ini`, so it would have left the committed copy of the secret exactly where it was.

> **Do this yourself:** if a key ever reached a public repo, rotate it. The migration cleans the file; it can't un-publish what was already pushed.

All five worker-key call sites now go through `UNarrativeBridgeUserSettings::GetEffectiveWorkerKey()`. Single choke point on purpose — swapping the shared fallback key for per-customer trial tokens is now a change to one function instead of five widgets. The `TODO` there marks the spot.

### 8. Build fixes
- `NarrativeDialogueEditor.Build.cs` — removed the `"NarrativeBridge"` public dependency. No such module exists in the plugin; it was resolving against your game project's module, which customers (and Epic's build machines) won't have.
- `NBTestBootStrap.h/.cpp` — include case now matches the filenames. Was Windows-only; failed on Mac, Linux, and Epic's toolchain.
- `NarrativeCore.Build.cs` — declared `AssetRegistry`, used by `NarrativeRegistrySeeder.cpp` but only resolving transitively through `Engine`.

## Worth testing after building

1. Craft tab → add 3 pages → Ctrl+S → reopen. All three should be there, with nodes.
2. Rename a node with 4 lines on it → save → reopen. All 4 lines intact.
3. Rename node A onto node B's name → both should keep their own lines.
4. Delete a node → Ctrl+S → reopen. It should stay deleted.
5. Choice-only page with no lines → open → save. No `(Empty page)` line appears.
6. Type in a node, close the editor without saving. You should get a save prompt.
7. Check `Config/DefaultGame.ini` after first editor launch — the key lines should be gone, and the key present under Editor Preferences → Plugins → Narrative Bridge Keys.

## Deliberately not in this phase

Graph pins/wires (they don't exist — `CreatePinWidgets()` is commented out), the Game Context Overview tab (its widget is dead code), quest/bark action editors (no commit handlers), the undo/transaction sweep, and the trial-token backend. Those are Phase 2 and 3 in the audit.
