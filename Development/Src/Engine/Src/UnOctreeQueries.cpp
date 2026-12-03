/*=============================================================================
	UnOctreeQueries.cpp: Additional octree queries and diagnostics
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnOctreeQueries.h"

// urgh
#define MY_FLTMAX (3.402823466e+38F)
#define MY_INTMAX (2147483647)

//////////////////////////////////////////// UTIL //////////////////////////////////////////////////

#define CHECK_FALSE_NEG			(0)		// Check for hits with primitive, but not with bounding box.

#if USE_SIMD_LINE_BOX
#define TEST_SIMD_LINE_BOX (0)
#else
#define TEST_SIMD_LINE_BOX (0) // this must stay zero
#endif

#if USE_SIMD_ZELINE
#define TEST_SIMD_ZELINE (0)
#else
#define TEST_SIMD_ZELINE (0) // this must stay zero
#endif


/**
 * Enum values for octree stats
 */
enum EOctreeStats
{
	STAT_OverlapCheckTime = STAT_OctreeFirstStat,
	STAT_EncroachCheckCount,
	STAT_EncroachCheckTime,
	STAT_ZE_LineBox_Count,
	STAT_ZE_LineBox_Time,
	STAT_ZE_SNF_Count,
	STAT_ZE_SNF_Time,
	STAT_ZE_MNF_Count,
	STAT_ZE_MNF_Time,
	STAT_NZE_LineBox_Count,
	STAT_NZE_LineBox_Time,
	STAT_NZE_SNF_Count,
	STAT_NZE_SNF_Time,
	STAT_NZE_MNF_Count,
	STAT_NZE_MNF_Time,
	STAT_BoxBoxCount,
	STAT_BoxBoxTime,
	STAT_AddCount,
	STAT_AddTime,
	STAT_RemoveCount,
	STAT_RemoveTime,
	STAT_PointCheckCount,
	STAT_PointCheckTime,
	STAT_RadiusCheckCount,
	STAT_RadiusCheckTime,
	STAT_ZE_LineCheck_Count,
	STAT_ZE_LineCheck_Time,
	STAT_NZE_LineCheck_Count,
	STAT_NZE_LineCheck_Time,
	STAT_Octree_Memory
};

/**
 * Octree stats objects
 */
