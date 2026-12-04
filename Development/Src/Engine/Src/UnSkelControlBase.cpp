/*=============================================================================
	UnSkelControlBase.cpp: Shared skeletal control state and weights.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(USkelControlBase) == 0x94);
static_assert(offsetof(USkelControlBase,ControlStrength) == 0x48);
static_assert(offsetof(USkelControlBase,NextControl) == 0x84);
#endif

IMPLEMENT_CLASS(USkelControlBase)

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace
{
const Native* FindSkelControlBaseNative(const TCHAR* Name)
{
	static const Native SetStrength = static_cast<Native>(&USkelControlBase::execSetSkelControlStrength);
	static const Native SetActive = static_cast<Native>(&USkelControlBase::execSetSkelControlActive);
	if (appStrcmp(Name, TEXT("intUSkelControlBaseexecSetSkelControlStrength")) == 0)
	{
		return &SetStrength;
	}
	if (appStrcmp(Name, TEXT("intUSkelControlBaseexecSetSkelControlActive")) == 0)
	{
		return &SetActive;
	}
	return NULL;
}
}

void InitializeRetailSkelControlBaseRegistrant(INT& Lookup)
{
	USkelControlBase::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindSkelControlBaseNative);
}
#endif

/** Utility function for turning axis indicator enum into direction vector, possibly inverted. */
FVector USkelControlBase::GetAxisDirVector(BYTE InAxis, UBOOL bInvert)
{
	FVector AxisDir;

	if(InAxis == AXIS_X)
	{
		AxisDir = FVector(1,0,0);
	}
	else if(InAxis == AXIS_Y)
	{
		AxisDir =  FVector(0,1,0);
	}
	else
	{
		AxisDir =  FVector(0,0,1);
	}

	if(bInvert)
	{
		AxisDir *= -1.f;
	}

	return AxisDir;
}

/** 
 *	Create a matrix given two arbitrary rows of it.
 *	We generate the missing row using another cross product, but we have to get the order right to avoid changing handedness.
 */
FMatrix USkelControlBase::BuildMatrixFromVectors(BYTE Vec1Axis, const FVector& Vec1, BYTE Vec2Axis, const FVector& Vec2)
{
	check(Vec1 != Vec2);

	FMatrix OutMatrix = FMatrix::Identity;

	if(Vec1Axis == AXIS_X)
	{
		OutMatrix.SetAxis(0, Vec1);

		if(Vec2Axis == AXIS_Y)
		{
			OutMatrix.SetAxis(1, Vec2);
			OutMatrix.SetAxis(2, Vec1 ^ Vec2);
		}
		else // AXIS_Z
		{
			OutMatrix.SetAxis(2, Vec2);
			OutMatrix.SetAxis(1, Vec2 ^ Vec1 );
		}
	}
	else if(Vec1Axis == AXIS_Y)
	{
		OutMatrix.SetAxis(1, Vec1);

		if(Vec2Axis == AXIS_X)
		{
			OutMatrix.SetAxis(0, Vec2);
			OutMatrix.SetAxis(2, Vec2 ^ Vec1);
		}
		else // AXIS_Z
		{
			OutMatrix.SetAxis(2, Vec2);
			OutMatrix.SetAxis(0, Vec1 ^ Vec2 );
		}
	}
	else // AXIS_Z
	{
		OutMatrix.SetAxis(2, Vec1);

		if(Vec2Axis == AXIS_X)
		{
			OutMatrix.SetAxis(0, Vec2);
			OutMatrix.SetAxis(1, Vec1 ^ Vec2);
		}
		else // AXIS_Y
		{
			OutMatrix.SetAxis(1, Vec2);
			OutMatrix.SetAxis(0, Vec2 ^ Vec1 );
		}
	}

	FLOAT Det = OutMatrix.RotDeterminant();
	if( OutMatrix.Determinant() <= 0.f )
	{
		debugf( TEXT("BuildMatrixFromVectors : Bad Determinant (%f)"), Det );
		debugf( TEXT("Vec1: %d (%f %f %f)"), Vec1Axis, Vec1.X, Vec1.Y, Vec1.Z );
		debugf( TEXT("Vec2: %d (%f %f %f)"), Vec2Axis, Vec2.X, Vec2.Y, Vec2.Z );
	}
	//check( OutMatrix.RotDeterminant() > 0.f );

	return OutMatrix;
}


