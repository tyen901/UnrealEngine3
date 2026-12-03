/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"
#include "EngineMaterialClasses.h"
#include "UnInterpolationHitProxy.h"

#if !UE3_RETAIL_TD
#include "EngineClassesProfile.h"
#endif

IMPLEMENT_CLASS(UInterpTrack);
IMPLEMENT_CLASS(UInterpTrackFloatBase);

namespace MatineeTrackDrawing
{
extern const INT KeyHalfTriSize = 6;
extern const INT KeyVertOffset = 3;
extern const FColor KeyNormalColor(0,0,0);
extern const FColor KeyCurveColor(100,0,0);
extern const FColor KeyLinearColor(0,100,0);
extern const FColor KeyConstantColor(0,0,100);
extern const FColor KeySelectedColor(255,128,0);
}
using namespace MatineeTrackDrawing;

/*-----------------------------------------------------------------------------
 UInterpTrack
-----------------------------------------------------------------------------*/


/**
 *	Conditionally calls PreviewUpdateTrack depending on whether or not the track is enabled.
 */
void UInterpTrack::ConditionalPreviewUpdateTrack(FLOAT NewPosition, class UInterpTrackInst* TrInst)
{
#if UE3_RETAIL_TD
    const UBOOL bIsTrackEnabled = !bDisableTrack;
#else
	// Is the track enabled?
	UBOOL bIsTrackEnabled = !bDisableTrack;
	UInterpGroupInst* GrInst = Cast<UInterpGroupInst>( TrInst->GetOuter() );
	if( GrInst != NULL )
	{
		USeqAct_Interp* Seq = Cast<USeqAct_Interp>( GrInst->GetOuter() );
		if( Seq != NULL )
		{
			if( ActiveCondition == ETAC_GoreEnabled && !Seq->bShouldShowGore ||
				ActiveCondition == ETAC_GoreDisabled && Seq->bShouldShowGore )
			{
				bIsTrackEnabled = FALSE;
			}
		}
	}
#endif

	if(bIsTrackEnabled)
	{
		PreviewUpdateTrack( NewPosition, TrInst );
	}
	else
	{
		TrInst->RestoreActorState(this);
	}
}

/**
 *	Conditionally calls UpdateTrack depending on whether or not the track is enabled.
 */
void UInterpTrack::ConditionalUpdateTrack(FLOAT NewPosition, class UInterpTrackInst* TrInst, UBOOL bJump)
{
#if UE3_RETAIL_TD
    const UBOOL bIsTrackEnabled = !bDisableTrack;
#else
	// Is the track enabled?
	UBOOL bIsTrackEnabled = !bDisableTrack;
	UInterpGroupInst* GrInst = Cast<UInterpGroupInst>( TrInst->GetOuter() );
	if( GrInst != NULL )
	{
		USeqAct_Interp* Seq = Cast<USeqAct_Interp>( GrInst->GetOuter() );
		if( Seq != NULL )
		{
			if( ActiveCondition == ETAC_GoreEnabled && !Seq->bShouldShowGore ||
				ActiveCondition == ETAC_GoreDisabled && Seq->bShouldShowGore )
			{
				bIsTrackEnabled = FALSE;
			}
		}
	}
#endif

	if( bIsTrackEnabled )
	{
		UpdateTrack(NewPosition, TrInst, bJump);
	}
	else
	{
		TrInst->RestoreActorState(this);
	}
}


/** Get the name of the class used to help out when adding tracks, keys, etc. in UnrealEd.
* @return	String name of the helper class.*/
const FString	UInterpTrack::GetEdHelperClassName() const
{
	return FString( TEXT("UnrealEd.InterpTrackHelper") );
}

/*-----------------------------------------------------------------------------
  UInterpTrackFloatBase
-----------------------------------------------------------------------------*/

/** Total number of keyframes in this track. */
INT UInterpTrackFloatBase::GetNumKeyframes() const
{
	return FloatTrack.Points.Num();
}

/** Get first and last time of keyframes in this track. */
void UInterpTrackFloatBase::GetTimeRange(FLOAT& StartTime, FLOAT& EndTime) const
{
	if(FloatTrack.Points.Num() == 0)
	{
		StartTime = 0.f;
		EndTime = 0.f;
	}
	else
	{
		StartTime = FloatTrack.Points(0).InVal;
		EndTime = FloatTrack.Points( FloatTrack.Points.Num()-1 ).InVal;
	}
}

