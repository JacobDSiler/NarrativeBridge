# Narrative Bridge — Quick Start

Dialogue, barks and quests for Unreal Engine, with a visual authoring workflow, a
JSON round-trip for version control, and optional AI assistance.

This guide takes about twenty minutes and gets you from install to a playable
conversation. Everything here works in both 3D and Paper2D projects.

---

## Before you start

**Engine version.** This build targets **Unreal Engine 5.2**. Check the store
listing for the version you downloaded — the plugin declares its engine version
in `NarrativeBridge.uplugin`, and Unreal will warn you if it does not match.

**Nothing is required to get going.** AI generation and text-to-speech are
optional and need API keys; the authoring tools, runtime, importers and
localization workflow all work without any account or key. Skip Steps 6 and 7
entirely if you just want a dialogue system.

---

## What talks to the internet, and when

Read this before using the AI features. Narrative Bridge is honest about it, and
you should know exactly what leaves your machine.

| Feature | Sends data out? | Where to |
|---|---|---|
| Conversation, bark & quest authoring | **No** | — |
| Importers (Yarn, Ink, CSV, JSON) | **No** | — |
| Runtime dialogue, barks, quests, saves | **No** | — |
| Localization key assignment & CSV export | **No** | — |
| **AI generation** (dialogue, quests, barks, context import) | **Yes** | See below |
| **AI translate** | **Yes** | See below |
| **Text-to-speech** | **Yes** | Google Cloud, OpenAI, or ElevenLabs — whichever you configure |

**AI features transmit your prompt off your machine.** That prompt includes your
Game Context — game title, setting, characters, lore — and, if you use the
manuscript import, **the text of the manuscript you import**.

Two routes, and the difference matters:

- **Bring your own key (recommended).** Requests go directly from your editor to
  Google or OpenAI using your own API key. Nobody else sees them.
- **Built-in trial endpoint.** Requests pass through a server operated by the
  plugin author before reaching the AI provider. It is rate limited and shared
  between all users. Convenient for evaluating the feature; **not appropriate for
  confidential or unreleased material.**

If you work under an NDA, or your manuscript is unpublished, use your own key.
Setup takes about two minutes — see Step 6.

**No telemetry.** The plugin does not phone home, collect analytics, or contact
any server unless you explicitly use one of the features listed above.

---

## Install

1. Copy the `NarrativeBridge` folder into your project's `Plugins/` directory.
   Create `Plugins/` if it does not exist.
2. Open the project. If prompted to rebuild modules, accept.
3. Go to **Edit → Plugins**, search for "Narrative Bridge", and confirm it is
   enabled. Restart if asked.

You will now see a **Narrative Bridge** category in the Content Browser's
right-click **Create** menu.

> **Fastest possible test:** drag a **Narrative Bridge Quick Start** actor from
> the Place Actors panel into your level and press Play. It runs a built-in
> three-page conversation with no setup at all. Use it to confirm the plugin
> works before building anything of your own.

---

## Step 1 — Create a Game Context

The Game Context is your story bible. It is what the AI reads to write dialogue
that sounds like *your* world rather than generic fantasy. If you never use the
AI features you can skip this step.

1. Right-click in the Content Browser → **Narrative Bridge → Game Context**.
2. Name it `GC_MyGame` and double-click to open.
3. On the **Overview** tab, fill in:
   - **Game Title** and **Genre**
   - **World Tone** — steers the voice of generated dialogue
   - **Setting** — write from *inside* the world, not about it. "Brass gantries
     strung between airship towers, forever slick with condenser rain" beats
     "a steampunk city". Sensory and specific produces better generation.
   - **Key Lore** — what everyone in this world already knows
   - **Use as the global game context** — tick this if it is your only one. The AI
     panels pick the global context automatically.
4. Use the **Characters**, **Locations**, **Events**, **Scenes**, **Factions** and
   **Glossary** tabs to add detail. None are required to start.
5. Save.

**Importing from a manuscript.** The Overview toolbar has an import button that
reads a text or PDF manuscript and populates the context automatically. It shows
you exactly how much of the document it will read and roughly how long it will
take before starting. Long novels are processed in passes with a pause between
each, so a full-length book takes a few minutes.

---

## Step 2 — Set up speakers

