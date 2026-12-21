// Copyright Jacob Siler. All rights reserved.

#pragma once
#include "CoreMinimal.h"

/**
 * Shared utility for JSON sidecar files across all Narrative Bridge asset editors.
 *
 * Each .uasset gets a companion .json file at the same path.
 * On save: asset → JSON (auto-export).
 * On sync: JSON → asset (manual import via toolbar button).
 *
 * Uses UE's FJsonObjectConverter for reflection-based serialization,
 * so all UPROPERTY fields are automatically included.
 */
namespace NarrativeSidecarUtils
{
	/** Get the .json path for a given UObject asset (swaps .uasset → .json). */
	FString GetSidecarPath(const UObject* Asset);

	/** Export asset to JSON sidecar. Call after saving the .uasset. */
	bool SaveSidecar(UObject* Asset);

	/**
	 * Import JSON sidecar back into the asset. Returns true on success.
	 *
	 * All-or-nothing: the JSON is applied to a throwaway copy first and only committed
	 * to the real asset once it has fully deserialised. A malformed or truncated sidecar
	 * therefore leaves the asset untouched instead of half-overwriting it.
	 *
	 * Does NOT prompt or open a transaction -- use ConfirmAndLoadSidecar() for anything
	 * driven by a user-facing button.
	 */
	bool LoadSidecar(UObject* Asset);

	/**
	 * User-facing sidecar import: asks for confirmation, wraps the load in an undo
	 * transaction, calls Modify() so Ctrl+Z works, marks the package dirty on success,
	 * and reports failures to the user rather than only to the log.
	 *
	 * This overwrites unsaved in-memory edits with whatever is on disk, which is
	 * destructive and was previously silent and un-undoable -- hence the prompt.
	 *
	 * @param Asset      The asset to load into.
	 * @param AssetLabel Human-readable name used in the prompt, e.g. "quest".
	 * @return true if the asset was modified.
	 */
	bool ConfirmAndLoadSidecar(UObject* Asset, const FText& AssetLabel);
}