/** Get the time of the keyframe with the given index. */
FLOAT UInterpTrackFloatBase::GetKeyframeTime(INT KeyIndex) const
{
	if( KeyIndex < 0 || KeyIndex >= FloatTrack.Points.Num() )
		return 0.f;

	return FloatTrack.Points(KeyIndex).InVal;
}

/** Change the time position of an existing keyframe. This can change the index of the keyframe - the new index is returned. */
INT UInterpTrackFloatBase::SetKeyframeTime(INT KeyIndex, FLOAT NewKeyTime, UBOOL bUpdateOrder)
{
	if( KeyIndex < 0 || KeyIndex >= FloatTrack.Points.Num() )
		return KeyIndex;

	INT NewKeyIndex = KeyIndex;
	if(bUpdateOrder)
	{
		NewKeyIndex = FloatTrack.MovePoint(KeyIndex, NewKeyTime);
	}
	else
	{
		FloatTrack.Points(KeyIndex).InVal = NewKeyTime;
	}

	FloatTrack.AutoSetTangents(CurveTension);

	return NewKeyIndex;
}

/** Remove the keyframe with the given index. */
void UInterpTrackFloatBase::RemoveKeyframe(INT KeyIndex)
{
	if( KeyIndex < 0 || KeyIndex >= FloatTrack.Points.Num() )
		return;

	FloatTrack.Points.Remove(KeyIndex);

	FloatTrack.AutoSetTangents(CurveTension);
}


/**
 *	Duplicate the keyframe with the given index to the specified time.
 *	Returns the index of the newly created key.
 */
INT UInterpTrackFloatBase::DuplicateKeyframe(INT KeyIndex, FLOAT NewKeyTime)
{
	if( KeyIndex < 0 || KeyIndex >= FloatTrack.Points.Num() )
	{
		return INDEX_NONE;
	}

	FInterpCurvePoint<FLOAT> FloatPoint = FloatTrack.Points(KeyIndex);
	INT NewKeyIndex = FloatTrack.AddPoint(NewKeyTime, 0.f);
	FloatTrack.Points(NewKeyIndex) = FloatPoint; // Copy properties from source key.
	FloatTrack.Points(NewKeyIndex).InVal = NewKeyTime;

	FloatTrack.AutoSetTangents(CurveTension);

	return NewKeyIndex;
}

/** Return the closest time to the time passed in that we might want to snap to. */
UBOOL UInterpTrackFloatBase::GetClosestSnapPosition(FLOAT InPosition, TArray<INT> &IgnoreKeys, FLOAT& OutPosition)
{
	if(FloatTrack.Points.Num() == 0)
	{
		return false;
	}

	UBOOL bFoundSnap = false;
	FLOAT ClosestSnap = 0.f;
	FLOAT ClosestDist = BIG_NUMBER;
	for(INT i=0; i<FloatTrack.Points.Num(); i++)
	{
		if(!IgnoreKeys.ContainsItem(i))
		{
			FLOAT Dist = Abs( FloatTrack.Points(i).InVal - InPosition );
			if(Dist < ClosestDist)
			{
				ClosestSnap = FloatTrack.Points(i).InVal;
				ClosestDist = Dist;
				bFoundSnap = true;
			}
		}
	}

	OutPosition = ClosestSnap;
	return bFoundSnap;
}

void UInterpTrackFloatBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	FloatTrack.AutoSetTangents(CurveTension);
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/*-----------------------------------------------------------------------------
	UInterpTrackFloatBase
-----------------------------------------------------------------------------*/

INT UInterpTrackFloatBase::GetNumKeys()
{
	return FloatTrack.Points.Num();
}

INT UInterpTrackFloatBase::GetNumSubCurves() const
{
	return 1;
}

/**
 * @return	The ending time of the track.
 */
FLOAT UInterpTrackFloatBase::GetTrackEndTime() const
{
	FLOAT EndTime = 0.0f;

	if( FloatTrack.Points.Num() )
	{
		EndTime = FloatTrack.Points( FloatTrack.Points.Num()-1 ).InVal;
	}

	return EndTime;
}