DECLARE_STATS_GROUP(TEXT("Octree"),STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT(TEXT("Encroach Checks"),STAT_EncroachCheckCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("Encroach Check Time"),STAT_EncroachCheckTime,STATGROUP_Octree);

DECLARE_CYCLE_STAT(TEXT("Overlap Check Time"),STAT_OverlapCheckTime,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT_SLOW(TEXT("NZE LineBox Checks"),STAT_NZE_LineBox_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT_SLOW(TEXT("NZE LineBox Time"),STAT_NZE_LineBox_Time,STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT_SLOW(TEXT("ZE LineBox Checks"),STAT_ZE_LineBox_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT_SLOW(TEXT("ZE LineBox Time"),STAT_ZE_LineBox_Time,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("NZE SNF Checks"),STAT_NZE_SNF_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("NZE SNF Time"),STAT_NZE_SNF_Time,STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT(TEXT("NZE MNF Checks"),STAT_NZE_MNF_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("NZE MNF Time"),STAT_NZE_MNF_Time,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("ZE SNF Checks"),STAT_ZE_SNF_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("ZE SNF Time"),STAT_ZE_SNF_Time,STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT(TEXT("ZE MNF Checks"),STAT_ZE_MNF_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("ZE MNF Time"),STAT_ZE_MNF_Time,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT_SLOW(TEXT("BoxBox Count"),STAT_BoxBoxCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT_SLOW(TEXT("BoxBox Time"),STAT_BoxBoxTime,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("Add Count"),STAT_AddCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("Add Time"),STAT_AddTime,STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT(TEXT("Remove Count"),STAT_RemoveCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("Remove Time"),STAT_RemoveTime,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("Point Check Count"),STAT_PointCheckCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("Point Check Time"),STAT_PointCheckTime,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("Radius Check Count"),STAT_RadiusCheckCount,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("Radius Check Time"),STAT_RadiusCheckTime,STATGROUP_Octree);

DECLARE_DWORD_COUNTER_STAT(TEXT("ZE Line Checks"),STAT_ZE_LineCheck_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("ZE Line Time"),STAT_ZE_LineCheck_Time,STATGROUP_Octree);
DECLARE_DWORD_COUNTER_STAT(TEXT("NZE Line Checks"),STAT_NZE_LineCheck_Count,STATGROUP_Octree);
DECLARE_CYCLE_STAT(TEXT("NZE Line Time"),STAT_NZE_LineCheck_Time,STATGROUP_Octree);

DECLARE_MEMORY_STAT(TEXT("Octree Mem"),STAT_Octree_Memory,STATGROUP_Octree);

static UBOOL BoxBoxIntersect(const FBox& box1,const FBox& box2)
{
	if( box1.Min.X > box2.Max.X || box2.Min.X > box1.Max.X )
		return FALSE;
	if( box1.Min.Y > box2.Max.Y || box2.Min.Y > box1.Max.Y )
		return FALSE;
	if( box1.Min.Z > box2.Max.Z || box2.Min.Z > box1.Max.Z )
		return FALSE;
	return TRUE;
}


// If TRACE_SingleResult, only return 1 result (the first hit).
// This code has to ignore fake-backdrop hits during shadow casting though (can't do that in ShouldTrace).
FCheckResult* FindFirstResult(FCheckResult* Hits, DWORD TraceFlags)
{
	FCheckResult* FirstResult = NULL;

	if(Hits)
	{
		FLOAT firstTime = MY_FLTMAX;
		for(FCheckResult* res = Hits; res!=NULL; res=res->GetNext())
		{
			if(res->Time < firstTime)
			{
				FirstResult = res;
				firstTime = res->Time;
			}
		}

		if(FirstResult)
			FirstResult->GetNext() = NULL;
	}

	return FirstResult;

}

///////////////////////////////////////////// NODE /////////////////////////////////////////////////
// Remove all primitives in this node from the octree
// Filter node through tree, allowing Actor to only reside in one node.
// Assumes that Actor fits inside this node, but it might go lower.
// Filter node through tree, allowing actor to reside in multiple nodes.
// Assumes that Actor overlaps this node, but it might go lower.
// If we want to store, but the primitive is in too many nodes, we return 
// false from here and do not continue filtering primitive into tree.
//
//	FOctreeNode::GetPrimitives - Return all primitives contained by this octree node or children.
//

void FOctreeNode::GetPrimitives(TArray<UPrimitiveComponent*>& OutPrimitives) const
{
	for(INT PrimitiveIndex = 0;PrimitiveIndex < Primitives.Num();PrimitiveIndex++)
	{
		if(Primitives(PrimitiveIndex)->Tag != UPrimitiveComponent::CurrentTag)
		{
			Primitives(PrimitiveIndex)->Tag = UPrimitiveComponent::CurrentTag;
			OutPrimitives.AddItem(Primitives(PrimitiveIndex));
		}
	}
	if(Children)
	{
		for(INT ChildIndex = 0;ChildIndex < 8;ChildIndex++)
		{
			Children[ChildIndex].GetPrimitives(OutPrimitives);
		}
	}
}

//
//	FOctreeNode::GetIntersectingPrimitives - Filter bounding box through octree, returning primitives which intersect the bounding box.
//

void FOctreeNode::GetIntersectingPrimitives(const FBox& Box,TArray<UPrimitiveComponent*>& OutPrimitives,FPrimitiveOctree* Octree,const FOctreeNodeBounds& Bounds)
{
	for(INT PrimitiveIndex = 0;PrimitiveIndex < Primitives.Num();PrimitiveIndex++)
	{
		if(Primitives(PrimitiveIndex)->Tag != UPrimitiveComponent::CurrentTag)
		{
			Primitives(PrimitiveIndex)->Tag = UPrimitiveComponent::CurrentTag;
			if(BoxBoxIntersect(Box,Primitives(PrimitiveIndex)->Bounds.GetBox()))
			{
				OutPrimitives.AddItem(Primitives(PrimitiveIndex));
			}
		}
	}
	if(Children)
	{
		INT	ChildIndices[8];
		INT	NumChildren = FindChildren(Bounds,Box,ChildIndices);
		for(INT ChildIndex = 0;ChildIndex < NumChildren;ChildIndex++)
		{
			FOctreeNodeBounds	ChildBounds(Bounds,ChildIndices[ChildIndex]);
			if(ChildBounds.IsInsideBox(Box))
			{
				Children[ChildIndices[ChildIndex]].GetPrimitives(OutPrimitives);
			}
			else
			{
				Children[ChildIndices[ChildIndex]].GetIntersectingPrimitives(Box,OutPrimitives,Octree,ChildBounds);
			}
		}
	}
}

// Just for testing, this tells you which nodes the box should be in. 
void FOctreeNode::FilterTest(const FBox& TestBox, UBOOL bMulti, TArray<FOctreeNode*> *Nodes, const FOctreeNodeBounds& Bounds)
{
	if(bMulti) // Multi-Node Filter
	{
		if(!Children || Bounds.IsInsideBox(TestBox) )
		{
			Nodes->AddItem(this);
		}
		else
		{
			for(INT i=0; i<8; i++)
			{
				this->Children[i].FilterTest(TestBox, 1, Nodes, FOctreeNodeBounds(Bounds,i));
			}
		}
	}
	else // Single Node Filter
	{
		INT childIx = FindChild(Bounds, TestBox);

		if(!Children || childIx == -1)
		{
			Nodes->AddItem(this);
		}
		else
		{
			INT childIXs[8];
			INT numChildren = FindChildren(Bounds, TestBox, childIXs);
			for(INT i=0; i<numChildren; i++)
			{
				this->Children[childIXs[i]].FilterTest(TestBox, 0, Nodes, FOctreeNodeBounds(Bounds,childIXs[i]));
			}
		}
	}
}

/** Iterate over this node and children, trying to collapse up the tree, up to the point that there are MaxPrimitives in a node.*/
void FOctreeNode::CollapseChildren()
{
	// Only does something if we have children!
	if(Children)
	{
		// First, call Collapse on all children
		// Then see if all child nodes are 'leaf' nodes
		UBOOL bChildrenAllLeafNodes = TRUE;
		for(INT ChildIndex = 0; ChildIndex < 8; ChildIndex++)
		{
			Children[ChildIndex].CollapseChildren();

			if(Children[ChildIndex].Children != NULL)
			{
				bChildrenAllLeafNodes = FALSE;
			}
		}

		// If all children are leaf nodes, we might be able to compact..
		if(bChildrenAllLeafNodes)
		{
			// We now find the set of primitives that are in child nodes, but not in this node
			TArray<UPrimitiveComponent*> NewChildPrimitives;

			// Get all prims from child nodes
			for(INT ChildIndex=0; ChildIndex<8; ChildIndex++)
			{
				for(INT PrimIndex=0; PrimIndex<Children[ChildIndex].Primitives.Num(); PrimIndex++)
				{
					UPrimitiveComponent* PrimComp = Children[ChildIndex].Primitives(PrimIndex);

					// If not in this node already, add to list
					if(!Primitives.ContainsItem(PrimComp))
					{
						NewChildPrimitives.AddUniqueItem( Children[ChildIndex].Primitives(PrimIndex) );
					}
				}
			}

			// If we could just put all primitives into this single node, go ahead and do that.
			if((NewChildPrimitives.Num() + Primitives.Num()) <= MaxPrimitives)
			{
				// Go over each child node
				for(INT ChildIndex=0; ChildIndex<8; ChildIndex++)
				{
					FOctreeNode* ChildNode = &Children[ChildIndex];

					// For each prim in this child node, remove pointer to child node
					for(INT PrimIndex=0; PrimIndex<ChildNode->Primitives.Num(); PrimIndex++)
					{
						ChildNode->Primitives(PrimIndex)->OctreeNodes.RemoveItemSwap(ChildNode);
					}

					// then clear child's prim array
					DEC_MEMORY_STAT_BY(STAT_Octree_Memory, Primitives.Num() * sizeof(UPrimitiveComponent*));
					ChildNode->Primitives.Empty();
				}

				// Can now get rid of all child nodes
				delete[] Children;
				DEC_MEMORY_STAT_BY(STAT_Octree_Memory, 8 * sizeof(FOctreeNode));
				Children = NULL;

				// Add child primitives to this node
				for(INT PrimIndex=0; PrimIndex<NewChildPrimitives.Num(); PrimIndex++)
				{
					UPrimitiveComponent* PrimComp = NewChildPrimitives(PrimIndex);
					check(!Primitives.ContainsItem(PrimComp));
					Primitives.AddItem(PrimComp);
					INC_MEMORY_STAT_BY(STAT_Octree_Memory, sizeof(UPrimitiveComponent*));

					PrimComp->OctreeNodes.AddItem(this);
				}
			}
		}
	}
}

// We have decided to actually add an Actor at this node, so do whatever work needs doing.
/*-----------------------------------------------------------------------------
	Recursive ZERO EXTENT line checker
-----------------------------------------------------------------------------*/
// Returns the INT whose corresponding FLOAT is smallest.
/*-----------------------------------------------------------------------------
	Recursive point (with extent) check
-----------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------
	Recursive radius check
-----------------------------------------------------------------------------*/
void FOctreeNode::ActorRadiusCheck(FPrimitiveOctree* o, const FOctreeNodeBounds& Bounds)
{
	// First, see if this actors box overlaps tthe query point
	// If it doesn't - return straight away.
	//FBox TestBox = FBox(o->ChkStart - o->ChkExtent, o->ChkStart + o->ChkExtent);
	//if( !Box.Intersect(o->ChkBox) )
	//	return;

	for(INT i=0; i<Primitives.Num(); i++)
	{
		UPrimitiveComponent*	TestPrimitive = Primitives(i);

		// Skip if we've already checked this actor.
		if( TestPrimitive->Tag != UPrimitiveComponent::CurrentTag)
		{
			TestPrimitive->Tag = UPrimitiveComponent::CurrentTag;

			AActor* PrimOwner = TestPrimitive->GetOwner();
			if (PrimOwner)
			{
				// Only check the actor once unless forced
				if ( (PrimOwner->OverlapTag != UPrimitiveComponent::CurrentTag) || PrimOwner->ForceReturnComponent(TestPrimitive) )
				{
					if( (TestPrimitive->Bounds.Origin - o->ChkStart).SizeSquared() < o->ChkRadiusSqr )
					{
						// Add to result linked list
						FCheckResult* NewResult = new(*(o->ChkMem))FCheckResult;
						NewResult->Actor		= PrimOwner;
						NewResult->Component	= TestPrimitive;
						NewResult->GetNext()	= o->ChkResult;
						o->ChkResult			= NewResult;
						PrimOwner->OverlapTag = UPrimitiveComponent::CurrentTag;
					}
				}
			}
		}
	}

	// Now traverse children of this node if present.
	if(Children)
	{
		INT childIXs[8];
		INT numChildren = FindChildren(Bounds, o->ChkBox, childIXs);
		for(INT i=0; i<numChildren; i++)
		{
			FOctreeNodeBounds	ChildBounds(Bounds,childIXs[i]);
			this->Children[childIXs[i]].ActorRadiusCheck(o,ChildBounds);
			// JTODO: Should we check TRACE_StopAtAnyHit and bail out early for Encroach check?
		}
	}
}

/**
 * Filters a sphere through the octree nodes finding actors that overlap with
 * the sphere
 *
 * @param Octree the octree being searched
 * @param Bounds the bounds of the node
 * @param Check the precalculated info for this check
 */
void FOctreeNode::ActorRadiusOverlapCheck(FPrimitiveOctree* Octree,
	const FOctreeNodeBounds& Bounds,FRadiusOverlapCheck& Check)
{
	// Test the primitives contained within this node
	for (INT Index = 0; Index < Primitives.Num(); Index++)
	{
		UPrimitiveComponent* TestPrimitive = Primitives(Index);
		// Skip if we've already checked this component
		if (TestPrimitive->Tag != UPrimitiveComponent::CurrentTag)
		{
			TestPrimitive->Tag = UPrimitiveComponent::CurrentTag;
			AActor* PrimOwner = TestPrimitive->GetOwner();
			if (PrimOwner && PrimOwner->OverlapTag != UPrimitiveComponent::CurrentTag)
			{
				// Add this primitive if it overlaps
				if (Check.SphereBoundsTest(TestPrimitive->Bounds))
				{
					FCheckResult* NewResult = new(*(Octree->ChkMem))FCheckResult;
					NewResult->Actor		= PrimOwner;
					NewResult->Component	= TestPrimitive;
					NewResult->GetNext()	= Octree->ChkResult;
					Octree->ChkResult		= NewResult;
					// tag this actor so that we don't check it again
					PrimOwner->OverlapTag = UPrimitiveComponent::CurrentTag;
				}
			}
		}
	}

	// Now traverse children of this node if present.
	if (Children)
	{
		INT ChildIXs[8];
		INT NumChildren = FindChildren(Bounds, Octree->ChkBox, ChildIXs);
		for (INT Index = 0; Index < NumChildren; Index++)
		{
			FOctreeNodeBounds ChildBounds(Bounds,ChildIXs[Index]);
			Children[ChildIXs[Index]].ActorRadiusOverlapCheck(Octree,ChildBounds,Check);
		}
	}
}

/**
 * Filters a sphere through the octree nodes finding actors that overlap with
 * the sphere. Optionally only affects physics objects.
 *
 * @param	Octree				The octree being searched.
 * @param	Bounds				The bounds of the node.
 * @param	Check				The precalculated info for this check.
 * @param	bAllComponents		If FALSE, report only the first component per actor.
 */
void FOctreeNode::ActorOverlapCheck(FPrimitiveOctree* Octree,
	const FOctreeNodeBounds& Bounds,FRadiusOverlapCheck& Check,UBOOL bAllComponents)
{
	// Test the primitives contained within this node
	for (INT Index = 0; Index < Primitives.Num(); Index++)
	{
		UPrimitiveComponent* TestPrimitive = Primitives(Index);
		// Skip if we've already checked this component
		if (TestPrimitive->Tag != UPrimitiveComponent::CurrentTag)
		{
			TestPrimitive->Tag = UPrimitiveComponent::CurrentTag;
			AActor* PrimOwner = TestPrimitive->GetOwner();
			if (PrimOwner && PrimOwner != Octree->ChkActor)
			{
				// If CollideActors is false, or we have an owner with bCollideActors == false, do not return this Actor.
				if (TestPrimitive->CollideActors && PrimOwner->bCollideActors)
				{
					// If all components have not been requested, only check the actor.
					if (bAllComponents || PrimOwner->OverlapTag != UPrimitiveComponent::CurrentTag)
					{
                        // Add this primitive if it overlaps
						if (Check.SphereBoundsTest(TestPrimitive->Bounds))
						{
							FCheckResult* NewResult = new(*(Octree->ChkMem))FCheckResult;
							NewResult->Actor		= PrimOwner;
							NewResult->Component	= TestPrimitive;
							NewResult->GetNext()	= Octree->ChkResult;
							Octree->ChkResult		= NewResult;
							PrimOwner->OverlapTag = UPrimitiveComponent::CurrentTag;
						}
					}
				}
			}
		}
	}

	// Now traverse children of this node if present.
	if (Children)
	{
		INT childIXs[8];
		INT numChildren = FindChildren(Bounds, Octree->ChkBox, childIXs);
		for(INT i=0; i<numChildren; i++)
		{
			Children[childIXs[i]].ActorOverlapCheck(Octree,FOctreeNodeBounds(Bounds,childIXs[i]),Check,bAllComponents);
		}
	}

}

/**
 * Finds all pawns that are touched by a sphere (point + radius).
 *
 * @param	Octree				The octree being searched.
 * @param	Bounds				The bounds of the node.
 * @param	Check				The precalculated info for this check.
 */
void FOctreeNode::PawnOverlapCheck(FPrimitiveOctree* Octree,const FOctreeNodeBounds& Bounds, FRadiusOverlapCheck& Check)
{
	// Test the primitives contained within this node
	for (INT Index = 0; Index < Primitives.Num(); Index++)
	{
		UPrimitiveComponent* TestPrimitive = Primitives(Index);
		// Skip if we've already checked this component
		if (TestPrimitive->Tag != UPrimitiveComponent::CurrentTag)
		{
			TestPrimitive->Tag = UPrimitiveComponent::CurrentTag;
			AActor* PrimOwner = TestPrimitive->GetOwner();
			if (PrimOwner && PrimOwner != Octree->ChkActor && PrimOwner->GetAPawn())
			{
				// If CollideActors is false, or we have an owner with bCollideActors == false, do not return this Actor.
				if (TestPrimitive->CollideActors && PrimOwner->bCollideActors)
				{
					// If all components have not been requested, only check the actor.
					if (PrimOwner->OverlapTag != UPrimitiveComponent::CurrentTag)
					{
						// Add this primitive if it overlaps
						if (Check.SphereBoundsTest(TestPrimitive->Bounds))
						{
							FCheckResult* NewResult = new(*(Octree->ChkMem))FCheckResult;
							NewResult->Actor		= PrimOwner;
							NewResult->Component	= TestPrimitive;
							NewResult->GetNext()	= Octree->ChkResult;
							Octree->ChkResult		= NewResult;
							PrimOwner->OverlapTag = UPrimitiveComponent::CurrentTag;
						}
					}
				}
			}
		}
	}

	// Now traverse children of this node if present.
	if (Children)
	{
		INT childIXs[8];
		INT numChildren = FindChildren(Bounds, Octree->ChkBox, childIXs);
		for(INT i=0; i<numChildren; i++)
		{
			Children[childIXs[i]].PawnOverlapCheck(Octree,FOctreeNodeBounds(Bounds,childIXs[i]),Check);
		}
	}

}

/**
 * Finds all actors that are touched by a sphere (point + radius) and pass chkActor->WantsOverlapCheckWith().
 *
 * @param	Octree				The octree being searched.
 * @param	Bounds				The bounds of the node.
 * @param	Check				The precalculated info for this check.
 */
void FOctreeNode::RestrictedOverlapCheck(FPrimitiveOctree* Octree,const FOctreeNodeBounds& Bounds, FRadiusOverlapCheck& Check)
{
	// Test the primitives contained within this node
	for (INT Index = 0; Index < Primitives.Num(); Index++)
	{
		UPrimitiveComponent* TestPrimitive = Primitives(Index);
		// Skip if we've already checked this component
		if (TestPrimitive->Tag != UPrimitiveComponent::CurrentTag)
		{
			TestPrimitive->Tag = UPrimitiveComponent::CurrentTag;
			AActor* PrimOwner = TestPrimitive->GetOwner();
			if (PrimOwner && PrimOwner != Octree->ChkActor && Octree->ChkActor->WantsOverlapCheckWith(PrimOwner) )
			{
				// If CollideActors is false, or we have an owner with bCollideActors == false, do not return this Actor.
				if (TestPrimitive->CollideActors && PrimOwner->bCollideActors)
				{
					// If all components have not been requested, only check the actor.
					if (PrimOwner->OverlapTag != UPrimitiveComponent::CurrentTag)
					{
						// Add this primitive if it overlaps
						if (Check.SphereBoundsTest(TestPrimitive->Bounds))
						{
							FCheckResult* NewResult = new(*(Octree->ChkMem))FCheckResult;
							NewResult->Actor		= PrimOwner;
							NewResult->Component	= TestPrimitive;
							NewResult->GetNext()	= Octree->ChkResult;
							Octree->ChkResult		= NewResult;
							PrimOwner->OverlapTag = UPrimitiveComponent::CurrentTag;
						}
					}
				}
			}
		}
	}

	// Now traverse children of this node if present.
	if (Children)
	{
		INT childIXs[8];
		INT numChildren = FindChildren(Bounds, Octree->ChkBox, childIXs);
		for(INT i=0; i<numChildren; i++)
		{
			Children[childIXs[i]].RestrictedOverlapCheck(Octree,FOctreeNodeBounds(Bounds,childIXs[i]),Check);
		}
	}

}

/*-----------------------------------------------------------------------------
	Debug drawing function
-----------------------------------------------------------------------------*/


void FOctreeNode::Draw(FPrimitiveDrawInterface* PDI, FColor DrawColor, UBOOL bAndChildren, const FOctreeNodeBounds& Bounds)
{
	// Draw this node
	DrawWireBox(PDI,Bounds.GetBox(),DrawColor,SDPG_World);

	// And draw children, if desired.
	if(Children && bAndChildren)
	{
		for(INT i=0; i<8; i++)
		{
			this->Children[i].Draw( PDI, DrawColor, bAndChildren, FOctreeNodeBounds(Bounds,i));
		}
	}
}

///////////////////////////////////////////// TREE ////////////////////////////////////////////////

//
// Constructor
//
//
// Destructor
//
//
//	Tick
//
void FPrimitiveOctree::Tick()
{
	// Draw entire Octree.
	if(bShowOctree)
	{
		RootNode->Draw(GWorld->LineBatcher,FColor(0,255,255),1,RootNodeBounds);
	}
}

//
//	AddPrimitive
//
//
//	RemovePrimitive
//
//
//	ActorLineCheck
//
//
//	ActorPointCheck
//
//
//	ActorRadiusCheck
//
FCheckResult* FPrimitiveOctree::ActorRadiusCheck(FMemStack& Mem, 
												 const FVector& Location, 
												 FLOAT Radius,
												 UBOOL bUseOverlap)
{
	INC_DWORD_STAT(STAT_RadiusCheckCount);
	SCOPE_CYCLE_COUNTER(STAT_RadiusCheckTime);

	// Fill in temporary data.
	UPrimitiveComponent::CurrentTag++;
	ChkResult = NULL;

	ChkMem = &Mem;
	ChkBox = FBox(Location - FVector(Radius, Radius, Radius), Location + FVector(Radius, Radius, Radius));
	//@todo joeg -- remove this if once the overlap is the used everywhere
	if (bUseOverlap == FALSE)
	{
		ChkStart = Location;
		ChkRadiusSqr = Radius * Radius;

		RootNode->ActorRadiusCheck(this, RootNodeBounds);
	}
	else
	{
		// Build the precalculated info
		FRadiusOverlapCheck CheckInfo(Location,Radius);
		// Recursively search the tree
		RootNode->ActorRadiusOverlapCheck(this,RootNodeBounds,CheckInfo);
	}

	return ChkResult;
}

//
//	ActorEncroachmentCheck
//
/**
 * Finds all actors that are touched by a sphere (point + radius).
 *
 * @param	Mem			The mem stack to allocate results from.
 * @param	Actor		The actor to ignore overlaps with.
 * @param	Location	The center of the sphere.
 * @param	Radius		The size of the sphere to check for overlaps with.
 */
FCheckResult* FPrimitiveOctree::ActorOverlapCheck(FMemStack& Mem,AActor* Actor,
	const FVector& Location,FLOAT Radius)
{
	SCOPE_CYCLE_COUNTER(STAT_OverlapCheckTime);

	UPrimitiveComponent::CurrentTag++;
	ChkResult	= NULL;

	ChkBox = FBox(Location - FVector(Radius, Radius, Radius), Location + FVector(Radius, Radius, Radius));
	ChkActor	= Actor;
	ChkMem		= &Mem;

	// Build the precalculated info
	FRadiusOverlapCheck CheckInfo(Location,Radius);
	RootNode->ActorOverlapCheck(this, RootNodeBounds, CheckInfo, FALSE);

	return ChkResult;
}

/**
 * Finds all actors that are touched by a sphere (point + radius).
 *
 * @param	Mem			The mem stack to allocate results from.
 * @param	Actor		The actor to ignore overlaps with.
 * @param	Location	The center of the sphere.
 * @param	Radius		The size of the sphere to check for overlaps with.
 * @param	TraceFlags	Options for the trace.
 */
FCheckResult* FPrimitiveOctree::ActorOverlapCheck(FMemStack& Mem,AActor* Actor,
	const FVector& Location,FLOAT Radius,DWORD TraceFlags)
{
	SCOPE_CYCLE_COUNTER(STAT_OverlapCheckTime);

	UPrimitiveComponent::CurrentTag++;
	ChkResult	= NULL;

	ChkBox = FBox(Location - FVector(Radius, Radius, Radius), Location + FVector(Radius, Radius, Radius));
	ChkActor	= Actor;
	ChkMem		= &Mem;

	// Build the precalculated info
	FRadiusOverlapCheck CheckInfo(Location,Radius);
	RootNode->ActorOverlapCheck(this, RootNodeBounds, CheckInfo, TraceFlags&TRACE_AllComponents);

	return ChkResult;
}

/**
 * Finds all pawns that are touched by a sphere (point + radius).
 *
 * @param	Mem			The mem stack to allocate results from.
 * @param	Actor		The actor to ignore overlaps with.
 * @param	Location	The center of the sphere.
 * @param	Radius		The size of the sphere to check for overlaps with.
 */
FCheckResult* FPrimitiveOctree::PawnOverlapCheck(FMemStack& Mem, AActor* Actor, const FVector& Location, FLOAT Radius)
{
	SCOPE_CYCLE_COUNTER(STAT_OverlapCheckTime);

	UPrimitiveComponent::CurrentTag++;
	ChkResult	= NULL;

	ChkBox = FBox(Location - FVector(Radius, Radius, Radius), Location + FVector(Radius, Radius, Radius));
	ChkActor	= Actor;
	ChkMem		= &Mem;

	// Build the precalculated info
	FRadiusOverlapCheck CheckInfo(Location,Radius);
	RootNode->PawnOverlapCheck(this, RootNodeBounds, CheckInfo);

	return ChkResult;
}

/**
 * Finds all actors that are touched by a sphere (point + radius) and pass Actor->WantsOverlapCheckWith().
 *
 * @param	Mem			The mem stack to allocate results from.
 * @param	Actor		The actor to ignore overlaps with.
 * @param	Location	The center of the sphere.
 * @param	Radius		The size of the sphere to check for overlaps with.
 */
FCheckResult* FPrimitiveOctree::RestrictedOverlapCheck(FMemStack& Mem, AActor* Actor, const FVector& Location, FLOAT Radius)
{
	SCOPE_CYCLE_COUNTER(STAT_OverlapCheckTime);

	UPrimitiveComponent::CurrentTag++;
	ChkResult	= NULL;

	ChkBox = FBox(Location - FVector(Radius, Radius, Radius), Location + FVector(Radius, Radius, Radius));
	ChkActor	= Actor;
	ChkMem		= &Mem;

	// Build the precalculated info
	FRadiusOverlapCheck CheckInfo(Location,Radius);
	RootNode->RestrictedOverlapCheck(this, RootNodeBounds, CheckInfo);

	return ChkResult;
}
/**
 * Retrieves all primitives in hash.
 *
 * @param	Primitives [out]	Array primitives are being added to
 */
void FPrimitiveOctree::GetPrimitives(TArray<UPrimitiveComponent*>& Primitives) const
{
	UPrimitiveComponent::CurrentTag++;
	RootNode->GetPrimitives(Primitives);
}

/** Try and remove empty/nearly empty nodes.  */
void FPrimitiveOctree::CollapseTreeChildren()
{
	RootNode->CollapseChildren();
}

//
//	FPrimitiveOctree::GetIntersectingPrimitives - Returns the primitives contained by the given bounding box.
//

void FPrimitiveOctree::GetIntersectingPrimitives(const FBox& Box,TArray<UPrimitiveComponent*>& Primitives)
{
	UPrimitiveComponent::CurrentTag++;
	RootNode->GetIntersectingPrimitives(Box,Primitives,this,RootNodeBounds);
}

static void GetNodeChildren(FOctreeNode *Parent, TArray<FOctreeNode*> &Kids)
{
	if (Parent != NULL &&
		Parent->Children != NULL)
	{
		for (INT ChildIdx = 0; ChildIdx < 8; ChildIdx++)
		{
			GetNodeChildren(&Parent->Children[ChildIdx],Kids);
			Kids.AddItem(&Parent->Children[ChildIdx]);
		}
	}
}

//
//	FPrimitiveOctree::Exec
//

static void AddToHisto(TArray<INT>& Histo, INT Data)
{
	if(Histo.Num() <= Data)
	{
		Histo.AddZeroed((Data - Histo.Num()) + 1);
	}

	Histo(Data) += 1;
}

static void PrintHisto(const TArray<INT>& Histo, FOutputDevice& Ar)
{
	for(INT ItemIdx=0; ItemIdx<Histo.Num(); ItemIdx++)
	{
		if(Histo(ItemIdx) > 0)
		{
			Ar.Logf(TEXT("%d: %d"), ItemIdx, Histo(ItemIdx));
		}
	}
}

UBOOL FPrimitiveOctree::Exec(const TCHAR* Cmd,FOutputDevice& Ar)
{
	if(ParseCommand(&Cmd,TEXT("SHOWOCTREE")))
	{
		bShowOctree = !bShowOctree;
		return TRUE;
	}
	else if (ParseCommand(&Cmd,TEXT("ANALYZEOCTREE")))
	{
		const UBOOL bVerbose = (ParseToken(Cmd, 0) == TEXT("VERBOSE"));

		UPrimitiveComponent::CurrentTag++;

		TArray<FOctreeNode*> Nodes;
		GetNodeChildren(RootNode,Nodes);
		Ar.Logf(TEXT("-------ANALYZEOCTREE------------"));
		INT PrimitiveCnt = 0, CollidingPrimitiveCnt = 0, EmptyNodes = 0;
		TArray<INT> PrimHisto;
		INT NumNodesWithOnePrimitive = 0;
		INT NumNodesWithTwoPrimitives = 0;
		TArray<INT> SlackHisto;
		INT PrimArraySlack = 0;

		for (INT Idx = 0; Idx < Nodes.Num(); Idx++)
		{
			if (Nodes(Idx)->Primitives.Num() == 0)
			{
				EmptyNodes++;
			}
			else
			{
				const INT NumPrimInNode = Nodes(Idx)->Primitives.Num();
				if( NumPrimInNode == 1 )
				{
					NumNodesWithOnePrimitive++;
				}
				else if( NumPrimInNode == 2 )
				{
					NumNodesWithTwoPrimitives++;
				}

				AddToHisto(PrimHisto, NumPrimInNode);

				// Count array slack (in bytes)
				const INT SlackMem = (Nodes(Idx)->Primitives.GetSlack() * sizeof(UPrimitiveComponent*));
				PrimArraySlack += SlackMem;
				AddToHisto(SlackHisto, SlackMem);

				INT NodeCollidingPrimitiveCnt = 0;
				for (INT PrimIdx = 0; PrimIdx < Nodes(Idx)->Primitives.Num(); PrimIdx++)
				{
					UPrimitiveComponent* Prim = Nodes(Idx)->Primitives(PrimIdx);
					const UBOOL bPrimCollides = Prim->ShouldCollide();

					// If this is the first time we have come across this primitive - add it to prim totals
					if(Prim->Tag != UPrimitiveComponent::CurrentTag)
					{
						Prim->Tag = UPrimitiveComponent::CurrentTag; // Use tag to indicate we have already seen it

						PrimitiveCnt++; // Total prim count

						if(bPrimCollides)
						{
							CollidingPrimitiveCnt++; // colliding prim count
						}
					}

					if(bPrimCollides)
					{
						NodeCollidingPrimitiveCnt++;
					}

					if(bVerbose)
					{
						Ar.Logf(TEXT("Node %4d: Primitive: %s"),Idx,*(Nodes(Idx)->Primitives(PrimIdx)->GetFullName()));
					}
				}

				if(bVerbose)
				{
					const FLOAT NodeCollidingPrimitiveRatio = 1.f - ((Nodes(Idx)->Primitives.Num()-NodeCollidingPrimitiveCnt)/(FLOAT)Nodes(Idx)->Primitives.Num());
					Ar.Logf(TEXT("Node %4d: %2d Primitives, %2d Colliding Primitives [%2.1f%%]"),Idx,Nodes(Idx)->Primitives.Num(),NodeCollidingPrimitiveCnt,NodeCollidingPrimitiveRatio*100.f);
				}
			}
		}

#if STATS
		// read octree mem stat
		const DWORD OctreeMemStat = GStatManager.GetStatValueDWORD(STAT_Octree_Memory);
#endif
		Ar.Logf(TEXT("-------------------"));
		Ar.Logf(TEXT("%d Total Nodes, %d Empty Nodes, %d Nodes With One Primitive, %d Nodes With Two Primitives"),Nodes.Num(),EmptyNodes, NumNodesWithOnePrimitive, NumNodesWithTwoPrimitives );
		Ar.Logf(TEXT("%d Total Primitives, %d Total Colliding Primitives"),PrimitiveCnt,CollidingPrimitiveCnt);
#if STATS
		Ar.Logf(TEXT("%d Octree Mem Stat"), OctreeMemStat);
#endif
		Ar.Logf(TEXT("%d Primitive Array Slack (bytes)"), PrimArraySlack);
		Ar.Logf(TEXT("-------------------"));
		Ar.Logf(TEXT("PRIMITIVES"));
		PrintHisto(PrimHisto,Ar);
		Ar.Logf(TEXT("-------------------"));
		Ar.Logf(TEXT("SLACK"));
		PrintHisto(SlackHisto,Ar);
		Ar.Logf(TEXT("-------------------"));

		return TRUE;
	}
	else if (ParseCommand(&Cmd,TEXT("SHRINKOCTREE")))
	{
		DOUBLE Start = appSeconds();
		TArray<FOctreeNode*> Nodes;
		GetNodeChildren(RootNode,Nodes);
		for (INT Idx = 0; Idx < Nodes.Num(); Idx++)
		{
			Nodes(Idx)->Primitives.Shrink();
		}
		debugf(TEXT("Shrink Octree Slack: Took %f ms"), 1000.f * (appSeconds() - Start));
		return TRUE;
	}
	else if (ParseCommand(&Cmd,TEXT("COLLAPSEOCTREE")))
	{
		DOUBLE Start = appSeconds();
		CollapseTreeChildren();
		debugf(TEXT("CollapseTreeChildren: Took %f ms"), 1000.f * (appSeconds() - Start));
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