The Variable Registry holds your speakers, their voices, their portraits, and the
variables your dialogue conditions read.

1. Right-click → **Narrative Bridge → Variable Registry**. Name it `NVR_Main`.
2. Open it and go to the **Speakers** tab.
3. **+ Add Speaker** for each character, then set:
   - **Name** — must match exactly what your dialogue lines use as the speaker
   - **Portrait** — the image shown in the dialogue box for this character.
     Optional; speakers without one simply render without a portrait.
   - **Faces** — named expression variants (`Angry`, `Happy`, `Hurt`…). A dialogue
     line can select one per line. An expression a speaker does not have falls
     back to their default portrait, so it is always safe to set.
   - **TTS Provider** / **Voice ID** / **Language Code** — only needed for audio
     generation
4. Save.

---

## Step 3 — Write a conversation

1. Right-click → **Narrative Bridge → Conversation**. Name it `Conv_FirstMeeting`.
2. Double-click to open. You get five tabs:

| Tab | What it is for |
|---|---|
| **Craft** | Where you write. Pages, lines, choices, conditions and actions. |
| **Graph** | A visual map of the conversation. Read-only overview — authoring happens in Craft. |
| **Preview** | Step through the conversation with simulated variable state. |
| **State** | Set variable values to test different branches. |
| **AI** | Optional generation. |

3. On the **Craft** tab, click **+ Add Page**. A page is one screen of dialogue.
4. Add lines to the page. Each line has:
   - **Speaker** — matching a name from your registry
   - **Text** — what they say
   - **Face** — optional expression portrait for this line
   - **Sound** — optional voice audio
   - **Loc Key** — optional localization key
5. Add **Choices** to branch. Each choice has a **Go To** target page.
6. **Ctrl+S** saves the asset and writes a JSON sidecar alongside it.

### Conditions and actions

Gate content on game state using the condition builder on pages and choices:

```
HasRing==true
QuestState_FindRing==Started && HasRing==false
tag:Narrative.PlayerMet.Villager
```

Actions run when a choice is taken: set a variable, fire an event, start or
complete a quest.

### Validate

The **Validate** toolbar button checks the whole conversation for `goto` targets
that do not resolve, variables not declared in any registry, and empty pages. Run
it before you ship — it catches the mistakes that only show up at runtime.

---

## Step 4 — Play it

1. Select an actor in your level — an NPC, a trigger volume, or your player
   controller.
2. **Add Component → Dialogue Runner**.
3. Set its **Conversation** property to your asset.
4. Call `StartConversation()` from Blueprint when the player interacts.

The built-in dialogue box handles display, choices, and player input. It supports
mouse, keyboard and gamepad out of the box.

### Styling the dialogue box

1. Right-click → **Miscellaneous → Data Asset → Dialogue Style**.
2. Set it under **Project Settings → Plugins → Narrative Bridge → Dialogue Style**,
   or per-runner via **Dialogue Style Override**.

You get a nine-slice frame, name plate, portrait placement and size, fonts and
colours, choice styling, and an optional typewriter reveal with a configurable
speed. Typewriter is off by default; when on, pressing advance mid-reveal
completes the line rather than skipping it.

### Paper2D and 2D projects

Everything above works unchanged. Two settings are worth knowing:

- **Project Settings → Plugins → Narrative Bridge → Projection Mode** — leave on
  *Auto-detect*. It reads your camera and adapts world-space bark bubbles for
  orthographic projection. Force it only if you swap view targets at runtime in a
  way auto-detect cannot see.
- **Show Mouse Cursor During Dialogue** — turn this **off** for a keyboard or
  gamepad-driven game. The dialogue box takes focus and handles input itself.

Bark bubble defaults (`Height Offset`, `Bubble Width`) assume a roughly
human-sized 3D character. Pixel-art actors are much smaller, so scale those down.

---

## Step 5 — Barks

Barks are ambient lines: greetings, idle chatter, reactions.

1. Right-click → **Narrative Bridge → Bark Set**. Add entries with text and
   optional audio, priority, weight, cooldown and max plays.
2. On your NPC, **Add Component → Bark**, and set its Bark Set.
3. Optionally add a **Bark Bubble** component for an in-world speech bubble.
4. Call `PlayBark()` from Blueprint, or let it fire from gameplay events.

