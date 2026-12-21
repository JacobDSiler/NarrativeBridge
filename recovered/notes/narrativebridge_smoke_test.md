# NarrativeBridge – Pre-FAB Launch Smoke Test

## Context
This is a pre-FAB-launch smoke test of the NarrativeBridge UE5 plugin. Below are bugs and observations recorded during testing, formatted for a Claude Code session.

---

## Recording 1 – Bark Asset & Conversation Asset Editor

### Bark Asset – Issues

**BUG: Sound dropdown selection does not persist**
In the Bark asset editor, the Sound field shows a dropdown of available sounds. Selecting a sound appears to work visually while browsing, but the selection does not commit/save — after picking an option, the dropdown reverts and shows nothing set.

**BUG: Caption preview shows "0 = unknown glyph"**
The caption preview renders `0 = unknown glyph` (inside parentheses). The character/glyph for the caption is not resolving — needs to display the actual caption text or character name instead.

### Bark Asset – Working
- Text box: editable and saves correctly
- Background field: works
- Priority: works (manual set and slider)
- Weight: works
- Cooldown: works
- Max plays: works
- Condition box (Craft tab): works
- Entry list: add, reorder (up/down), delete all work
- AI Generate tab: character name, game context, situation, tone, slider, extra notes, Generate button — all work
- Project Settings button: opens settings (note: does not auto-navigate to NarrativeBridge settings — confirm if intentional)
- Character match detection: works (shows "match: [character name]" when found in context)
- Preview: works, state selection works, test play works
- Sync JSON: works

---

### Conversation Asset – Issues

**BUG: "And/Or" condition buttons do not add a second condition**
In the Craft tab dialogue line conditions, pressing "And" or "Or" after an existing condition does not append a new condition row. The UI refreshes but no new condition is added.

**BUG: X button unresponsive on empty condition value**
Trying to delete a condition entry with an empty value — the X button does not respond.

**BUG: Dropdowns in Craft tab do not allow selection (multiple)**
Several dropdowns open and show options but clicking an option does not commit the selection. Confirmed affected dropdowns:
- Condition operator/value dropdown in dialogue lines
- "Go To" node dropdown (picks first option automatically but cannot manually select any other)
- Any other dropdowns in the Craft tab should be audited — test all for pick-and-commit behaviour

**BUG: No speaker auto-suggest when adding a dialogue line**
When clicking "Add Line" and typing a speaker name, there is no dropdown or auto-suggest showing existing speakers. This risks typos creating duplicate speaker entries. Request: add auto-suggest from the conversation's declared speaker list.

### Conversation Asset – Working
- Speaker boxes: set correctly
- Dialogue lines: text input works
- Add Line button: works
- Multi-line choices (player dialogue options): works, text input works
- Set Variable: works (note: can be spammed — may want to debounce or disable while processing)
- Delete buttons on condition rows: work
- Conversation Graph tab: node move buttons, tags dropdown, speaker dropdown (picks correctly from list), dialogue text input, page navigation — all work
- Preview in graph tab: works
- Sync JSON: works
- Import chapter / full manuscript: works, displays in visual

---

## Recording 2 – Quest Asset Editor

### Quest Asset – Issues

**OBSERVATION: No auto-suggest on Quest Giver field**
The Quest Giver field is a plain text input with no auto-suggest. Consistent with the speaker issue above — would benefit from auto-suggest to prevent typos linking to wrong actors.

**BUG / QUESTION: Objective "But Conditions" and "On Complete Actions" — can only add one**
When editing a quest objective's "But Conditions" or "On Complete Actions", it appears only one entry can be added. Confirm whether this is intentional or a bug.

**BUG / QUESTION: Cannot remove a condition/action once added to objective**
After adding a condition or action to an objective, there is no visible way to remove it. Needs a delete/X button or confirm if removal is intentional to require manual JSON editing.

### Quest Asset – Working
- Quest ID: editable
- Display Name: editable
- Description: editable
- AI Generate tab: works fully
- Craft tab (objective list): add, reorder (move up/down), delete objectives — all work
- Objective fields: ID, display name, description, set-as-optional — all work
- Quest state setter: works
- Evaluate objectives: works, can step through full quest flow
- Sync JSON: works
- Sync Web: works

---

## Action Items for Claude Code

1. Fix sound dropdown commit in Bark asset editor — selection must persist after choosing.
2. Fix caption glyph resolution — replace `0 = unknown glyph` with correct character/caption display.
3. Fix And/Or buttons in conversation Craft tab — must append a new condition row.
4. Fix X button on empty condition entries.
5. Audit and fix all Craft tab dropdowns for pick-and-commit (condition dropdowns, Go To dropdown).
6. Add speaker auto-suggest to "Add Line" in conversation editor (suggest from declared speakers list).
7. Investigate and fix quest objective condition/action limit and removal.
8. Decide and document whether "Project Settings" button should auto-navigate to NarrativeBridge settings.
