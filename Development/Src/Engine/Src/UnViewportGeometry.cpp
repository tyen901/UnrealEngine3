#include "EnginePrivate.h"

#if UE3_RETAIL_TD
void FViewport::CalculateViewExtents(FLOAT AspectRatio, INT& CurrentX, INT& CurrentY, UINT& CurrentSizeX, UINT& CurrentSizeY)
{
	const FLOAT ViewportWidth = (FLOAT)GetSizeX();
	const FLOAT DesiredAspectRatio = GetDesiredAspectRatio();
	const FLOAT ViewportHeight = (FLOAT)GetSizeY();
	const long double AdjustedAspectRatio = AspectRatio /
		(DesiredAspectRatio / ((long double)ViewportWidth / ViewportHeight));
	const FLOAT CurrentWidth = (FLOAT)CurrentSizeX;
	const FLOAT CurrentHeight = (FLOAT)CurrentSizeY;

	if (AdjustedAspectRatio > (long double)CurrentWidth / CurrentHeight)
	{
		const INT NewHeight = _mm_cvt_ss2si(_mm_set_ss(CurrentWidth / (FLOAT)AdjustedAspectRatio));
		CurrentY = _mm_cvt_ss2si(_mm_set_ss(0.5f * (FLOAT)(CurrentSizeY - NewHeight)));
		CurrentSizeY = NewHeight;
	}
	else
	{
		const INT NewWidth = _mm_cvt_ss2si(_mm_set_ss(CurrentHeight * (FLOAT)AdjustedAspectRatio));
		CurrentX = _mm_cvt_ss2si(_mm_set_ss(0.5f * (FLOAT)(CurrentSizeX - NewWidth)));
		CurrentSizeX = NewWidth;
	}
}
#else
/**
 * Calculates the view inside the viewport when the aspect ratio is locked.
 * Used for creating cinematic bars.
 * @param Aspect [in] ratio to lock to
 * @param CurrentX [in][out] coordinates of aspect locked view
 * @param CurrentY [in][out]
 * @param CurrentSizeX [in][out] size of aspect locked view
 * @param CurrentSizeY [in][out]
 */
void FViewport::CalculateViewExtents( FLOAT AspectRatio, INT& CurrentX, INT& CurrentY, UINT& CurrentSizeX, UINT& CurrentSizeY )
{
	// the viewport's SizeX/SizeY may not always match the GetDesiredAspectRatio(), so adjust the requested AspectRatio to compensate
	FLOAT AdjustedAspectRatio = AspectRatio / (GetDesiredAspectRatio() / ((FLOAT)GetSizeX() / (FLOAT)GetSizeY()));

	// If desired, enforce a particular aspect ratio for the render of the scene. 
	// Results in black bars at top/bottom etc.
	FLOAT AspectRatioDifference = AdjustedAspectRatio - ( ( FLOAT ) CurrentSizeX ) / ( ( FLOAT )CurrentSizeY );

	if( ::Abs( AspectRatioDifference ) > 0.01f )
	{
		// If desired aspect ratio is bigger than current - we need black bars on top and bottom.
		if( AspectRatioDifference > 0.0f )
		{
			// Calculate desired Y size.
			INT NewSizeY = appRound( ( ( FLOAT )CurrentSizeX ) / AdjustedAspectRatio );
			CurrentY = appRound( 0.5f * ( ( FLOAT )( CurrentSizeY - NewSizeY ) ) );
			CurrentSizeY = NewSizeY;
		}
		// Otherwise - will place bars on the sides.
		else
		{
			INT NewSizeX = appRound( ( ( FLOAT )CurrentSizeY ) * AdjustedAspectRatio );
			CurrentX = appRound( 0.5f * ( ( FLOAT )( CurrentSizeX - NewSizeX ) ) );
			CurrentSizeX = NewSizeX;
		}
	}
}
#endif