/** Given two unit direction vectors, find the axis and angle between them. */
void USkelControlBase::FindAxisAndAngle(const FVector& A, const FVector& B, FVector& OutAxis, FLOAT& OutAngle)
{
	// Should always have valid input - if we hit these, need fixing at a higher level.
	check(A.Size() > KINDA_SMALL_NUMBER);
	check(B.Size() > KINDA_SMALL_NUMBER);

	// Cross product to find vector perpendicular to both
	OutAxis = A ^ B;

	FLOAT OutAxisSize = OutAxis.Size();

	// If A and B are parallel, just return any axis perp to that direction
	if(OutAxisSize < KINDA_SMALL_NUMBER)
	{
		FVector DummyAxis;
		A.FindBestAxisVectors(OutAxis, DummyAxis);
		OutAxis = OutAxis.SafeNormal();

		// See if A and B are parallel or anti-parallel, and return angle accordingly
		if((A | B) > 0.f)
		{
			OutAngle = 0.f;
		}
		else
		{
			OutAngle = (FLOAT)PI;
		}
		return;
	}

	OutAngle = appAsin( OutAxisSize ); // Will always result in positive OutAngle.
	OutAxis /= OutAxisSize;


	// If dot product is negative, adjust the angle accordingly.
	if((A | B) < 0.f)
	{
		OutAngle = (FLOAT)PI - OutAngle; 
	}

}

/*-----------------------------------------------------------------------------
	USkelControlBase
-----------------------------------------------------------------------------*/


void USkelControlBase::TickSkelControl(FLOAT DeltaSeconds, USkeletalMeshComponent* SkelComp)
{
	// Update SkelComponent pointer.
	SkelComponent = SkelComp;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if ( bShouldTickInScript )
	{
		eventTickSkelControl(DeltaSeconds, SkelComp);
	}

	if( bShouldTickOwner && SkelComp && SkelComp->GetOwner() )
	{
		SkelComp->GetOwner()->eventTickSkelControl(DeltaSeconds, SkelComp, this);
	}

#endif

	// Check if we should set the control's strength to match a set of specific anim nodes.
	if( bSetStrengthFromAnimNode && SkelComp && SkelComp->Animations )
	{
		// if node is node initialized, cache list of nodes
		// in the editor, we do this every frame to catch nodes that have been edited/added/removed
		if( !bInitializedCachedNodeList || (GIsEditor && !GIsGame) )
		{
			bInitializedCachedNodeList = TRUE;

			CachedNodeList.Reset();

			// get all nodes
			TArray<UAnimNode*>	Nodes;
			SkelComp->Animations->GetNodes(Nodes);

			// iterate through list of nodes
			for(INT i=0; i<Nodes.Num(); i++)
			{
				UAnimNode* Node = Nodes(i);

				if( Node && Node->NodeName != NAME_None )
				{
					// iterate through our list of names
					for(INT ANodeNameIdx=0; ANodeNameIdx<StrengthAnimNodeNameList.Num(); ANodeNameIdx++)
					{
						if( Node->NodeName == StrengthAnimNodeNameList(ANodeNameIdx) )
						{
							CachedNodeList.AddItem(Node);
							break;
						}
					}
				}
			}
		}

		FLOAT Strength = 0.f;

		// iterate through list of cached nodes
		for(INT i=0; i<CachedNodeList.Num(); i++)
		{
			const UAnimNode* Node = CachedNodeList(i);
			
			if( Node && Node->bRelevant )
			{
				Strength += Node->NodeTotalWeight;
			}

			/* Here is if we want to match the weight of the most relevant node.
			// if the node's weight is greater, use that
			if( Node && Node->NodeTotalWeight > Strength )
			{
				Strength = Node->NodeTotalWeight;
			}
			*/
		}

		ControlStrength	= Min(Strength, 1.f);
		StrengthTarget	= ControlStrength;
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (BlendTimeToGo != 0.f || ControlStrength != StrengthTarget)
#else
	// MetaData ticking
	// Reset weights once per frame. AnimNodeSequences will do that when relevant, but when they're not, we have to reset the weight.
	if( AnimMetaDataUpdateTag != SkelComp->TickTag )
	{
		AnimMetaDataUpdateTag = SkelComp->TickTag;
		AnimMetadataWeight = 0.f;
	}

	if( BlendTimeToGo > 0.f )
#endif
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		if (BlendTimeToGo > DeltaSeconds && BlendTimeToGo != 0.f)
#else
		if( BlendTimeToGo > DeltaSeconds )
#endif
		{
			// Amount we want to change ControlStrength by.
			const FLOAT BlendDelta = StrengthTarget - ControlStrength; 

			ControlStrength	+= (BlendDelta / BlendTimeToGo) * DeltaSeconds;
			BlendTimeToGo	-= DeltaSeconds;
		}
		else
		{
			BlendTimeToGo	= 0.f; 
			ControlStrength	= StrengthTarget;
		}

		//debugf(TEXT("%3.2f SkelControl ControlStrength: %f, StrengthTarget: %f, BlendTimeToGo: %f"), GWorld->GetTimeSeconds(), ControlStrength, StrengthTarget, BlendTimeToGo);
	}
}