FLOAT UInterpTrackFloatBase::GetKeyIn(INT KeyIndex)
{
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	return FloatTrack.Points(KeyIndex).InVal;
}

FLOAT UInterpTrackFloatBase::GetKeyOut(INT SubIndex, INT KeyIndex)
{
	check( SubIndex == 0 );
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	return FloatTrack.Points(KeyIndex).OutVal;
}

void UInterpTrackFloatBase::GetInRange(FLOAT& MinIn, FLOAT& MaxIn)
{
	if(FloatTrack.Points.Num() == 0)
	{
		MinIn = 0.f;
		MaxIn = 0.f;
	}
	else
	{
		MinIn = FloatTrack.Points( 0 ).InVal;
		MaxIn = FloatTrack.Points( FloatTrack.Points.Num()-1 ).InVal;
	}
}

void UInterpTrackFloatBase::GetOutRange(FLOAT& MinOut, FLOAT& MaxOut)
{
	FloatTrack.CalcBounds(MinOut, MaxOut, 0.f);
}

BYTE UInterpTrackFloatBase::GetKeyInterpMode(INT KeyIndex)
{
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	return FloatTrack.Points(KeyIndex).InterpMode;
}

void UInterpTrackFloatBase::GetTangents(INT SubIndex, INT KeyIndex, FLOAT& ArriveTangent, FLOAT& LeaveTangent)
{
	check( SubIndex == 0 );
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	ArriveTangent = FloatTrack.Points(KeyIndex).ArriveTangent;
	LeaveTangent = FloatTrack.Points(KeyIndex).LeaveTangent;
}

FLOAT UInterpTrackFloatBase::EvalSub(INT SubIndex, FLOAT InVal)
{
	check(SubIndex == 0);
	return FloatTrack.Eval(InVal, 0.f);
}

INT UInterpTrackFloatBase::CreateNewKey(FLOAT KeyIn)
{
	FLOAT NewKeyOut = FloatTrack.Eval(KeyIn, 0.f);
	INT NewPointIndex = FloatTrack.AddPoint(KeyIn, NewKeyOut);
	FloatTrack.AutoSetTangents(CurveTension);
	return NewPointIndex;
}

void UInterpTrackFloatBase::DeleteKey(INT KeyIndex)
{
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	FloatTrack.Points.Remove(KeyIndex);
	FloatTrack.AutoSetTangents(CurveTension);
}

INT UInterpTrackFloatBase::SetKeyIn(INT KeyIndex, FLOAT NewInVal)
{
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	INT NewPointIndex = FloatTrack.MovePoint(KeyIndex, NewInVal);
	FloatTrack.AutoSetTangents(CurveTension);
	return NewPointIndex;
}

void UInterpTrackFloatBase::SetKeyOut(INT SubIndex, INT KeyIndex, FLOAT NewOutVal)
{
	check( SubIndex == 0 );
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	FloatTrack.Points(KeyIndex).OutVal = NewOutVal;
	FloatTrack.AutoSetTangents(CurveTension);
}

void UInterpTrackFloatBase::SetKeyInterpMode(INT KeyIndex, EInterpCurveMode NewMode)
{
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	FloatTrack.Points(KeyIndex).InterpMode = NewMode;
	FloatTrack.AutoSetTangents(CurveTension);
}

void UInterpTrackFloatBase::SetTangents(INT SubIndex, INT KeyIndex, FLOAT ArriveTangent, FLOAT LeaveTangent)
{
	check( SubIndex == 0 );
	check( KeyIndex >= 0 && KeyIndex < FloatTrack.Points.Num() );
	FloatTrack.Points(KeyIndex).ArriveTangent = ArriveTangent;
	FloatTrack.Points(KeyIndex).LeaveTangent = LeaveTangent;
}


#if !UE3_RETAIL_TD
/** Returns TRUE if this curve uses legacy tangent/interp algorithms and may be 'upgraded' */
UBOOL UInterpTrackFloatBase::UsingLegacyInterpMethod() const
{
	return FloatTrack.UsingLegacyInterpMethod();
}


/** 'Upgrades' this curve to use the latest tangent/interp algorithms (usually, will 'bake' key tangents.) */
void UInterpTrackFloatBase::UpgradeInterpMethod()
{
	if( UsingLegacyInterpMethod() )
	{
		FloatTrack.UpgradeInterpMethod();
	}
}
#endif

