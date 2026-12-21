#include "NarrativeContextMerger.h"

namespace
{
	bool IsTokenCharacter(const TCHAR Char)
	{
		return FChar::IsAlnum(Char);
	}

	FString NormalizeForComparison(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());

		bool bLastWasSpace = true;
		for (const TCHAR Char : In)
		{
			if (IsTokenCharacter(Char))
			{
				Out.AppendChar(FChar::ToLower(Char));
				bLastWasSpace = false;
			}
			else if (!bLastWasSpace)
			{
				Out.AppendChar(TEXT(' '));
				bLastWasSpace = true;
			}
		}

		Out.TrimStartAndEndInline();
		return Out;
	}

	bool ContainsTokenPhrase(const FString& Haystack, const FString& Needle)
	{
		if (Haystack.IsEmpty() || Needle.IsEmpty())
		{
			return false;
		}

		const FString PaddedHaystack = FString::Printf(TEXT(" %s "), *Haystack);
		const FString PaddedNeedle = FString::Printf(TEXT(" %s "), *Needle);
		return PaddedHaystack.Contains(PaddedNeedle);
	}

	int32 CountTokens(const FString& In)
	{
		int32 Count = 0;
		bool bInsideToken = false;

		for (const TCHAR Char : In)
		{
			if (!FChar::IsWhitespace(Char))
			{
				if (!bInsideToken)
				{
					++Count;
					bInsideToken = true;
				}
			}
			else
			{
				bInsideToken = false;
			}
		}

		return Count;
	}

	bool IsSafePhraseMatch(const FString& A, const FString& B)
	{
		const FString& Shorter = A.Len() <= B.Len() ? A : B;
		const FString& Longer = A.Len() <= B.Len() ? B : A;

		// Single-token partials are too risky for hierarchy-like names.
		if (Shorter.Len() < 8 || CountTokens(Shorter) < 2)
		{
			return false;
		}

		return ContainsTokenPhrase(Longer, Shorter);
	}

	void FillIfEmpty(FString& Target, const FString& Incoming)
	{
		if (Target.IsEmpty() && !Incoming.IsEmpty())
		{
			Target = Incoming;
		}
	}

	void MergeNameArray(TArray<FName>& Target, const TArray<FName>& Incoming)
	{
		for (const FName& IncomingName : Incoming)
		{
			if (IncomingName.IsNone())
			{
				continue;
			}

			const FString IncomingKey = NormalizeForComparison(IncomingName.ToString());
			const bool bExists = Target.ContainsByPredicate(
				[&](const FName& ExistingName)
				{
					return NormalizeForComparison(ExistingName.ToString()) == IncomingKey;
				});

			if (!bExists)
			{
				Target.Add(IncomingName);
			}
		}
	}
}

///////////////////////////////////////////////////////////////
FString FNarrativeContextMerger::Normalize(const FString& In)
{
	return NormalizeForComparison(In);
}

namespace
{
	/**
	 * Normalized form with leading and trailing articles removed, so the two
	 * conventions writers use for the same entity collapse together.
	 *
	 * Without this, an import of a novel produced two separate glossary entries for
	 * the same standing stones -- "The Howe" and "Howe, The" -- because the plain
	 * normalized forms ("the howe" vs "howe the") are neither equal nor a phrase
	 * match. Same for "The Hush" / "Hush, The".
	 */
	FString StripArticles(const FString& Normalized)
	{
		static const TCHAR* Articles[] = { TEXT("the"), TEXT("a"), TEXT("an") };

		TArray<FString> Tokens;
		Normalized.ParseIntoArray(Tokens, TEXT(" "), true);

		auto IsArticle = [](const FString& Token)
		{
			for (const TCHAR* Article : Articles)
			{
				if (Token.Equals(Article))
				{
					return true;
				}
			}
			return false;
		};

		while (Tokens.Num() > 1 && IsArticle(Tokens[0]))
		{
			Tokens.RemoveAt(0);
		}
		while (Tokens.Num() > 1 && IsArticle(Tokens.Last()))
		{
			Tokens.Pop();
		}

		return FString::Join(Tokens, TEXT(" "));
	}
}

