#pragma once

// Glyph geometry and atlas references are reflected. Only the font's native
// remap and kerning data need custom properties in the editor text format.
inline void ExportInterchangeFont(UFont* Font, FOutputDevice& Out, INT Indent)
{
	if (!Font)
		return;

	const TCHAR* Pad = appSpc(Indent);
	Out.Logf(TEXT("%sCustomProperties FontData Reset\r\n"), Pad);
	for (TMap<WORD,WORD>::TConstIterator It(Font->CharRemap); It; ++It)
		Out.Logf(TEXT("%sCustomProperties FontData Char=%u Index=%u\r\n"), Pad, DWORD(It.Key()), DWORD(It.Value()));
	for (INT I = 0; I < Font->KerningPairs.Num(); ++I)
	{
		const FFontKerningPair& Pair = Font->KerningPairs(I);
		Out.Logf(TEXT("%sCustomProperties FontData Pair=%d Amount=%.9g\r\n"), Pad, Pair.Pair, Pair.Amount);
	}
	for (INT I = 0; I < Font->KerningPairPageStarts.Num(); ++I)
		Out.Logf(TEXT("%sCustomProperties FontData PageStart=%d\r\n"), Pad, Font->KerningPairPageStarts(I));
}

inline UBOOL ImportInterchangeFont(UFont* Font, const TCHAR* Text)
{
	if (!Font)
		return FALSE;
	if (ParseCommand(&Text, TEXT("Reset")))
	{
		Font->CharRemap.Empty();
		Font->KerningPairs.Empty();
		Font->KerningPairPageStarts.Empty();
		return TRUE;
	}

	INT A, B;
	FLOAT Amount;
	if (Parse(Text, TEXT("Char="), A) && Parse(Text, TEXT("Index="), B))
	{
		if (A < 0 || A > 0xffff || B < 0 || B > 0xffff)
			return FALSE;
		Font->CharRemap.Set(WORD(A), WORD(B));
		return TRUE;
	}
	if (Parse(Text, TEXT("Pair="), A) && Parse(Text, TEXT("Amount="), Amount) && appIsFinite(Amount))
	{
		FFontKerningPair Pair = {A, Amount};
		Font->KerningPairs.AddItem(Pair);
		return TRUE;
	}
	if (Parse(Text, TEXT("PageStart="), A))
	{
		Font->KerningPairPageStarts.AddItem(A);
		return TRUE;
	}
	return FALSE;
}

inline void FinishInterchangeFont(UFont* Font)
{
	if (Font)
	{
		Font->CacheCharacterCountAndMaxCharHeight();
		Font->CacheHasKerningPairs();
	}
}