/*-----------------------------------------------------------------------------
  UInterpTrack
-----------------------------------------------------------------------------*/

void UInterpTrack::DrawTrack( FCanvas* Canvas, UInterpGroup* Group, const FInterpTrackDrawParams& Params )
{
#if WITH_EDITORONLY_DATA
#if UE3_RETAIL_TD
    Group = static_cast<UInterpGroup*>(GetOuter());
#endif
	INT NumKeys = GetNumKeyframes();

	for(INT i=0; i<NumKeys; i++)
	{
		FLOAT KeyTime = GetKeyframeTime(i);

		INT PixelPos = appTrunc((KeyTime - Params.StartTime) * Params.PixelsPerSec);

		FIntPoint A(PixelPos - KeyHalfTriSize,	Params.TrackHeight - KeyVertOffset);
		FIntPoint B(PixelPos + KeyHalfTriSize,	Params.TrackHeight - KeyVertOffset);
		FIntPoint C(PixelPos,					Params.TrackHeight - KeyVertOffset - KeyHalfTriSize);

		UBOOL bKeySelected = false;
		for(INT j=0; j<Params.SelectedKeys.Num() && !bKeySelected; j++)
		{
			if( Params.SelectedKeys(j).Group == Group &&
#if UE3_RETAIL_TD
                Params.SelectedKeys(j).TrackIndex == Params.TrackIndex &&
#else
                Params.SelectedKeys(j).Track == this &&
#endif
				Params.SelectedKeys(j).KeyIndex == i )
				bKeySelected = true;
		}

		FColor KeyColor = GetKeyframeColor(i);

		if(Canvas->IsHitTesting())
		{
#if UE3_RETAIL_TD
            Canvas->SetHitProxy(new HInterpTrackKeypointProxy(Group, Params.TrackIndex, i));
#else
            Canvas->SetHitProxy(new HInterpTrackKeypointProxy(Group, this, i));
#endif
		}

		if(bKeySelected)
		{
			DrawTriangle2D(Canvas, A+FIntPoint(-2,1), FVector2D(0,0), B+FIntPoint(2,1), FVector2D(0,0), C+FIntPoint(0,-2), FVector2D(0,0), KeySelectedColor );
		}

		DrawTriangle2D(Canvas, A, FVector2D(0,0), B, FVector2D(0,0), C, FVector2D(0,0), KeyColor );

		if(Canvas->IsHitTesting())
		{
			Canvas->SetHitProxy( NULL );
		}
	}
#endif // WITH_EDITORONLY_DATA
}

/** Return color to draw each keyframe in Matinee. */
FColor UInterpTrack::GetKeyframeColor(INT KeyIndex) const
{
	return KeyNormalColor;
}

/** Get the icon to draw for this track in Matinee. */
UMaterial* UInterpTrack::GetTrackIcon() const
{
	return (UMaterial*)StaticLoadObject( UMaterial::StaticClass(), NULL, TEXT("EditorMaterials.MatineeGroups.MAT_Groups_Float_Mat"), NULL, LOAD_None, NULL );
}

/*-----------------------------------------------------------------------------
	UInterpTrackFloatBase
-----------------------------------------------------------------------------*/

/** Return color to draw each keyframe in Matinee. */
FColor UInterpTrackFloatBase::GetKeyframeColor(INT KeyIndex) const
{
	if( KeyIndex < 0 || KeyIndex >= FloatTrack.Points.Num() )
	{
		return KeyNormalColor;
	}

	if( FloatTrack.Points(KeyIndex).IsCurveKey() )
	{
		return KeyCurveColor;
	}
	else if( FloatTrack.Points(KeyIndex).InterpMode == CIM_Linear )
	{
		return KeyLinearColor;
	}
	else
	{
		return KeyConstantColor;
	}
}

#if UE3_RETAIL_TD
static_assert(sizeof(FInterpEdSelKey) == 0x10);
static_assert(sizeof(UInterpTrack) == 0x58);
static_assert(sizeof(UInterpTrackFloatBase) == 0x6c);

namespace UE3::RetailEngine
{
UClass* StaticClassInterpTrack()
{
    return UInterpTrack::StaticClass();
}

UClass* StaticClassInterpTrackFloatBase()
{
    return UInterpTrackFloatBase::StaticClass();
}
}
#endif