---

## Step 6 — AI generation (optional)

### Getting a key

**Google Gemini** — free tier available.
1. Go to [aistudio.google.com/apikey](https://aistudio.google.com/apikey)
2. Sign in and create an API key.
3. Copy it.

**OpenAI** — paid.
1. Go to [platform.openai.com/api-keys](https://platform.openai.com/api-keys)
2. Create a key and copy it.

### Entering it

1. **Edit → Editor Preferences → Plugins → Narrative Bridge Keys**
2. Paste into **AI Direct Key**.
3. **Edit → Project Settings → Plugins → Narrative Bridge** → set **AI Provider**
   to Gemini or OpenAI.

> Keys entered here are stored **per user on your machine only**. They are not
> committed to source control and never end up in a packaged build. If you have
> upgraded from an older version that stored keys in `DefaultGame.ini`, they are
> migrated automatically on first launch — and if that file was ever pushed to a
> public repository, rotate the key.

### Using it

Open a conversation, go to the **AI** tab, describe the situation, and generate.
The result appears in an editable box so you can fix it before applying. Nothing
is written to your asset until you click **Apply**.

Your Game Context is prepended to every prompt automatically, which is what makes
generated dialogue sound like your world.

---

## Step 7 — Text-to-speech (optional)

1. **Edit → Editor Preferences → Plugins → Narrative Bridge TTS** — enter keys for
   whichever provider you use.
2. Set each speaker's provider and voice in the Variable Registry.
3. Open a conversation and click **Generate Audio**. Lines that already have audio
   are skipped; delete the sound asset to regenerate.

**Pronunciation.** Fantasy names get mangled by TTS engines. Add them to your Game
Context's **Glossary** tab with a phonetic respelling (`elleckrah` for `Elekra`),
or IPA for Google. The substitution happens only in the audio — your dialogue text
is untouched.

> Generated audio is subject to each provider's commercial-use terms. Check them
> before shipping a commercial game with synthesised voices.

---

## Importing existing content

Drag any of these into the Content Browser:

- **Yarn Spinner** (`.yarn`)
- **Ink** (`.ink`)
- **CSV** — one row per line, with speaker and text columns
- **JSON** — the plugin's own sidecar format

---

## Working with version control

Every conversation, quest, bark set and registry writes a **JSON sidecar** next to
its `.uasset`. The sidecar is pretty-printed and diffable, so code review and
merge work on your dialogue the way they do on source.

- **Ctrl+S** in the asset editor writes both the asset and the sidecar.
- **Sync from JSON** in the toolbar reads the sidecar back. It asks first, and is
  undoable.

> Save through the asset editor, not the Content Browser, when you want the
> sidecar updated — Content Browser saves write the `.uasset` only.

---

## Localization

1. Open your registry → **Localization** tab.
2. **Assign All Keys** — generates a stable key for every line.
3. **Export CSV** — hand to translators.
4. **AI Translate** *(optional)* — machine translation for a first pass.
5. **Import CSV** with the target culture code (`fr`, `de`, `ja`).

---

## Troubleshooting

**The plugin does not appear.** Check **Edit → Plugins**. If Unreal warned that it
was built for a different engine version, the version you downloaded does not
match your engine — get the matching one from your library.

**"Variable not found in any fact store."** The variable is not declared in a
registry. Add it on the **Variables** tab with a default value.

**A conversation starts on the wrong page.** Smart Start picks the page whose
`require` conditions match current state, scoring by specificity. Use the
**State** tab to check what the variables actually are, then the **Preview** tab
to confirm.

**AI generation returns an error.** With no key configured you are using the
shared trial endpoint, which is rate limited across all users. Add your own key
(Step 6) for reliable access.

**No portrait shows.** The speaker name on the line must match the registry entry
exactly, the speaker needs a portrait assigned, and Portrait Placement in your
Dialogue Style must not be Hidden.

---

## Getting help

- Full documentation: [jacobsiler.com/narrativebridge/docs](https://jacobsiler.com/narrativebridge/docs)
- Support: [jacobsiler.com/narrativebridge/support](https://jacobsiler.com/narrativebridge/support)

When reporting a problem, include your engine version, the plugin version from
**Edit → Plugins**, and anything from the Output Log tagged `[NarrativeBridge]`.
