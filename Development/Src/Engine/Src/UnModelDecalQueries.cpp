#include "EnginePrivate.h"

/**
 * Update passed in array with list of nodes intersecting box.
 *
 * @warning: this is an approximation and may result in false positives
 *
 * @param			Box						Box to filter down the BSP
 * @param	[out]	OutNodeIndices			Node indices that fall into box
 * @param	[out]	OutComponentIndices		Component indices associated with nodes
 */
void UModel::GetBoxIntersectingNodesAndComponents( const FBox& Box, TArray<INT>& OutNodeIndices, TArray<INT>& OutComponentIndices  ) const
{
	if ( Nodes.Num() == 0 )
	{
		return;
	}

	INT*	iNodes	= new INT[Nodes.Num()];
	INT		Index	= 0;
	iNodes[0]		= 0;

	const FVector Origin = Box.GetCenter();
	const FVector Extent = Box.GetExtent();

	// Avoid recursion by operating on a stack, iterating while there is work left to do.
	while( Index >= 0 )
	{
		// Pick node from stack.
		INT iNode		= iNodes[Index--];

		// Check distance...
		const FBspNode& Node= Nodes(iNode);
		FLOAT PushOut		= FBoxPushOut(Node.Plane,Extent);
		FLOAT Distance		= Node.Plane.PlaneDot(Origin);
		// ... and keep track whether it's in front or behind.
		UBOOL bIsFront		= FALSE;
		UBOOL bIsBack		= FALSE;

		// Check whether node is behind.
		if( Distance < +PushOut )
		{
			if( Node.iBack != INDEX_NONE )
			{
				iNodes[++Index] = Node.iBack;
			}
			bIsBack = TRUE;
		}

		// Check whether node is in front.
		if( Distance > -PushOut )
		{
			if( Node.iFront != INDEX_NONE )
			{
				iNodes[++Index] = Node.iFront;
			}
			bIsFront = TRUE;
		}

		// If it's both in front and behind it means it's intersecting.
		if( bIsFront && bIsBack )
		{
			// Handle coplanar nodes.
			if( Node.iPlane != INDEX_NONE )
			{
				iNodes[++Index] = Node.iPlane;
			}

			// Check poly against box, if intersect or contains, add node.
			if( IsNodeBBIntersectingBox( Node, Box ) )
			{
				OutNodeIndices.AddItem( iNode );
				OutComponentIndices.AddUniqueItem( Node.ComponentIndex );
			}
		}
	}

	delete [] iNodes;
}

/**
 * Returns whether bounding box of polygon associated with passed in node intersects passed in box.
 *
 * @param	Node	Node to check
 * @param	Box		Box to check node against
 * @return	TRUE if node polygon intersects box or is entirely contained, FALSE otherwise
 */
UBOOL UModel::IsNodeBBIntersectingBox( const FBspNode& Node, const FBox& Box ) const
{
	// Create node bounding box.
	FBox NodeBB;
	GetNodeBoundingBox( Node, NodeBB );

	// Return whether node BB intersects vertex BB.
	return Box.Intersect( NodeBB );
}

/**
 * Creates a bounding box for the passed in node
 *
 * @param	Node	Node to create a bounding box for
 * @param	OutBox	The created box
 */
void UModel::GetNodeBoundingBox( const FBspNode& Node, FBox& OutBox ) const
{
	OutBox.Init();
	const INT FirstVertexIndex = Node.iVertPool;
	for( INT VertexIndex=0; VertexIndex<Node.NumVertices; VertexIndex++ )
	{
		const FVert&	ModelVert	= Verts( FirstVertexIndex + VertexIndex );
		const FVector	Vertex		= Points( ModelVert.pVertex );
		OutBox += Vertex;
	}
}