bool FNarrativeContextMerger::IsSimilar(const FString& A, const FString& B)
{
	const FString NA = Normalize(A);
	const FString NB = Normalize(B);

	if (NA.IsEmpty() || NB.IsEmpty())
	{
		return false;
	}

	if (NA == NB || IsSafePhraseMatch(NA, NB))
	{
		return true;
	}

	// "The Howe" == "Howe, The". Only an exact match after article stripping counts
	// here -- phrase matching on the stripped forms would start merging distinct
	// entities that happen to share a word.
	const FString SA = StripArticles(NA);
	const FString SB = StripArticles(NB);
	return !SA.IsEmpty() && SA == SB;
}

namespace
{
	/** Split prose into sentence-ish units so near-duplicates can be spotted. */
	TArray<FString> SplitIntoStatements(const FString& In)
	{
		TArray<FString> Statements;
		FString Current;

		for (int32 i = 0; i < In.Len(); ++i)
		{
			const TCHAR Char = In[i];
			Current.AppendChar(Char);

			const bool bTerminator = (Char == TEXT('.') || Char == TEXT('!') ||
				Char == TEXT('?') || Char == TEXT(';'));

			// Don't split inside "Mr." style abbreviations or decimals: require the
			// next character to be whitespace or end-of-string.
			const bool bAtBoundary =
				(i + 1 >= In.Len()) || FChar::IsWhitespace(In[i + 1]);

			if (bTerminator && bAtBoundary)
			{
				const FString Trimmed = Current.TrimStartAndEnd();
				if (!Trimmed.IsEmpty())
				{
					Statements.Add(Trimmed);
				}
				Current.Empty();
			}
		}

		const FString Tail = Current.TrimStartAndEnd();
		if (!Tail.IsEmpty())
		{
			Statements.Add(Tail);
		}

		return Statements;
	}

	/**
	 * Rough overlap score between two normalized statements, 0..1.
	 * Used to reject restatements of something already recorded.
	 */
	float TokenOverlap(const FString& A, const FString& B)
	{
		TArray<FString> TokensA;
		TArray<FString> TokensB;
		A.ParseIntoArray(TokensA, TEXT(" "), true);
		B.ParseIntoArray(TokensB, TEXT(" "), true);

		if (TokensA.Num() == 0 || TokensB.Num() == 0)
		{
			return 0.0f;
		}

		const TArray<FString>& Shorter = TokensA.Num() <= TokensB.Num() ? TokensA : TokensB;
		const TArray<FString>& Longer  = TokensA.Num() <= TokensB.Num() ? TokensB : TokensA;

		TSet<FString> LongerSet(Longer);
		int32 Shared = 0;
		for (const FString& Token : Shorter)
		{
			if (Token.Len() > 3 && LongerSet.Contains(Token))
			{
				++Shared;
			}
		}

		return (float)Shared / (float)Shorter.Num();
	}
}

