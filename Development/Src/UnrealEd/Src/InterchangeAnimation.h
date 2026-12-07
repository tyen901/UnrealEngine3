#pragma once

inline UBOOL ExportAnimationTrackProperty(UAnimSequence& Sequence, UProperty* Property, FOutputDevice& Out,
	INT Indent, DWORD Flags)
{
	static const FName OffsetsName(TEXT("CompressedTrackOffsets"));
	static const FName TracksName(TEXT("RawAnimData"));
	if (Property->GetFName() == OffsetsName)
		return TRUE;
	if (Property->GetFName() != TracksName)
		return FALSE;

	TArray<FRawAnimSequenceTrack> Decoded;
	const TArray<FRawAnimSequenceTrack>* Tracks = &Sequence.RawAnimData;
	if (!Tracks->Num())
	{
		if (!Sequence.DecodeCompressedRawTracks(Decoded))
		{
			warnf(NAME_Error, TEXT("Could not decode the animation tracks in %s"), *Sequence.GetPathName());
			return TRUE;
		}
		Tracks = &Decoded;
	}
	// Indexed assignments keep long animations from becoming one multi-megabyte property line.
	const TCHAR* Pad = appSpc(Indent);
	Out.Logf(TEXT("%sRawAnimData=()\r\n"), Pad);
	const UProperty* Inner = CastChecked<UArrayProperty>(Property)->Inner;
	for (INT Track = 0; Track < Tracks->Num(); ++Track)
	{
		FString Value;
		Inner->ExportTextItem(Value, (const BYTE*)&(*Tracks)(Track), NULL, &Sequence, Flags | PPF_Delimited);
		Out.Logf(TEXT("%sRawAnimData(%i)=%s\r\n"), Pad, Track, *Value);
	}
	return TRUE;
}
