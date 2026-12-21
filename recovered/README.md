# Recovered NarrativeBridge material (archived 21 December 2026)

The local plugin source was lost when its drive was wiped. This branch archives every
recovered piece exactly as it was found, before any rebuilding. Nothing here has been
merged, reconciled or compiled together. Treat it as source material, not a working plugin.

## Folders

| Folder | What it is | Era |
|---|---|---|
| `july-2026-handover/` | 44 plugin source files, the audit report, the Phase 1 patch and files, the Orchestrator tests and the packaging script | Late July 2026 |
| `april-2026-bundle/` | A reassembled plugin tree (94 source files), test conversations, project context and analysis notes | April 2026, on a December 2025 base |
| `october-2026-eoe-sessions/` | `NarrativeActions` and `NarrativeInspectCamera` source, plus the change record for the Embers of Elekra sessions | October 2026 |
| `api-reference/` | The plugin's reflected API and full file list, recovered from the EoE project's build caches | Build of about 27 October 2026, API as of 20 November 2026 |
| `notes/` | Pre-launch smoke test notes, the file-id manifest and the folder helper script | |

Where the same file exists in more than one folder, the newer era is the later version.

## Changes made for this archive

- The shared worker key was replaced with `NB_SHARED_KEY_REDACTED` everywhere it appeared,
  because this repository is public. The key should be rotated.
- `NarrativeBridge_Phase1_files.zip` was unpacked into
  `july-2026-handover/_Reports/phase1-files/` so its contents could be redacted.
- Nothing else was altered.
