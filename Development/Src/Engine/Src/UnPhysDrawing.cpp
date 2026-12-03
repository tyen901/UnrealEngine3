/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"

static const INT DrawConeLimitSides = 40;

static const FLOAT DebugJointPosSize = 5.0f;
static const FLOAT DebugJointAxisSize = 20.0f;

static const FLOAT JointRenderSize = 5.0f;
static const FLOAT LimitRenderSize = 16.0f;

static const FColor JointUnselectedColor(255,0,255);
static const FColor	JointFrame1Color(255,0,0);
static const FColor JointFrame2Color(0,0,255);
static const FColor	JointLimitColor(0,255,0);
static const FColor	JointRefColor(255,255,0);
static const FColor JointLockedColor(255,128,10);

/////////////////////////////////////////////////////////////////////////////////////
// UPhysicsAsset
/////////////////////////////////////////////////////////////////////////////////////

FMatrix GetSkelBoneMatrix(INT BoneIndex, const TArray<FBoneAtom>& SpaceBases, const FMatrix& LocalToWorld)
{
	if(BoneIndex != INDEX_NONE && BoneIndex < SpaceBases.Num())
	{
		return SpaceBases(BoneIndex).ToMatrix() * LocalToWorld;
	}
	else
	{
		return FMatrix::Identity;
	}
}

void UPhysicsAsset::DrawCollision(FPrimitiveDrawInterface* PDI, const USkeletalMesh* SkelMesh, const TArray<FBoneAtom>& SpaceBases, const FMatrix& LocalToWorld, FLOAT Scale)
{
	for( INT i=0; i<BodySetup.Num(); i++)
	{
		INT BoneIndex = SkelMesh->MatchRefBone( BodySetup(i)->BoneName );
		
		FColor* BoneColor = (FColor*)( &BodySetup(i) );

		FMatrix BoneMatrix = GetSkelBoneMatrix(BoneIndex, SpaceBases, LocalToWorld);
		BoneMatrix.RemoveScaling();

		BodySetup(i)->AggGeom.DrawAggGeom( PDI, BoneMatrix, FVector(Scale, Scale, Scale), *BoneColor, NULL, FALSE, FALSE );
	}
}

void UPhysicsAsset::DrawConstraints(FPrimitiveDrawInterface* PDI, const USkeletalMesh* SkelMesh, const TArray<FBoneAtom>& SpaceBases, const FMatrix& LocalToWorld, FLOAT Scale)
{
	for( INT i=0; i<ConstraintSetup.Num(); i++ )
	{
		URB_ConstraintSetup* cs = ConstraintSetup(i);

		// Get each constraint frame in world space.
		FMatrix Con1Frame = FMatrix::Identity;
		INT Bone1Index = SkelMesh->MatchRefBone(cs->ConstraintBone1);
		if(Bone1Index != INDEX_NONE)
		{	
			FMatrix Body1TM = GetSkelBoneMatrix(Bone1Index, SpaceBases, LocalToWorld);
			Body1TM.RemoveScaling();
			Con1Frame = cs->GetRefFrameMatrix(0) * Body1TM;
		}

		FMatrix Con2Frame = FMatrix::Identity;
		INT Bone2Index = SkelMesh->MatchRefBone(cs->ConstraintBone2);
		if(Bone2Index != INDEX_NONE)
		{	
			FMatrix Body2TM = GetSkelBoneMatrix(Bone2Index, SpaceBases, LocalToWorld);
			Body2TM.RemoveScaling();
			Con2Frame = cs->GetRefFrameMatrix(1) * Body2TM;
		}

#if GEMINI_TODO
		if(!SkelComp->LimitMaterial)
		{
			SkelComp->LimitMaterial = LoadObject<UMaterialInterface>(NULL, TEXT("EditorMaterials.PhAT_JointLimitMaterial"), NULL, LOAD_None, NULL);
		}

		cs->DrawConstraint(PDI, Scale, true, true, SkelComp->LimitMaterial, Con1Frame, Con2Frame, FALSE);
#endif
	}
}
/////////////////////////////////////////////////////////////////////////////////////
// URB_ConstraintSetup
/////////////////////////////////////////////////////////////////////////////////////