void USkelControlBase::SetSkelControlActive(UBOOL bInActive)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	StrengthTarget = bInActive ? 1.f : 0.f;
	BlendTimeToGo = bInActive ? BlendInTime : BlendOutTime;
#else
	if( bInActive )
	{
		StrengthTarget	= 1.f;
		BlendTimeToGo	= BlendInTime * Abs(StrengthTarget - ControlStrength);
	}
	else
	{
		StrengthTarget	= 0.f;
		BlendTimeToGo	= BlendOutTime * Abs(StrengthTarget - ControlStrength);
	}

#endif
	// If we want this weight NOW - update straight away (dont wait for TickSkelControl).
	if( BlendTimeToGo <= 0.f )
	{
		ControlStrength = StrengthTarget;
		BlendTimeToGo	= 0.f;
	}

	// If desired, send active call to next control in chain.
	if( NextControl && bPropagateSetActive )
	{
		NextControl->SetSkelControlActive(bInActive);
	}
}

/**
 * Set custom strength with optional blend time.
 * @param	NewStrength		Target Strength for this controller.
 * @param	InBlendTime		Time it will take to reach that new strength. (0.f == Instant)
 */
void USkelControlBase::SetSkelControlStrength(FLOAT NewStrength, FLOAT InBlendTime)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const FLOAT Target = Clamp(NewStrength,0.f,1.f);
	const FLOAT Time = Max(InBlendTime,0.f);
	if (StrengthTarget == Target && BlendTimeToGo <= Time)
	{
		return;
	}
	StrengthTarget = Target;
	BlendTimeToGo = Time;
#else
	StrengthTarget	= Clamp<FLOAT>(NewStrength, 0.f, 1.f);
	BlendTimeToGo	= Max(InBlendTime, 0.f) * Abs(StrengthTarget - ControlStrength);
#endif

	// If blend time is zero, apply now and don't wait a frame.
	if( BlendTimeToGo <= 0.f )
	{
		ControlStrength = StrengthTarget;
		BlendTimeToGo	= 0.f;
	}
}


/** 
 * Get Alpha for this control. By default it is ControlStrength. 
 * 0.f means no effect, 1.f means full effect.
 * ControlStrength controls whether or not CalculateNewBoneTransforms() is called.
 * By modifying GetControlAlpha() you can still get CalculateNewBoneTransforms() called
 * but not have the controller's effect applied on the mesh.
 * This is useful for cases where you need to have the skeleton built in mesh space
 * for testing, which is not available in TickSkelControl().
 */
FLOAT USkelControlBase::GetControlAlpha()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return bEnableEaseInOut ? CubicInterp(0.f,0.f,1.f,0.f,ControlStrength) : ControlStrength;
#else
	return bControlledByAnimMetada ? ControlStrength * GetControlMetadataWeight() : ControlStrength;
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
/** Accessor to get Metadataweight property value. */
FLOAT USkelControlBase::GetControlMetadataWeight() const
{
	return bInvertMetadataWeight ? (1.f - AnimMetadataWeight) : AnimMetadataWeight;
}

#endif

void USkelControlBase::HandleControlSliderMove(FLOAT NewSliderValue)
{
	ControlStrength = NewSliderValue;
	StrengthTarget = NewSliderValue;
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void USkelControlBase::PostLoad()
{
	// If desired, use cubic interpolation for skeletal control, to allow them to blend in more smoothly.
	if( bEnableEaseInOut_DEPRECATED )
	{
		// set the new blend type
		BlendType = ABT_Cubic;
		// clear original flag
		bEnableEaseInOut_DEPRECATED = FALSE;
	}

	Super::PostLoad();
}

void USkelControlBase::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
#if WITH_EDITORONLY_DATA
	if (Ar.Ver() < VER_DEPRECATED_EDITOR_POSITION)
	{
		if (ControlPosX_DEPRECATED!=-9999999 && ControlPosY_DEPRECATED!=-9999999)
		{
			// update editor variable
			NodePosX = ControlPosX_DEPRECATED; 
			NodePosY = ControlPosY_DEPRECATED; 
			ControlPosX_DEPRECATED = ControlPosX_DEPRECATED = -9999999;
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void USkelControlBase::OnPaste()
{
	Super::OnPaste();
}
#endif
