/*=============================================================================
    UnModelFastLineCheck.cpp: Fast BSP line queries
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if !UE3_RETAIL_TD
DECLARE_CYCLE_STAT(TEXT("BSP Line Check"),STAT_BSPZeroExtentTime,STATGROUP_Collision);
#endif

/*---------------------------------------------------------------------------------------
   Fast line check.
---------------------------------------------------------------------------------------*/

// Fast line check.
static const FBspNode* GLineCheckNodes;
static FORCEINLINE FLOAT FastLineCheckPlaneDot(const FPlane& Plane, const FVector& Point)
{
#if UE3_RETAIL_TD
	return (Plane.Z * Point.Z + Plane.Y * Point.Y) + Plane.X * Point.X - Plane.W;
#else
	return Plane.PlaneDot(Point);
#endif
}
static BYTE LineCheckInner( INT iNode, FVector End, FVector Start, BYTE Outside )
{
	while( iNode != INDEX_NONE )
	{
		const FBspNode&	Node = GLineCheckNodes[iNode];
		FLOAT Dist1	         = FastLineCheckPlaneDot(Node.Plane, Start);
		FLOAT Dist2	         = FastLineCheckPlaneDot(Node.Plane, End);
		BYTE  NotCsg         = Node.NodeFlags & NF_NotCsg;
		// The splitter classifies the stored float by sign, including negative zero.
		INT Dist1Bits, Dist2Bits;
		appMemcpy(&Dist1Bits, &Dist1, sizeof(Dist1Bits));
		appMemcpy(&Dist2Bits, &Dist2, sizeof(Dist2Bits));
		INT   G1             = Dist1Bits >= 0;
		INT   G2             = Dist2Bits >= 0;
		if( G1!=G2 )
		{
			FVector Middle;
			FLOAT Alpha = Dist1/(Dist1-Dist2);
			Middle.X    = Start.X + (End.X-Start.X) * Alpha;
			Middle.Y    = Start.Y + (End.Y-Start.Y) * Alpha;
			Middle.Z    = Start.Z + (End.Z-Start.Z) * Alpha;
			if( !LineCheckInner(G2 ? Node.iFront : Node.iBack,Middle,End,G2^((G2^Outside) & NotCsg)) )
				return 0;
			End = Middle;
		}
		Outside = G1^((G1^Outside)&NotCsg);
		iNode   = G1 ? Node.iFront : Node.iBack;
	}
	return Outside;
}
BYTE UModel::FastLineCheck( FVector End, FVector Start )
{
#if !UE3_RETAIL_TD
	SCOPE_CYCLE_COUNTER(STAT_BSPZeroExtentTime);
#endif

	GLineCheckNodes = Nodes.GetData();
	return Nodes.Num() ? LineCheckInner(0,End,Start,RootOutside) : RootOutside;
}
