# NGC_Resonance vs. the novel — why the import is thin, and what I changed

**Novel:** `Resonance_MASTER_v8.md` — 541,569 characters, 105,179 words, 37 chapters.
**Asset:** `Content/TestLevel/NGC_Resonance.uasset`, read by extracting its string table.

---

## The headline: it read 7% of the book

```
NB_ChunkCharLimit  = 4000      // characters sent per AI call
NB_MaxImportChunks = 10        // hard stop
```

`SplitTextIntoChunks` walks from offset 0 and stops at 10 chunks. So the importer read characters **0 – 40,000** and discarded the other 501,569.

That is **7.4% of the novel** — roughly the Prologue, *The Howe*, and part of *The Bone Flute*. Everything past chapter three was never sent to the model.

"Imported 10/10 chunks" was true and also completely misleading: 10/10 was the *cap*, not the book. There was a `UE_LOG` warning about truncation, but the user-facing message said `Import complete! 10 chunks processed.`

### What that cost you

| Character | Mentions | First appears | In NGC? |
|---|---:|---:|---|
| Corlan | 497 | 0.5% | yes |
| Solenne | 381 | 1.5% | yes |
| **Tarin** | **267** | **32.9%** | **no** |
| **Halis** | **176** | **36.2%** | **no** |
| **Mireh** | **145** | **28.3%** | **no** |
| Pell | 140 | 0.5% | yes |
| Brynn | 131 | 1.3% | yes |
| **Vael** | **115** | **33.2%** | **no** |
| Bole | 71 | 0.6% | yes |
| **Edrin** | **57** | **34.2%** | **no** |
| **Aenor** | **47** | **30.1%** | **no** |
| Tadhg | 41 | 0.5% | yes |
| **Cara** | **27** | **13.0%** | **no** |
| **Marrick** | **21** | **61.4%** | **no** |
| **Tem** | **14** | **5.2%** | **no** |
| **Daro** | **10** | **60.9%** | **no** |

Every single missing name first appears after the 40,000-character wall. Tarin alone has 267 mentions — more than Pell, Brynn, Tadhg and Bole combined — and the story bible has never heard of him.

Meanwhile the asset **does** contain entries for the fishwife, the smith, a river worker, and "Villager, audience for Bole's stories" — one-line background figures from the opening scene, promoted to characters because they were the only thing in view.

This is also why the Hush appears only as a vague glossary entry and an unnamed "Archivist for The Hush". The importer saw the Hush *mentioned* in the early chapters but never reached the chapters set there.

**Fixed:** chunk size 4,000 → 24,000, cap 10 → 200. That covers ~4.8M characters — your novel now takes 23 passes instead of 10 truncated ones. Bigger chunks also mean whole scenes arrive intact, so the model can see a relationship rather than infer it from a fragment.

**Also fixed:** a confirmation dialog before the import runs, showing exactly how many characters will be read, what percentage that is, and the estimated wall-clock. If anything would still be truncated it says so in plain language instead of burying it in the log.

---

## Second problem: fields are concatenated, not merged

This is Corlan's `Role`, verbatim from the asset:

> Villager, participant in Hawthorn Day ritual Narrator/Protagonist Young man, son of Tadhg, musician (drummer) Observer, protagonist (implied) Villager, main perspective character in this chunk Protagonist of this scene, participant in the village gathering. Protagonist / Primary POV Character Protagonist, errand-runner Protagonist/Observer

Nine restatements of "he's the protagonist", run together with no punctuation. His `Personality` is worse — ten sentences. `Relationships` contains **three contradictory fathers**: "Son of Tadhg", "Son of Aodhán (implied by context)", and "Son of Cord".

The cause is in `NarrativeContextMerger.cpp`:

```cpp
Target += TEXT(" ") + CleanIncoming;   // unless the whole string appears verbatim
```

The dedup test only skipped an incoming value if it appeared *word-for-word* in what was already there. With free-form model output that essentially never fires, so every field grew by one sentence per chunk. At 10 chunks that's ugly. At the 23 chunks your novel now needs, it would have been unusable — and this text goes into **every AI generation prompt** via `ToPromptSummary()`, so it burns budget and drowns the signal.