static void DrawOrientedStar(FPrimitiveDrawInterface* PDI, const FMatrix& Matrix, FLOAT Size, const FColor Color)
{
	FVector Position = Matrix.GetOrigin();

	PDI->DrawLine(Position + Size * Matrix.GetAxis(0), Position - Size * Matrix.GetAxis(0), Color, SDPG_World);
	PDI->DrawLine(Position + Size * Matrix.GetAxis(1), Position - Size * Matrix.GetAxis(1), Color, SDPG_World);
	PDI->DrawLine(Position + Size * Matrix.GetAxis(2), Position - Size * Matrix.GetAxis(2), Color, SDPG_World);
}

static void DrawArc(const FVector& Base, const FVector& X, const FVector& Y, FLOAT MinAngle, FLOAT MaxAngle, FLOAT Radius, INT Sections, const FColor Color, FPrimitiveDrawInterface* PDI)
{
	FLOAT AngleStep = (MaxAngle - MinAngle)/((FLOAT)(Sections));
	FLOAT CurrentAngle = MinAngle;

	FVector LastVertex = Base + Radius * ( appCos(CurrentAngle * (PI/180.0f)) * X + appSin(CurrentAngle * (PI/180.0f)) * Y );
	CurrentAngle += AngleStep;

	for(INT i=0; i<Sections; i++)
	{
		FVector ThisVertex = Base + Radius * ( appCos(CurrentAngle * (PI/180.0f)) * X + appSin(CurrentAngle * (PI/180.0f)) * Y );
		PDI->DrawLine( LastVertex, ThisVertex, Color, SDPG_World );
		LastVertex = ThisVertex;
		CurrentAngle += AngleStep;
	}
}

