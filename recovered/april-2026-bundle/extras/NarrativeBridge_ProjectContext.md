# NarrativeBridge UE5 Plugin — Full Project Context

> Generated for use with Claude Code. This document describes the complete state of the NarrativeBridge plugin as of April 2026.

---

## Overview

NarrativeBridge is a UE5 plugin (developed for UE 5.2) that provides a complete dialogue and quest authoring system with three tiers:

1. **Runtime** — dialogue runner, state management, quest tracking, event system
2. **Editor** — WYSIWYG Craft tab, AI generation tab, registry editor, game context editor
3. **Data** — conversation assets (JSON sidecar pattern), variable registries, game context assets

**Plugin location:** `NarrativeBridge/` (inside project's `Plugins/` folder)  
**Project:** `C:\Users\serpe\Documents\Unreal Projects\NarrativeBridge\`  
**Firebase project:** `miscellaneous-117e9`  
**Live demo:** `beam.jacobsiler.com`  
**AI Worker:** `https://twilight-dew-e570.jacobdsiler.workers.dev/gemini`

---

## Module Structure

```
NarrativeBridge/Source/
├── NarrativeCore/              ← Runtime module
│   ├── Public/
│   │   ├── DialogueRunnerComponent.h
│   │   ├── NarrativeStateSubsystem.h
│   │   ├── NarrativeVariableRegistry.h
│   │   ├── NarrativeGameContext.h       ← NEW
│   │   ├── NarrativeEventSubsystem.h
│   │   ├── NarrativeQuestSubsystem.h
│   │   └── ... (existing runtime headers)
│   └── Private/
│       ├── DialogueRunnerComponent.cpp
│       ├── NarrativeStateSubsystem.cpp  ← EvaluateSimple only
│       ├── NarrativeRegistrySeeder.cpp  ← Initialize + SeedFromRegistries
│       ├── NarrativeDebugCommands.cpp
│       └── NarrativeGameContext.cpp     ← NEW (stub)
│
└── NarrativeDialogueEditor/    ← Editor module
    ├── Public/
    │   ├── ConversationAssetEditor.h
    │   ├── SConversationCrafterWidget.h
    │   ├── SConversationAIWidget.h
    │   ├── NarrativeRegistryEditor.h
    │   ├── NarrativeRegistryEditorWidget.h
    │   ├── NarrativeVariableRegistryAssetActions.h
    │   ├── NarrativeVariableRegistryFactory.h
    │   ├── NarrativeGameContextEditor.h    ← NEW
    │   ├── NarrativeGameContextWidget.h    ← NEW
    │   ├── NarrativeGameContextFactory.h   ← NEW
    │   └── NarrativeGameContextAssetActions.h ← NEW
    └── Private/
        ├── ConversationAssetEditor.cpp
        ├── SConversationCrafterWidget.cpp
        ├── SConversationAIWidget.cpp
        ├── NarativeDialogueEditor.cpp      ← NOTE: intentional typo in filename
        ├── NarrativeRegistryEditor.cpp
        ├── NarrativeRegistryEditorWidget.cpp
        ├── NarrativeVariableRegistryAssetActions.cpp
        ├── NarrativeVariableRegistryFactory.cpp
        ├── NarrativeGameContextEditor.cpp  ← NEW
        ├── NarrativeGameContextWidget.cpp  ← NEW
        └── NarrativeGameContextAssetActions.cpp ← NEW
```

> ⚠️ **Important:** There are TWO module files in Private — `NarativeDialogueEditor.cpp` (the active one, misspelled) and `NarrativeDialogueEditor.cpp`. Only ONE must exist at a time or you get LNK2005 duplicate symbol errors. The correctly-spelled one should be kept, the misspelled one deleted if both are present.

---

## Key Data Types (NarrativeCore/Public/)

### NarrativeVariableRegistry.h
```cpp
enum class ENB_VarType : uint8 { Bool, Int, Float, String }

struct FNB_VariableEntry {
    FName Name; ENB_VarType Type; FString Description;
    FString Category; bool bHasDefault; FString DefaultValue;
}

struct FNB_QuestEntry {
    FName QuestId; FString DisplayName; FString Description; FString Category;
}

struct FNB_SpeakerEntry {
    FName Name; FString Description;
}

class UNarrativeVariableRegistry : public UDataAsset {
    FString RegistryName;
    bool bIsGlobal;
    TArray<FNB_VariableEntry> Variables;
    TArray<FNB_QuestEntry> Quests;
    TArray<FNB_SpeakerEntry> Speakers;
    // Helpers: FindVariable, FindQuest, FindSpeaker,
    //          GetAllVariableNames, GetAllQuestIds, GetAllSpeakerNames
}
```

### NarrativeGameContext.h
```cpp
enum class ENB_WorldTone : uint8 {
    Neutral, DarkGritty, Hopeful, Comedic, Mystery, Horror, Political, Romantic
}

struct FNB_CharacterEntry {
    FName Name; FString Role; FString Personality;
    FString SpeakingStyle; FString Relationships;
}

struct FNB_FactionEntry {
    FName Name; FString Description; FString Alignment;
}

struct FNB_GlossaryEntry {
    FString Term; FString Definition;
}

class UNarrativeGameContext : public UDataAsset {
    FString GameTitle; FString Genre; FString Setting;
    ENB_WorldTone WorldTone; bool bIsGlobal; FString KeyLore;
    TArray<FNB_CharacterEntry> Characters;
    TArray<FNB_FactionEntry> Factions;
    TArray<FNB_GlossaryEntry> Glossary;
    // Key helper:
    FString ToPromptSummary() const; // serialises to compact AI prompt
    TArray<FName> GetAllCharacterNames() const;
}
```

### NarrativeStateSubsystem.h
```cpp
struct FNB_Facts {
    TMap<FName, int32> Ints;
    TMap<FName, float> Floats;
    TMap<FName, bool> Bools;
    TMap<FName, FString> Strings;
}

class UNarrativeStateSubsystem : public UGameInstanceSubsystem {
    FNB_Facts Facts;
    FGameplayTagContainer Tags;
    FOnNarrativeChanged OnChanged; // delegate

    // State access
    void SetBool/GetBool, SetInt/GetInt, SetFloat/GetFloat, SetStr/GetStr
    void AddTag/RemoveTag/HasTag

    // Condition evaluation
    bool EvaluateSimple(const FString& Expr) const;

    // Registry seeding
    void SeedFromRegistries(); // called on Initialize, deferred if AR loading
}
```

### DialogueRunnerComponent.h (UConversationMock / FNB_Dialogue* types)
```cpp
struct FNB_DialogueLine {
    FName Speaker; FText Text; TMap<FName, FString> Tags;
}

struct FNB_DialogueChoice {
    FText Text; TMap<FName, FString> Tags;
}

struct FNB_DialoguePage {
    FName PageId;
    TArray<FNB_DialogueLine> Lines;
    TArray<FNB_DialogueChoice> Choices;
    TMap<FName, FString> Tags;
}

class UConversationMock : public UDataAsset {
    FName StartPageId;
    TArray<FNB_DialoguePage> Pages;
}
```

---

## Tag Key Contract (Dialogue JSON)

| Tag Key | Behaviour |
|---|---|
| `require` | Condition expression — gates lines, choices, pages |
| `goto` | Navigate to PageId |
| `set` | `Key=Value` — always overwrites |
| `setdefault` | `Key=Value` — only writes if variable doesn't exist yet |
| `event` | Fires `NarrativeEventSubsystem::BroadcastEvent(Name)` |
| `addtag` / `removetag` | GameplayTag operations |
| `QuestStart/Complete/Fail/Abandon` | Quest lifecycle (value = QuestId) |
| All other keys | Broadcast via OnTag + OnTagNative delegates |

### Condition Expression Syntax (EvaluateSimple)
```
HasRing==true
QuestState_FindRing==Started
Score>=10 && HasRing==true
tag:Narrative.PlayerMet.Villager
A==B || C==D
```

---

## Conversation Asset Pattern

Each `UConversationMock` asset has a **JSON sidecar** file alongside the `.uasset`.

**Workflow:**
1. Edit JSON sidecar directly OR use the Craft/AI tabs
2. Click **Sync JSON** toolbar button → loads sidecar into asset, rebuilds graph
3. **Ctrl+S** → saves asset and writes sidecar

**Smart Start** — `DialogueRunnerComponent` scores all pages by counting AND-terms in their `require` expression. Highest scoring page that passes all conditions wins. Empty `FName` or `NAME_None` triggers smart start.

---

## Editor Architecture

### ConversationAssetEditor (FConversationAssetEditor)
- `FAssetEditorToolkit` subclass
- Tab IDs: `GraphTabId`, `PreviewTabId`, `StateTabId`, `CraftTabId`, `ConversationEditor_AI`
- Layout name: `ConversationEditor_Layout_v3` (bump version to force fresh layout)
- Key methods: `LoadSidecarJson()`, `SyncGraphBackToConversation()`, `GetConversation()`
- After `LoadSidecarJson`: calls `CrafterWidget->RefreshFromAsset()`

### SConversationCrafterWidget
- Split view: page list left (colour dots: green=entry, blue=mid, grey=terminal), page detail right
- Speaker field: combo from NVR speakers + Game Context characters + free-type override
- Condition builder: dropdown (variable + operator + value) with AND/OR + Raw text toggle
- Action pills: Go To, Set Variable, Set Default, Quest tags, Fire Event
- `RefreshFromAsset()` — rebuilds page list and right panel

### SConversationAIWidget
- Form: NPC Name, Personality, Situation, Game Context picker, Quest, Tone, Choices/page, Extra notes
- **Form persistence:** saved to `GEditorPerProjectIni` under `[NarrativeBridge.AIWidget]`
- **Game Context:** auto-selects global context, prepends `ToPromptSummary()` to every prompt
- Worker: `POST https://twilight-dew-e570.jacobdsiler.workers.dev/gemini`
- Auth header: `X-NarrativeBridge-Key: NB_SHARED_KEY_REDACTED`
- Config: `temperature: 0.7`, `maxOutputTokens: 8192`
- Result text box is **editable** — user can fix JSON manually before applying
- Buttons: Generate, Regenerate, Copy JSON, Apply to Asset
- Apply enabled whenever `LastGeneratedJSON` is non-empty (works on manual edits too)
- JSON repair: counts unclosed `{[` and appends closers before validation

### NarrativeRegistryEditor (FNarrativeVariableRegistryEditor)
- Tabs: Variables, Quests
- Variables tab: search, category-collapsible sections, inline row editing, duplicate detection
- Quests tab: same pattern

### NarrativeGameContextEditor (FNarrativeGameContextEditor)
- Tabs: Overview, Characters, Factions, Glossary
- Overview: Import from Text/PDF button → sends to Gemini → **merge mode** (additive, not destructive)
- **Merge logic:**
  - Characters: merge by name, enriches empty fields on existing entries
  - Factions: skip if name exists
  - Glossary: case-insensitive dedup
  - Setting/KeyLore: append new content, don't replace
  - GameTitle/Genre: only fill if empty

---

## AI Worker (Cloudflare)

**URL:** `https://twilight-dew-e570.jacobdsiler.workers.dev/gemini`  
**Auth:** `X-NarrativeBridge-Key: NB_SHARED_KEY_REDACTED` OR allowed origin  
**Rate limit:** 120 req/hour per IP  
**Model:** `gemini-2.5-flash`

**Request body:**
```json
{
  "prompt": "...",
  "systemInstruction": "...",
  "config": {
    "temperature": 0.7,
    "maxOutputTokens": 8192
  }
}
```

**Response:** `{ "text": "..." }` or `{ "error": "..." }`

---

## Asset Registration (NarativeDialogueEditor.cpp)

The module registers:
- `FConversationAssetTypeActions` — double-click opens `FConversationAssetEditor`
- `FNarrativeVariableRegistryAssetActions` — double-click opens `FNarrativeRegistryEditor`
- `FNarrativeGameContextAssetActions` — double-click opens `FNarrativeGameContextEditor`
- `UNarrativeGameContextFactory::StaticClass()` — right-click create in Content Browser
- `UYarnImporterFactory`, `UCSVImporterFactory`, `UJSONImporterFactory`, `UInkImporterFactory`

---

## Build Dependencies

### NarrativeCore.Build.cs
```csharp
PublicDependencyModuleNames: Core, CoreUObject, Engine, GameplayTags
PrivateDependencyModuleNames: AssetRegistry, Json, JsonUtilities
```

### NarrativeDialogueEditor.Build.cs
```csharp
PublicDependencyModuleNames: Core, CoreUObject, Engine, Slate, SlateCore,
    GraphEditor, KismetWidgets, Kismet
PrivateDependencyModuleNames: Slate, SlateCore, ApplicationCore, TimeManagement,
    InputCore, EditorStyle, ToolWidgets, UnrealEd, ToolMenus, PropertyEditor,
    AssetTools, EditorSubsystem, DesktopPlatform, KismetCompiler,
    UMG, UMGEditor, Json, JsonUtilities, XmlParser, Projects,
    NarrativeCore, HTTP, AssetRegistry
```

---

## Known Architecture Notes

- `UConversationMock` name is temporary (placeholder class name)
- `NarrativeStateSubsystem` is GameInstance-scoped — persists entire session, no save/load yet
- Runner should be on PlayerController or Pawn, not NPC actor, for correct multiplayer routing
- `NarrativeRegistrySeeder` uses `OnFilesLoaded` delegate if asset registry isn't ready at init
- All editor classes are in `NarrativeDialogueEditor` module — no runtime editor code

---

## Pending / Planned Features

### High Priority
- **Craft tab condition builder** — verify require tags parse into dropdown terms correctly
- **Craft tab action pills** — verify goto dropdown shows correct page selected
- **NVR Speaker autocomplete** — verify Speaker combo shows registry speakers
- **Full ring quest PIE test** — end-to-end: no ring → talk → accept → get ring → return → complete

### Planned
- **Chunked full-book import** — split manuscript into ~12k char chunks, process sequentially, merge
- **Merge from NGC button** — copy entries from one context asset into another
- **Validation pass** — red nodes for broken gotos, unregistered variables
- **Replication** — runner on PlayerController, NPC holds asset only
- **Quest Crafter** — define quests with objectives, auto-generate QuestState_ conditions
- **Runtime AI nodes** — generate dialogue on-the-fly at runtime (separate tool)
- `NarrativeQuestEditor` module — either implement or remove from .uplugin
- **Save/Load** for `NarrativeStateSubsystem`

---

## Test Content

### NVR_Global (UNarrativeVariableRegistry)
- `HasRing` — Bool, `bHasDefault=true`, `DefaultValue="false"`
- Quest: `FindRing` / "Find the Villager's Ring"

### QuestStartTest.json (conversation asset)
Five smart-start entry pages scored by require compound terms:

| Page | Require | Score |
|---|---|---|
| `StartHasRing` | `HasRing==true && QuestState_FindRing==None` | 2 |
| `Start` | `QuestState_FindRing==None && HasRing!=true` | 2 |
| `QuestActive` | `QuestState_FindRing==Started && HasRing==false` | 2 |
| `QuestActiveHasRing` | `QuestState_FindRing==Started && HasRing==true` | 2 |
| `QuestDone` | `QuestState_FindRing==Completed` | 1 |

### NGC_Global (UNarrativeGameContext)
- Sky Bridge novel context (steampunk/spy thriller setting)
- Characters imported from manuscript chapters via merge mode

---

## File Placement Reference

| File | Destination |
|---|---|
| `NarrativeGameContext.h` | `NarrativeCore/Public/` |
| `NarrativeGameContext.cpp` | `NarrativeCore/Private/` |
| `NarrativeGameContextEditor.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `NarrativeGameContextWidget.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `NarrativeGameContextFactory.h` | `NarrativeDialogueEditor/Public/` |
| `NarrativeGameContextAssetActions.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `SConversationAIWidget.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `SConversationCrafterWidget.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `NarrativeStateSubsystem.h` | `NarrativeCore/Public/` |
| `NarrativeRegistrySeeder.cpp` | `NarrativeCore/Private/` |
| `ConversationAssetEditor.h/cpp` | `NarrativeDialogueEditor/Public+Private/` |
| `NarativeDialogueEditor.cpp` | `NarrativeDialogueEditor/Private/` (keep only this one) |

---

## Common Error Patterns

| Error | Cause | Fix |
|---|---|---|
| `LNK2005 IMPLEMENT_MODULE already defined` | Both `NarativeDialogueEditor.cpp` AND `NarrativeDialogueEditor.cpp` exist | Delete the misspelled one |
| `C4273 inconsistent dll linkage` | `NARRATIVECORE_API` on structs included across modules | Remove `NARRATIVECORE_API` from structs, keep only on UCLASS |
| `C2001 newline in constant` | Multi-line `TEXT("...")` split with `\n` inside | Use string concatenation or single-line TEXT() |
| `Variable not found in any fact store` | Variable not seeded by NVR or not set via `set` tag | Add to NVR with `bHasDefault=true` |
| `Smart start → AcceptQuest (score 0)` | No page require conditions match current state | Check state values match require expressions exactly |
| Craft tab empty on open | `RefreshFromAsset()` not called after `SpawnCraftTab` | Already fixed — in `SpawnCraftTab` after `SAssignNew` |
| Craft tab empty after Sync JSON | `CrafterWidget->RefreshFromAsset()` missing from `LoadSidecarJson` | Already fixed |
