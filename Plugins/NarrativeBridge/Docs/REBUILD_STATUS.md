# Rebuild status

This plugin tree was reassembled in December 2026 after the original source was lost.
Nothing here has been compiled since reassembly. Expect compile errors on the first build.

Where each file came from is recorded in `recovered/` on the `recovery/2026-12-21` branch:
late July 2026 files, the April 2026 bundle, and the October 2026 actions and inspect camera source.

## NarrativeCore (runtime): all 53 files present

Original code, unchanged:
BarkBubbleComponent.cpp, DialogueStyle, NBTestBootStrap, NarrativeBridgeSettings,
NarrativeCinematicsComponent, NarrativeContextMerger.cpp, NarrativeRegistrySeeder, SDialogueMenu,
NarrativeVariableRegistry, NarrativeActions, NarrativeInspectCamera, DialoguePlayerController,
DialogueUIManager, NarrativeReplicator, NarrativeTagEventListenerComponent, NarrativePreviewQuestStore,
NarrativeDebugCommands.

Original code, brought up to the November 2026 API:
- DialogueRunnerComponent: `do` tag, HoldAdvance, ReleaseAdvance, IsHeld (the recorded October patch).
- NarrativeStateSubsystem: SaveState, LoadState, DoesSaveExist, ClearState.
- NarrativeQuestSubsystem: GetTrackedQuestIds, GetQuestStateMap.
- NarrativeTriggerComponent: public Fire, conversation asset rename.
- NarrativeGameContext: pronunciation fields, locations, events, scenes.
- NarrativeEventSubsystem: comments and categories only.

Rewritten from the recovered API (original source lost):
- BarkSet.h, BarkComponent: priorities, max plays, sounds, attenuation, proximity and event triggers.
- QuestAsset.h: display name, quest giver, full objective fields.
- BarkBubbleComponent.h, NarrativeContextMerger.h: declared from their surviving .cpp files.
- NarrativeSaveGame.h.
- NarrativeShotCamera: from the recorded design notes.
- NarrativeLevelTransition, NarrativeDebugHUDComponent: from the API and its comments.

## NarrativeDialogueEditor (editor): 26 of 89 files still missing

Not yet reconciled. The April-era files still refer to `UConversationMock`.
See `recovered/api-reference/NarrativeBridge_FileManifest.md` for the full list.

## Known gaps

- After a `do`-driven choice, the choice menu may stay on screen while the actions run.
- Property defaults in the rewritten classes are estimates where the record gave none.

## 2026-12-22: runtime-only build

`NarrativeBridge.uplugin` lists only `NarrativeCore` for now so the runtime module can be
compiled and verified against EoE (UE 5.2, MSVC 14.36.32532) on its own. Add the
`NarrativeDialogueEditor` module entry back once the editor module is reconciled.