static void DrawLinearLimit(FPrimitiveDrawInterface* PDI, const FVector& Origin, const FVector& Axis, const FVector& Orth, FLOAT LinearLimitRadius, UBOOL bLinearLimited, FLOAT DrawScale)
{
	FLOAT ScaledLimitSize = LimitRenderSize * DrawScale;

	if(bLinearLimited)
	{
		FVector Start = Origin - LinearLimitRadius * Axis;
		FVector End = Origin + LinearLimitRadius * Axis;

		PDI->DrawLine(  Start, End, JointLimitColor, SDPG_World );

		// Draw ends indicating limit.
		PDI->DrawLine(  Start - (0.2f * ScaledLimitSize * Orth), Start + (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );
		PDI->DrawLine(  End - (0.2f * ScaledLimitSize * Orth), End + (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );
	}
	else
	{
		FVector Start = Origin - 1.5f * ScaledLimitSize * Axis;
		FVector End = Origin + 1.5f * ScaledLimitSize * Axis;

		PDI->DrawLine(  Start, End, JointRefColor, SDPG_World );

		// Draw arrow heads.
		PDI->DrawLine(  Start, Start + (0.2f * ScaledLimitSize * Axis) + (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );
		PDI->DrawLine(  Start, Start + (0.2f * ScaledLimitSize * Axis) - (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );

		PDI->DrawLine(  End, End - (0.2f * ScaledLimitSize * Axis) + (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );
		PDI->DrawLine(  End, End - (0.2f * ScaledLimitSize * Axis) - (0.2f * ScaledLimitSize * Orth), JointLimitColor, SDPG_World );
	}
}

void URB_ConstraintSetup::DrawConstraint(FPrimitiveDrawInterface* PDI, 
										 FLOAT Scale, FLOAT LimitDrawScale, UBOOL bDrawLimits, UBOOL bDrawSelected, UMaterialInterface* LimitMaterial,
										 const FMatrix& Con1Frame, const FMatrix& Con2Frame, UBOOL bDrawAsPoint)
{

	FVector Con1Pos = Con1Frame.GetOrigin();
	FVector Con2Pos = Con2Frame.GetOrigin();

	FLOAT ScaledLimitSize = LimitRenderSize * LimitDrawScale;

	// Special mode for drawing joints just as points..
	if(bDrawAsPoint)
	{
		if(bDrawSelected)
		{
			PDI->DrawPoint( Con1Frame.GetOrigin(), JointFrame1Color, 3.f, SDPG_World );
			PDI->DrawPoint( Con2Frame.GetOrigin(), JointFrame2Color, 3.f, SDPG_World );
		}
		else
		{
			PDI->DrawPoint( Con1Frame.GetOrigin(), JointUnselectedColor, 3.f, SDPG_World );
			PDI->DrawPoint( Con2Frame.GetOrigin(), JointUnselectedColor, 3.f, SDPG_World );
		}

		// do nothing else in this mode.
		return;
	}

	if(bDrawSelected)
	{
		DrawOrientedStar( PDI, Con1Frame, LimitDrawScale * JointRenderSize, JointFrame1Color );
		DrawOrientedStar( PDI, Con2Frame, LimitDrawScale * JointRenderSize, JointFrame2Color );
	}
	else
	{
		DrawOrientedStar( PDI, Con1Frame, LimitDrawScale * JointRenderSize, JointUnselectedColor );
		DrawOrientedStar( PDI, Con2Frame, LimitDrawScale * JointRenderSize, JointUnselectedColor );
	}

	//////////////////////////////////////////////////////////////////////////
	// LINEAR DRAWING

	UBOOL bLinearXLocked = LinearXSetup.bLimited && (LinearXSetup.LimitSize < RB_MinSizeToLockDOF);
	UBOOL bLinearYLocked = LinearYSetup.bLimited && (LinearYSetup.LimitSize < RB_MinSizeToLockDOF);
	UBOOL bLinearZLocked = LinearZSetup.bLimited && (LinearZSetup.LimitSize < RB_MinSizeToLockDOF);

	// Limit is max of all limit sizes.
	FLOAT LinearLimitRadius = 0.f;
	if( LinearXSetup.bLimited && (LinearXSetup.LimitSize > LinearLimitRadius) )
		LinearLimitRadius = LinearXSetup.LimitSize;
	if( LinearYSetup.bLimited && (LinearYSetup.LimitSize > LinearLimitRadius) )
		LinearLimitRadius = LinearYSetup.LimitSize;
	if( LinearZSetup.bLimited && (LinearZSetup.LimitSize > LinearLimitRadius) )
		LinearLimitRadius = LinearZSetup.LimitSize;

	UBOOL bLinearLimited = false;
	if( LinearLimitRadius > RB_MinSizeToLockDOF )
		bLinearLimited = true;

	if(!bLinearXLocked)
	{
        DrawLinearLimit(PDI, Con2Frame.GetOrigin(), Con2Frame.GetAxis(0), Con2Frame.GetAxis(2), LinearXSetup.LimitSize, bLinearLimited, LimitDrawScale);
	}


	if(!bLinearYLocked)
	{
        DrawLinearLimit(PDI, Con2Frame.GetOrigin(), Con2Frame.GetAxis(1), Con2Frame.GetAxis(2), LinearYSetup.LimitSize, bLinearLimited, LimitDrawScale);
	}


	if(!bLinearZLocked)
	{
		DrawLinearLimit(PDI, Con2Frame.GetOrigin(), Con2Frame.GetAxis(2), Con2Frame.GetAxis(0), LinearZSetup.LimitSize, bLinearLimited, LimitDrawScale);
	}


	if(!bDrawLimits)
		return;


	//////////////////////////////////////////////////////////////////////////
	// ANGULAR DRAWING

	UBOOL bLockTwist = bTwistLimited && (TwistLimitAngle < RB_MinAngleToLockDOF);
	UBOOL bLockSwing1 = bSwingLimited && (Swing1LimitAngle < RB_MinAngleToLockDOF);
	UBOOL bLockSwing2 = bSwingLimited && (Swing2LimitAngle < RB_MinAngleToLockDOF);
	UBOOL bLockAllSwing = bLockSwing1 && bLockSwing2;

	UBOOL bDrawnAxisLine = false;
	FVector RefLineEnd = Con1Frame.GetOrigin() + (1.2f * ScaledLimitSize * Con1Frame.GetAxis(0));

	// If swing is limited (but not locked) - draw the limit cone.
	if(bSwingLimited)
	{
		FMatrix ConeLimitTM;
		ConeLimitTM = Con2Frame;
		ConeLimitTM.SetOrigin( Con1Frame.GetOrigin() );

		if(bLockAllSwing)
		{
			// Draw little red 'V' to indicate locked swing.
			PDI->DrawLine( ConeLimitTM.GetOrigin(), ConeLimitTM.TransformFVector( 0.3f * ScaledLimitSize * FVector(1,1,0) ), JointLockedColor, SDPG_World);
			PDI->DrawLine( ConeLimitTM.GetOrigin(), ConeLimitTM.TransformFVector( 0.3f * ScaledLimitSize * FVector(1,-1,0) ), JointLockedColor, SDPG_World);
		}
		else
		{
			FLOAT ang1 = Swing1LimitAngle;
			if(ang1 < RB_MinAngleToLockDOF)
				ang1 = 0.f;
			else
				ang1 *= ((FLOAT)PI/180.f); // convert to radians

			FLOAT ang2 = Swing2LimitAngle;
			if(ang2 < RB_MinAngleToLockDOF)
				ang2 = 0.f;
			else
				ang2 *= ((FLOAT)PI/180.f);

			FMatrix ConeToWorld = FScaleMatrix( FVector(ScaledLimitSize) ) * ConeLimitTM;
			DrawCone(PDI, ConeToWorld, ang1, ang2, DrawConeLimitSides, true, JointLimitColor, LimitMaterial->GetRenderProxy(false), SDPG_World );

			// Draw reference line
			PDI->DrawLine( Con1Frame.GetOrigin(), RefLineEnd, JointRefColor, SDPG_World );
			bDrawnAxisLine = true;
		}
	}

	// If twist is limited, but not completely locked, draw 
	if(bTwistLimited)
	{
		if(bLockTwist)
		{
			// If there is no axis line draw already - add a little one now to sit the 'twist locked' cross on
			if(!bDrawnAxisLine)
				PDI->DrawLine( Con1Frame.GetOrigin(), RefLineEnd, JointLockedColor, SDPG_World );

			PDI->DrawLine(  RefLineEnd + Con1Frame.TransformNormal( 0.3f * ScaledLimitSize * FVector(0.f,-0.5f,-0.5f) ), 
							RefLineEnd + Con1Frame.TransformNormal( 0.3f * ScaledLimitSize * FVector(0.f, 0.5f, 0.5f) ), JointLockedColor, SDPG_World);

			PDI->DrawLine(  RefLineEnd + Con1Frame.TransformNormal( 0.3f * ScaledLimitSize * FVector(0.f, 0.5f,-0.5f) ), 
							RefLineEnd + Con1Frame.TransformNormal( 0.3f * ScaledLimitSize * FVector(0.f,-0.5f, 0.5f) ), JointLockedColor, SDPG_World);
		}
		else
		{
			// If no axis yet drawn - do it now
			if(!bDrawnAxisLine)
				PDI->DrawLine( Con1Frame.GetOrigin(), RefLineEnd, JointRefColor, SDPG_World );

			// Draw twist limit.
			FVector ChildTwistRef = Con1Frame.GetAxis(1);
			FVector ParentTwistRef = Con2Frame.GetAxis(1);
			PDI->DrawLine( RefLineEnd, RefLineEnd + ChildTwistRef * ScaledLimitSize, JointRefColor, SDPG_World );

			// Rotate parent twist ref axis
			FQuat ParentToChildRot = FQuatFindBetween( Con2Frame.GetAxis(0), Con1Frame.GetAxis(0) );
			FVector ChildTwistLimit = ParentToChildRot.RotateVector( ParentTwistRef );

			FQuat RotateLimit = FQuat( Con1Frame.GetAxis(0), TwistLimitAngle * (PI/180.0f) );
			FVector WLimit = RotateLimit.RotateVector(ChildTwistLimit);
			PDI->DrawLine( RefLineEnd, RefLineEnd + WLimit * ScaledLimitSize, JointLimitColor, SDPG_World );

			RotateLimit = FQuat( Con1Frame.GetAxis(0), -TwistLimitAngle * (PI/180.0f) );
			WLimit = RotateLimit.RotateVector(ChildTwistLimit);
			PDI->DrawLine( RefLineEnd, RefLineEnd + WLimit * ScaledLimitSize, JointLimitColor, SDPG_World );

			DrawArc(RefLineEnd, ChildTwistLimit, -ChildTwistLimit ^ Con1Frame.GetAxis(0), -TwistLimitAngle, TwistLimitAngle, 0.8f * ScaledLimitSize, 8, JointLimitColor, PDI);
		}
	}
	else
	{
		// For convenience, in the hinge case where swing is locked and twist is unlimited, draw the twist axis.
		if(bLockAllSwing)
			PDI->DrawLine(  Con2Frame.GetOrigin() - ScaledLimitSize * Con2Frame.GetAxis(0), 
							Con2Frame.GetOrigin() + ScaledLimitSize * Con2Frame.GetAxis(0), JointLimitColor, SDPG_World );
	}


}

/////////////////////////////////////////////////////////////////////////////////////
// URB_ConstraintDrawComponent
/////////////////////////////////////////////////////////////////////////////////////

/** Represents a constraint to draw in the rendering thread. */
class FConstraintDrawSceneProxy : public FPrimitiveSceneProxy
{
public:
	/** RB_ConstraintSetup to draw */
	URB_ConstraintSetup* Setup;

	/** Frame one of the constraint in the world ref frame. */
	FMatrix Con1Frame;

	/** Frame two of the constraint in the world ref frame. */
	FMatrix Con2Frame;

	/** Material to use for drawing joint limit surface. */
	UMaterialInterface* LimitMaterial;

	/** Bounding box of body1 */
	FBox Body1Box;

	/** Bounding box of body2 */
	FBox Body2Box;
	
	/** Constructor copies important information into scene proxy. */
	FConstraintDrawSceneProxy(const URB_ConstraintDrawComponent* InComponent):
		FPrimitiveSceneProxy(InComponent)
	{
		ARB_ConstraintActor* CA = Cast<ARB_ConstraintActor>(InComponent->GetOwner());
		check(CA);
		check(CA->ConstraintSetup);

		Setup = CA->ConstraintSetup;
		Con1Frame = Setup->GetRefFrameMatrix(0) * FindBodyMatrix(CA->ConstraintActor1, Setup->ConstraintBone1);
		Con2Frame = Setup->GetRefFrameMatrix(1) * FindBodyMatrix(CA->ConstraintActor2, Setup->ConstraintBone2);

		LimitMaterial = InComponent->LimitMaterial;
		if(!LimitMaterial)
		{
			LimitMaterial = LoadObject<UMaterialInterface>(NULL, TEXT("EditorMaterials.PhAT_JointLimitMaterial"), NULL, LOAD_None, NULL);
		}

		Body1Box = FindBodyBox(CA->ConstraintActor1, Setup->ConstraintBone1);
		Body2Box = FindBodyBox(CA->ConstraintActor2, Setup->ConstraintBone2);
	}


	/** 
	* Draw the scene proxy as a dynamic element
	*
	* @param	PDI - draw interface to render to
	* @param	View - current view
	* @param	DPGIndex - current depth priority 
	* @param	Flags - optional set of flags from EDrawDynamicElementFlags
	*/
	virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags)
	{
		// Draw constraint information
		Setup->DrawConstraint(PDI, 1.f, 1.f, TRUE, TRUE, LimitMaterial, Con1Frame, Con2Frame, FALSE);

		// Draw boxes to indicate bodies connected by joint.
		if(Body1Box.IsValid)
		{
			PDI->DrawLine( Con1Frame.GetOrigin(), Body1Box.GetCenter(), JointFrame1Color, SDPG_World );
			DrawWireBox(PDI, Body1Box, JointFrame1Color, SDPG_World );
		}

		if(Body2Box.IsValid)
		{
			PDI->DrawLine( Con2Frame.GetOrigin(), Body2Box.GetCenter(), JointFrame2Color, SDPG_World );
			DrawWireBox(PDI, Body2Box, JointFrame2Color, SDPG_World );
		}
	}

	/** Function that determines if this scene proxy should be drawn in this scene. */
	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View)
	{
		const UBOOL bVisible = (View->Family->ShowFlags & SHOW_Constraints) ? TRUE : FALSE;
		const UBOOL bRelevant = IsShown(View) && bVisible;
		FPrimitiveViewRelevance Result;
		Result.bDynamicRelevance = bRelevant;
		Result.bTranslucentRelevance = bRelevant;
		Result.SetDPG(SDPG_World,TRUE);
		if (IsShadowCast(View))
		{
			Result.bShadowRelevance = TRUE;
		}
		return Result;
	}

	virtual DWORD GetMemoryFootprint( void ) const { return( sizeof( *this ) + GetAllocatedSize() ); }
	DWORD GetAllocatedSize( void ) const { return( FPrimitiveSceneProxy::GetAllocatedSize() ); }
};

/** Create a constraint drawing proxy. */
FPrimitiveSceneProxy* URB_ConstraintDrawComponent::CreateSceneProxy()
{
	return new FConstraintDrawSceneProxy(this);
}

 /**
  * Update the bounds of the component.
  */
 void URB_ConstraintDrawComponent::UpdateBounds()
 {
	 // The component doesn't really have a legitimate bounds, so just set it to zero
	Bounds.Origin = LocalToWorld.GetOrigin();
	Bounds.SphereRadius = 0.0f;
	Bounds.BoxExtent.X = Bounds.BoxExtent.Y = Bounds.BoxExtent.Z = 0.0f;
 }

/** 
 * Retrieves the materials used in this component 
 *  
 * @param OutMaterials	The list of used materials.
 */
 void URB_ConstraintDrawComponent::GetUsedMaterials( TArray<UMaterialInterface*>& OutMaterials ) const
 {
	 OutMaterials.AddItem( LimitMaterial );
 }

