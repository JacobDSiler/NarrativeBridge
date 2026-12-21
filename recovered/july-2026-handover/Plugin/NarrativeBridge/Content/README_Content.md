# Narrative Bridge — plugin content

Fab requires a code plugin to ship a `Content` folder, and the plugin's own demo
assets belong here rather than in the customer's `/Game` tree — an engine-installed
plugin cannot write into a project the customer owns.

Assets placed here are addressed as `/NarrativeBridge/...` at runtime, **not**
`/Game/...`. The registry seeder and speaker library both search `/NarrativeBridge`
alongside `/Game` so anything shipped here is discovered automatically.

## What belongs here

- `SA_BarkDefault` — fallback sound cue used by the bark system when a bark has no
  audio assigned.
- Demo assets for the QuickStart walkthrough: a Game Context, a Variable Registry
  with a couple of speakers, one conversation, one bark set, one quest.
- A default `UDialogueStyle` asset, so a new customer sees a styled dialogue box
  rather than the plain fallback on first run.

## What does not belong here

- Test assets. Those live in the project's `/Game/TestLevel` folder and must not
  ship.
- The example project map. Fab wants that distributed separately as an Example
  Project that *depends on* the plugin rather than containing it.

This file is a placeholder so the folder survives source control and packaging.
Delete it once real content lands here.