**Fixed:** merging is now statement-by-statement. Each incoming sentence is kept only if it isn't already implied by what's recorded (exact phrase containment plus a 60% token-overlap test), statements are separated with `; ` so the field reads as a list, and each field is capped at 600 characters.

---

## Third problem: the prompt leaks its own framing

The asset literally contains the phrase **"main perspective character in this chunk"**. The model was told it was processing "a text chunk", so it wrote about the chunk. Similarly, `Setting` contains *"The narrative takes place in the evening during a communal gathering"* — a scene detail, permanently recorded as a property of the world.

`Setting` is currently ten concatenated descriptions of Wenmere and The Howe, each saying almost the same thing. `KeyLore` is ~4,000 characters of the same.

**Fixed:** the extraction prompt now says it's building a permanent story bible from one excerpt of a longer work, and adds hard rules — never refer to the excerpt; `role` is a noun phrase of at most 8 words; `personality` at most 2 sentences; **return an empty string when an excerpt reveals nothing new**, because padding degrades the merge; don't invent entries for unnamed background figures; don't guess at parentage.

That last rule is aimed straight at the three-fathers problem. An empty field is recoverable. A confidently wrong one is not.

---

## Fourth: duplicate entities

The glossary has both **"The Howe"** and **"Howe, The"** as separate entries, each with its own accumulated description. Same pattern for **The Hush**, which exists as *both* a Faction and a Glossary entry.

`IsSimilar` normalizes to `"the howe"` vs `"howe the"` — not equal, and not a phrase match, so they never merged.

**Fixed:** entity matching now also compares with leading and trailing articles stripped, so `The Howe` and `Howe, The` collapse. I deliberately kept this to exact-match-after-stripping; phrase matching on stripped forms would start merging genuinely distinct entities.

---

## Two things I did *not* change, because they're yours to set

**`GameTitle` is `"NGC_Global2"`.** That's an asset name, not a title. It looks like `NGC_Resonance` was duplicated from `NGC_Global2`, and the merge rule for title is "only fill if empty" — so the stale value was never replaced. Set it to `Resonance` on the Overview tab. (Worth deciding: should an import into a context that already has a title offer to overwrite it? I'd say yes, with a prompt.)

**`WorldTone` is `Romantic`.** The merge rule is "keep the first non-Neutral tone detected", and chunk 1 was the céilidh where Corlan is quietly fixated on Solenne — so Romantic won and locked. For a book whose epigraph is *"the dark between them is not empty, and it is not silent"*, `Mystery` is closer.

I'd argue tone shouldn't be inferred per-chunk at all — it's a whole-book property and the first 4,000 words are the worst possible sample. Set it manually on the Overview tab. Tell me if you'd rather I make the importer decide it once from the skeleton instead.

---

## To answer your actual question: skeleton values vs. code

**It was code, overwhelmingly.** No skeleton you could have written would have made the importer read past character 40,000.

That said, the skeleton is now genuinely worth investing in, because the prompt tells the model to prefer skeleton names and never create a second entry for a name it can already see. Seeding it with your real cast — Corlan, Solenne, Tarin, Mireh, Halis, Vael, Aenor, Edrin, Brynn, Pell, Tadhg, Bole, Nim, Cara, Marrick, Tem, Daro — plus The Hush, The Loom, The Howe, Wenmere and the bone-people, gives every pass the same anchors and should sharply cut the duplicate-and-drift problem.

---

## Suggested next run

1. Rebuild.
2. Set `GameTitle` to `Resonance` and `WorldTone` to `Mystery` on the Overview tab first — the merge won't overwrite a title you've set.
3. Re-import `Resonance_MASTER_v8.md` into a **fresh** context asset rather than the existing one. The current NGC_Resonance has 10 chunks of concatenated text baked in; the new merge logic prevents further growth but won't retroactively clean what's there.
4. Expect ~23 passes and about 5 minutes.
5. Send me the new asset and I'll diff it against the novel again.

One caveat worth naming: 23 passes against the shared free-tier worker is 23 requests against a quota shared with every other user of that key. Once the trial-token work lands this becomes your own budget rather than a shared one.
