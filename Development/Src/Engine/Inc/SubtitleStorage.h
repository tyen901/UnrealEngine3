/*=============================================================================
	SubtitleStorage.h: Utility for loading subtitle text
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef _SUBTITLE_STORAGE_H_
#define _SUBTITLE_STORAGE_H_

/**
* Utility class to hold the sub-title keys for the bink movies
*/
class FSubtitleStorage 
{
public:
	FSubtitleStorage();
	~FSubtitleStorage();

	void Load( FString const& Filename );
	void Add( FString const& Filename );

	void ActivateMovie( FString const& MovieName );
	FString LookupSubtitle( UINT Time );

private:

	struct FSubtitleKeyFrame
	{
		FString		Subtitle;
		UINT		StartTime;
		UINT		StopTime;
	};

	struct FSubtitleMovie 
	{
		FString						MovieName;
		UBOOL						RandomSelect;
#if !UE3_RETAIL_TD
		UINT						RandomSelectCycleFrequency;
#endif
		TArray<FSubtitleKeyFrame>	KeyFrames;
	};

#if UE3_RETAIL_TD && _WINDOWS
	static_assert(sizeof(FSubtitleKeyFrame) == 0x14);
	static_assert(sizeof(FSubtitleMovie) == 0x1c);
#endif

	TArray<FSubtitleMovie>	Movies;
	INT                     ActiveMovie;
	INT						ActiveTip;
#if !UE3_RETAIL_TD
	UINT					NextRandomSelectCycleTime;
#endif
#if !UE3_RETAIL_TD
	UINT					LastSubtitleTime;
#endif
};

#if UE3_RETAIL_TD && _WINDOWS
static_assert(sizeof(FSubtitleStorage) == 0x14);
#endif

#endif



