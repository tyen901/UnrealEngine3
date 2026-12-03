/*=============================================================================
	AmbientSoundSimpleToggleable.h: Native AmbientSoundSimpleToggleable calls
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/ 

protected:

#if !UE3_RETAIL_TD
	/**
	 * Check whether the auto-play setting should be ignored, even if enabled. If a sound has been
	 * explicitly toggled off via Kismet action, autoplay should be ignored from that point on.
	 *
	 * @return TRUE if the auto-play setting should be ignored, FALSE otherwise
	 */
	virtual UBOOL ShouldIgnoreAutoPlay() const;
#endif