void FNarrativeContextMerger::AppendIfMissing(FString& Target, const FString& Incoming)
{
	const FString CleanIncoming = Incoming.TrimStartAndEnd();
	if (CleanIncoming.IsEmpty())
	{
		return;
	}

	if (Target.IsEmpty())
	{
		Target = CleanIncoming;
		return;
	}

	// ------------------------------------------------------------------
	// Merge statement-by-statement rather than blindly concatenating.
	//
	// The previous version appended the whole incoming string unless it appeared
	// verbatim in the target. With free-form model output that check almost never
	// fired, so every field grew by one sentence per chunk. On a real novel a
	// character's Role became a run-on like:
	//
	//   "Villager, participant in Hawthorn Day ritual Narrator/Protagonist Young man,
	//    son of Tadhg, musician (drummer) Observer, protagonist (implied) Villager,
	//    main perspective character in this chunk Protagonist of this scene..."
	//
	// That is unreadable in the editor and actively harmful in the AI prompt, where
	// it burns budget and dilutes the signal. Now each incoming statement is kept
	// only if it says something the field does not already say, statements are
	// separated properly, and the field is bounded.
	// ------------------------------------------------------------------

	// Guard against unbounded growth: past this the field is noise, not context.
	constexpr int32 MaxFieldChars = 600;
	constexpr float DuplicateThreshold = 0.6f;

	TArray<FString> Existing = SplitIntoStatements(Target);
	TArray<FString> ExistingNormalized;
	ExistingNormalized.Reserve(Existing.Num());
	for (const FString& Statement : Existing)
	{
		ExistingNormalized.Add(Normalize(Statement));
	}

	bool bChanged = false;

	for (const FString& IncomingStatement : SplitIntoStatements(CleanIncoming))
	{
		if (Target.Len() >= MaxFieldChars)
		{
			break;
		}

		const FString IncomingNormalized = Normalize(IncomingStatement);
		if (IncomingNormalized.IsEmpty())
		{
			continue;
		}

		bool bRedundant = false;
		for (const FString& Known : ExistingNormalized)
		{
			if (ContainsTokenPhrase(Known, IncomingNormalized) ||
				ContainsTokenPhrase(IncomingNormalized, Known) ||
				TokenOverlap(Known, IncomingNormalized) >= DuplicateThreshold)
			{
				bRedundant = true;
				break;
			}
		}

		if (bRedundant)
		{
			continue;
		}

		// Separate with "; " so the field reads as a list of observations rather
		// than one collapsed sentence.
		if (!Target.IsEmpty() && !Target.EndsWith(TEXT(" ")))
		{
			const TCHAR Last = Target[Target.Len() - 1];
			if (Last == TEXT('.') || Last == TEXT('!') || Last == TEXT('?') || Last == TEXT(';'))
			{
				Target += TEXT(" ");
			}
			else
			{
				Target += TEXT("; ");
			}
		}

		Target += IncomingStatement;
		ExistingNormalized.Add(IncomingNormalized);
		bChanged = true;
	}

	if (bChanged && Target.Len() > MaxFieldChars)
	{
		Target = Target.Left(MaxFieldChars).TrimEnd() + TEXT("...");
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::Merge(
	UNarrativeGameContext* Base,
	const UNarrativeGameContext* Incoming)
{
	if (!Base || !Incoming || Base == Incoming)
	{
		return;
	}

	FillIfEmpty(Base->GameTitle, Incoming->GameTitle);
	FillIfEmpty(Base->Genre, Incoming->Genre);
	AppendIfMissing(Base->Setting, Incoming->Setting);
	AppendIfMissing(Base->KeyLore, Incoming->KeyLore);

	// Keep first non-Neutral tone detected
	if (Base->WorldTone == ENB_WorldTone::Neutral && Incoming->WorldTone != ENB_WorldTone::Neutral)
	{
		Base->WorldTone = Incoming->WorldTone;
	}

	MergeCharacters(Base->Characters, Incoming->Characters);
	MergeFactions(Base->Factions, Incoming->Factions);
	MergeGlossary(Base->Glossary, Incoming->Glossary);
	MergeLocations(Base->Locations, Incoming->Locations);
	MergeEvents(Base->Events, Incoming->Events);
	MergeScenes(Base->Scenes, Incoming->Scenes);
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeCharacters(
	TArray<FNB_CharacterEntry>& Base,
	const TArray<FNB_CharacterEntry>& Incoming)
{
	for (const FNB_CharacterEntry& Inc : Incoming)
	{
		if (Inc.Name.IsNone())
		{
			continue;
		}

		FNB_CharacterEntry* Found = Base.FindByPredicate(
			[&](const FNB_CharacterEntry& E)
			{
				return IsSimilar(E.Name.ToString(), Inc.Name.ToString());
			});

		if (Found)
		{
			AppendIfMissing(Found->Role, Inc.Role);
			AppendIfMissing(Found->Personality, Inc.Personality);
			AppendIfMissing(Found->SpeakingStyle, Inc.SpeakingStyle);
			AppendIfMissing(Found->Relationships, Inc.Relationships);
			FillIfEmpty(Found->Pronunciation, Inc.Pronunciation);
			FillIfEmpty(Found->IPAPronunciation, Inc.IPAPronunciation);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeFactions(
	TArray<FNB_FactionEntry>& Base,
	const TArray<FNB_FactionEntry>& Incoming)
{
	for (const FNB_FactionEntry& Inc : Incoming)
	{
		if (Inc.Name.IsNone())
		{
			continue;
		}

		FNB_FactionEntry* Found = Base.FindByPredicate(
			[&](const FNB_FactionEntry& E)
			{
				return IsSimilar(E.Name.ToString(), Inc.Name.ToString());
			});

		if (Found)
		{
			AppendIfMissing(Found->Description, Inc.Description);
			AppendIfMissing(Found->Alignment, Inc.Alignment);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeGlossary(
	TArray<FNB_GlossaryEntry>& Base,
	const TArray<FNB_GlossaryEntry>& Incoming)
{
	for (const FNB_GlossaryEntry& Inc : Incoming)
	{
		if (Inc.Term.IsEmpty())
		{
			continue;
		}

		FNB_GlossaryEntry* Found = Base.FindByPredicate(
			[&](const FNB_GlossaryEntry& E)
			{
				return IsSimilar(E.Term, Inc.Term);
			});

		if (Found)
		{
			AppendIfMissing(Found->Definition, Inc.Definition);
			FillIfEmpty(Found->Pronunciation, Inc.Pronunciation);
			FillIfEmpty(Found->IPAPronunciation, Inc.IPAPronunciation);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeLocations(
	TArray<FNB_LocationEntry>& Base,
	const TArray<FNB_LocationEntry>& Incoming)
{
	for (const FNB_LocationEntry& Inc : Incoming)
	{
		if (Inc.Name.IsEmpty())
		{
			continue;
		}

		FNB_LocationEntry* Found = Base.FindByPredicate(
			[&](const FNB_LocationEntry& E)
			{
				return IsSimilar(E.Name, Inc.Name);
			});

		if (Found)
		{
			AppendIfMissing(Found->Description, Inc.Description);
			AppendIfMissing(Found->Mood, Inc.Mood);
			MergeNameArray(Found->ConnectedCharacters, Inc.ConnectedCharacters);
			AppendIfMissing(Found->KeyFeatures, Inc.KeyFeatures);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeEvents(
	TArray<FNB_EventEntry>& Base,
	const TArray<FNB_EventEntry>& Incoming)
{
	for (const FNB_EventEntry& Inc : Incoming)
	{
		if (Inc.Title.IsEmpty())
		{
			continue;
		}

		FNB_EventEntry* Found = Base.FindByPredicate(
			[&](const FNB_EventEntry& E)
			{
				return IsSimilar(E.Title, Inc.Title);
			});

		if (Found)
		{
			AppendIfMissing(Found->Description, Inc.Description);
			MergeNameArray(Found->Participants, Inc.Participants);
			AppendIfMissing(Found->Location, Inc.Location);
			AppendIfMissing(Found->Trigger, Inc.Trigger);
			AppendIfMissing(Found->Consequences, Inc.Consequences);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}

///////////////////////////////////////////////////////////////
void FNarrativeContextMerger::MergeScenes(
	TArray<FNB_SceneEntry>& Base,
	const TArray<FNB_SceneEntry>& Incoming)
{
	for (const FNB_SceneEntry& Inc : Incoming)
	{
		if (Inc.Title.IsEmpty())
		{
			continue;
		}

		FNB_SceneEntry* Found = Base.FindByPredicate(
			[&](const FNB_SceneEntry& E)
			{
				return IsSimilar(E.Title, Inc.Title);
			});

		if (Found)
		{
			AppendIfMissing(Found->Location, Inc.Location);
			MergeNameArray(Found->Participants, Inc.Participants);
			AppendIfMissing(Found->Setup, Inc.Setup);
			AppendIfMissing(Found->Conflict, Inc.Conflict);
			AppendIfMissing(Found->Resolution, Inc.Resolution);
			AppendIfMissing(Found->DialogueHooks, Inc.DialogueHooks);
			AppendIfMissing(Found->Tone, Inc.Tone);
			AppendIfMissing(Found->GameplayHooks, Inc.GameplayHooks);
		}
		else
		{
			Base.Add(Inc);
		}
	}
}
