# NarrativeBridge — Reconstruction Handover

Author: Jacob Siler (J.D. Siler). Target: UE 5.2 plugin, Fab marketplace. Original path: `<Project>/Plugins/NarrativeBridge/`.
The C: drive was wiped. This bundle is everything that survived in the chat sandbox. READ SECTION 1 FIRST: the bundle is NOT the final state.

## 1. What this bundle is (and is not)

`NarrativeBridge/` is a best-effort reassembled plugin tree:
- BASE = an older full-plugin snapshot (`NarrativeBridge.zip`, Dec 2025 file dates): `.uplugin`, `NarrativeCore.Build.cs`, graph editor files (ConversationGraph*, SConversationGraphNode/ChoiceRow/Pin), importers (Yarn/Ink/CSV/JSON), SDialogueMenu, Bark*, Trigger, Replicator, PreviewQuestStore, QuestSubsystem, NarrativeQuestEditor stub, etc.
- OVERLAY = newer files written during later chat sessions (registry, state subsystem, game context, Craft tab, AI tab, runner, etc.), copied over the base by name.

NOT recoverable from files (existed only on Jacob's machine via Claude Code, or only as chat text):
1. Claude Code changes: Import Chapter / Import Full Book / Merge From Context buttons + `UNarrativeGameContext::MergeFrom()`, settings-driven `AITemperature`/`AIMaxOutputTokens`, project `CONTEXT.md`.
2. TTS system (spec in section 7; never saved as files).
3. `FixRequireOperators` and the stricter AI system prompt (spec/code in section 6).
4. Content assets (`.uasset`): NVR_Global, NGC_Global, test conversations, icon `Content/NarrativeBridge/Dialogue/Icons/conversation_icon.png`. JSON sidecars for tests are in `extras/`.
5. Exact final macro state of `NarrativeGameContext.h` (see 5.3).

Known risk: the base tree's older runtime files (NarrativeStateStore, NarrativeQuestSubsystem, NarrativePreviewQuestStore, SDialogueMenu, etc.) may conflict with or duplicate the newer `UNarrativeStateSubsystem`. Compile, then reconcile. Where a base file conflicts with the project context doc, prefer the newer overlay and delete the old.
Also: `NarrativeCore.Build.cs` was patched here to add `AssetRegistry` (needed by the registry seeder). `NarrativeDialogueEditor.Build.cs` is the newer version (has HTTP, AssetRegistry, Json etc.).

## 2. Placement
- Runtime: `Source/NarrativeCore/{Public,Private}` — DialogueRunnerComponent, NarrativeStateSubsystem (EvaluateSimple only in .cpp), NarrativeRegistrySeeder.cpp (holds Initialize + SeedFromRegistries), NarrativeVariableRegistry.h, NarrativeGameContext.h/.cpp, NarrativeTagEventListenerComponent, NarrativeTriggerComponent, NarrativeDebugCommands.cpp (v2; v1 in extras).
- Editor: `Source/NarrativeDialogueEditor/{Public,Private}` — everything else.
- Editor module file is `NarativeDialogueEditor.cpp` (intentional typo). Keep exactly ONE of `NarativeDialogueEditor.cpp` / `NarrativeDialogueEditor.cpp`, otherwise LNK2005/LNK1169. This happened repeatedly.
- `NarrativeQuestEditor` is a stub: implement or remove from `.uplugin`.
- `extras/NarrativeBridge_ProjectContext.md` (405 lines) is the earlier full project-context doc; `extras/NarrativeBridge_Analysis.md` is a code analysis. Read both.
- `extras/worker.js` = corrected Cloudflare Worker.

## 3. Architecture
Modules: NarrativeCore (Runtime), NarrativeDialogueEditor (Editor), NarrativeQuestEditor (stub).

Sidecar JSON: each `UConversationMock` asset has a `.json` next to the `.uasset`. Toolbar "Sync JSON" (`LoadSidecarJson`) = sidecar → asset → rebuild graph, then `CrafterWidget->RefreshFromAsset()`. Ctrl+S (`SaveAsset_Execute`) = graph → asset → write sidecar.

Smart start (`DialogueRunnerComponent::StartConversation`): empty FName/NAME_None entry triggers scoring of entry pages by number of AND-terms in the page-level `require` (`A && B` = 2, simple = 1, none = 0); highest passing score wins.

Tag key contract (choice/page tags): `require`, `goto`, `set` (always overwrites), `setdefault` (only if unset; checks all fact stores), `event`, `addtag`/`removetag`, `QuestStart/Complete/Fail/Abandon`; all others are broadcast via OnTag + OnTagNative.

`UNarrativeStateSubsystem` (GameInstanceSubsystem): `FNB_Facts` {Ints, Floats, Bools, Strings maps ONLY — no functions, UFUNCTION inside it broke the build}, GameplayTag container, Set/Get Bool/Int/Float/Str inline, `EvaluateSimple(expr)` supporting `== != > < >= <=`, `&&`, `||`, `tag:`, `QuestState_X==Started`. Fail-closed on unknown variable: logs "Variable 'X' not found in any fact store. Condition fails." (intentional). `SeedFromRegistries()` runs from `Initialize()`, deferred via `OnFilesLoaded` if the asset registry is still loading; uses `FARFilter.ClassPaths` + `GetClassPathName()` (not ClassNames), PackagePaths `/Game`, only writes missing facts, globals first. Categories `NarrativeBridge|State|Bool/Int/Float/String/Tags`.

`UNarrativeVariableRegistry` (UDataAsset, "NVR"): Variables (`FNB_VariableEntry`: Name, Type Bool/Int/Float/String, Description, Category, bHasDefault, DefaultValue), Quests (`FNB_QuestEntry`: QuestId, DisplayName, Description, Category), Speakers (`FNB_SpeakerEntry`: Name, Description), `bIsGlobal`, `RegistryName`, lookup helpers. Default asset name `NVR_Global`.

`UNarrativeGameContext` (UDataAsset, "NGC", the story bible): GameTitle, Genre, Setting, WorldTone (`ENB_WorldTone`), bIsGlobal, KeyLore, Characters (`FNB_CharacterEntry`: Name, Role, Personality, SpeakingStyle, Relationships), Factions (`FNB_FactionEntry`: Name, Description, Alignment), Glossary (`FNB_GlossaryEntry`: Term, Definition); `GetAllCharacterNames()`, `FindCharacter()`, `ToPromptSummary()`, `MergeFrom()` (Claude Code addition; re-implement: merge characters by name filling empty fields, factions skip if exists, glossary dedupe case-insensitive, setting/keyLore append if first 40 chars absent, title/genre only if empty). Default name `NGC_Global`. First one is global; if several exist, smart-suggest.

`DialogueRunnerComponent`: `NB_GetOwningPC()` (PC → Pawn → player 0), `NB_GetViewport()` (LocalPlayer->ViewportClient), `EnsureDialogueWidget()`, `PassesRequire()` via state subsystem, `ApplySetOrEvent()`. Runner should live on PlayerController/Pawn, not the NPC (multiplayer).

Debug console cmds (NarrativeDebugCommands.cpp): `nb.state`, `nb.quests`, `nb.all`, `nb.set b|i|f|s Key Value`, `nb.quest start|complete|fail|abandon QuestID`.

## 4. Editor architecture
- `ConversationAssetEditor`: tabs GraphTabId, PreviewTabId, StateTabId, CraftTabId, `"ConversationEditor_AI"`. Layout name `ConversationEditor_Layout_v3` (bump the name to force a fresh layout; Craft tab otherwise doesn't appear): top stack Craft + AI + Graph (Craft foreground), below Preview and State & Tags. `StartPreviewFromStart()` calls `StopPreview(false)` so State & Tags is preserved. `SpawnCraftTab` calls `CrafterWidget->RefreshFromAsset()` after construction. Synthetic "Next" button injection removed.
- `SConversationCrafterWidget` (Craft tab): split view. Left: page list, colour dots (green = has `require`, blue = mid, grey = terminal), search, Add Page. Right: page header (Page ID + condition builder), Lines (Speaker combo = "Player" first, then NVR speakers + all NGC character names, plus free-type override; multi-line text), Choices (text, condition builder, action pills: Go To page combo, Set Variable, Set Default, Start/Complete Quest, Fire Event, existing tags as editable pills). Condition builder: variable picker (registry variables + `QuestState_<id>`), operator combo, value, AND/OR, Raw-text toggle (`bRawModeByField`), `ParseCondition`/`SerializeCondition`. `FNB_DialogueLine::Speaker` is FName, Text is FText (use `FText::FromName` / `FName(*T.ToString())`). Unbuilt: "prompt to add to registry" modal (currently only logs).
- `SConversationAIWidget` (AI tab): persisted form fields (GConfig `[NarrativeBridge.AIWidget]` in `GEditorPerProjectIni`, bound with `.Text_Lambda`/`.Value_Lambda`, `SaveFormState`), game-context picker, GameContext prefix in `BuildPrompt`, scrollable dialogue preview box, Apply to Asset and Copy JSON buttons, JSON bracket repair for truncated output (use `TCHAR('{')` comparisons, never multi-line TEXT constants: C2001).
- Registry editor (`NarrativeRegistryEditor` + Widget): Variables / Quests tabs, `SExpandableArea` per category, inline editing, duplicate-name red tint, search, add/delete, `OnRegistryModified()` marks dirty. Opens on double-click via asset actions; factory "Narrative Variable Registry".
- Game Context editor (`NarrativeGameContextEditor` + Widget): tabs Overview / Characters / Factions / Glossary; AI import of manuscript text (merge mode, game-thread apply, auto close/reopen editor after import via `UAssetEditorSubsystem`).
- Module `RegisterAssetActions()` registers `FConversationAssetTypeActions`, `FNarrativeVariableRegistryAssetActions`, `FNarrativeGameContextAssetActions`; references `UNarrativeGameContextFactory::StaticClass()` (otherwise asset opens in plain Details); registers importer factories (Yarn/Ink/CSV/JSON), style set `NarrativeBridgeStyle`, `FConversationGraphNodeFactory`, details customization for ConversationMock, File menu "Import Yarn File".
- Build deps (editor): public Core, CoreUObject, Engine, Slate, SlateCore, GraphEditor, KismetWidgets, Kismet; private Slate, SlateCore, ApplicationCore, TimeManagement, InputCore, EditorStyle, ToolWidgets, UnrealEd, ToolMenus, PropertyEditor, AssetTools, EditorSubsystem, DesktopPlatform, KismetCompiler, UMG, UMGEditor, Json, JsonUtilities, XmlParser, Projects, NarrativeCore, HTTP, AssetRegistry; `PublicIncludePaths` adds `NarrativeCore/Public`. Planned TTS adds AudioEditor, Settings.

## 5. Pitfalls already solved
1. Slate: combo `OptionsSource` arrays must be members; `OnGenerateWidget` lambdas null-guard `TSharedPtr<FString>` (crash in `FText::FromString`); HTTP callbacks marshal UObject writes with `AsyncTask(ENamedThreads::GameThread, ...)` (otherwise imports produced empty assets).
2. `SEditableTextBox` has no `ColorAndOpacity`. Needed includes: `SMultiLineEditableTextBox`, `SWrapBox.h`, NarrativeVariableRegistry.h in factory header, NarrativeRegistryEditor.h in widget cpp. Ternary of `SNew` needs if/else assigning `TSharedRef<SWidget>`.
3. DLL linkage C4273 on NarrativeGameContext: Claude's version removed `NARRATIVECORE_API` from UCLASS and structs, structs plain `USTRUCT()`. The Claude Code version retained `NARRATIVECORE_API` on the UCLASS and compiled and ran. Start with `NARRATIVECORE_API` on the UCLASS only, structs plain `USTRUCT()` without it; if C4273 reappears, drop it.
4. Never paste .h content into .cpp (caused C3668/C2143 waves); duplicate module file (see 2).
5. Seeder: HasRing "not found" until NVR had default set.
6. Gemini quality issues: `"require": "X=true"` (must be `==`), `nativeClass` must be `"None"`, empty pages with speaker "None"/"(Empty page)". See section 6.

## 6. AI generation
Endpoint: `POST https://twilight-dew-e570.jacobdsiler.workers.dev/gemini` (Cloudflare Worker, Gemini 2.5 Flash). Header `X-NarrativeBridge-Key: NB_SHARED_KEY_REDACTED`. Body `{prompt, systemInstruction, config:{temperature,maxOutputTokens}}` → `{text}` or `{error}`. 120 req/hr/IP. Secret `GEMINI_KEY` lives in Cloudflare. Worker also has unrelated `/fetch-recipe` ("Our Kitchen" app). `extras/worker.js` is the corrected version (key check right after rate limit, before body parse; CORS allows `X-NarrativeBridge-Key`). maxOutputTokens 8192; prompt asks 4–6 pages, "do not truncate"; extraction prompt "NO limit on array length".
Immersive `ToPromptSummary()` (outputs NarrativeGameContext.h has it): "You are writing dialogue for \"X\"…", `THE WORLD:`, `WHAT EVERYONE KNOWS:`, tone line "use the world's own vocabulary, not generic fantasy or sci-fi language", per character `Voice:` before `Character:`, `WORLD VOCABULARY (use these terms naturally in dialogue)`.
`FixRequireOperators` (never applied to saved files; re-add in AI widget after parsing JSON): inside every `"require"` string value, replace a lone `=` (not part of `==`, `!=`, `>=`, `<=`) with `==`. Add to the system prompt: use `==` not `=`; `nativeClass` must be `"None"`; `lines[]` is NPC dialogue only, speaker never "None", never "(Empty page)"; choices go in `choices[]`.

## 7. TTS plan (designed, not built)
`ENB_TTSProvider` {None, GoogleTTS, OpenAITTS, ElevenLabs}; add `TTSProvider`, `VoiceId`, `LanguageCode` to `FNB_SpeakerEntry`. `UNarrativeTTSSettings` (Config=EditorPerProjectUserSettings; API keys never shipped; registered under Project Settings → Plugins → Narrative Bridge TTS; AudioOutputFolder). `FNarrativeTTSManager`, editor-only, sequential HTTP, saves SoundWave assets to `Content/{AudioOutputFolder}/{ConvName}/{PageId}_{LineIndex}`. "Generate Voice Audio" button in Craft tab. Edit-time generation chosen over runtime AI chatbot.

## 8. Test content (recreate)
NVR_Global: Bool `HasRing` (bHasDefault true, default false); quest `FindRing` ("Find the Villager's Ring"). Test conversation `extras/QuestStartTest.json` (pages StartHasRing score 2, Start, QuestActive, QuestActiveHasRing, QuestDone, etc.). `extras/ClemFarrow.json` = hand-fixed AI conversation. `extras/DropCubes_sidecar_v2.json`.

## 9. World facts (for NGC; novel "Sky Bridge" by J.D. Siler)
Stella = planet. Pleione = a continent on Stella with seven main regions (Elekra, Merope, Maia (coastal), …). Sterope = Elekra capital, Sky Bridge, Inquiry Office (Skylark HQ), cavorite refineries north. Halcyon Sea; Andaire (fogbound outer isle, mercenary compound); Agron; Broka; Torton (mining town); Elekra Flight Base. Terms: cavorite, cogwatch, Laarka (currency), airbus, ornithopter, Henson ACs, Swallows (cadets), Skylarks (intelligence/peacekeeping). Characters: Fin, Stanton (Skylark office manager, dry, formal), Annette, Earskin (Weatherall), Brint, Melanie, Clem Farrow, Everett, Bruce Blackthorn, Frank, Spike, Howland, Elliston, Arthur, Jim, Rummel, Morna, Maia, Harin, Farron, Henson. Do not call Merope a celestial body; avoid plot leakage in setting fields.

## 10. Backlog
Chunked full-book import (~12k-char overlapping chunks, progress); validation pass (red nodes for broken gotos / unregistered variables); registry-add prompt in Craft; replication (runner on PlayerController); Quest Crafter; runtime AI nodes; NarrativeQuestEditor decision; state save/load; TTS; verify Craft items (condition parse, goto pill value, speaker autocomplete); full ring-quest PIE test.

## 11. Suggested reconstruction order
1. Create plugin folder, drop `NarrativeBridge/`. 2. Resolve duplicate/old runtime files, compile NarrativeCore. 3. Compile editor. 4. Recreate NVR_Global / NGC_Global, import sidecar JSONs, run `QuestStartTest`. 5. Re-add MergeFrom, chapter/book import, FixRequireOperators, TTS from specs above. 6. Initialise git and push to GitHub immediately.
