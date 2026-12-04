
#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "../../UnrealEd/Inc/Editor.h"
#include "../../UnrealEd/Inc/RetailEditorModes.h"
#include "../Inc/RetailGeometryMode.h"

namespace UE3::RetailUnrealEd
{
#else
#include "EditorPrivate.h"
#endif

/**
 * FGeomBase
 */

FGeomBase::FGeomBase()
{
	SelectionIndex = INDEX_NONE;
	Normal = FVector(0,0,0);
	ParentObjectIndex = INDEX_NONE;
	SelStrength = 1.0f;
}

FGeomBase::~FGeomBase()
{
}

void FGeomBase::Select( UBOOL InSelect )
{
	if( InSelect )
	{
		SelectionIndex = GetParentObject()->GetNewSelectionIndex();
		SelStrength = 1.f;
	}
	else
	{
		SelectionIndex = INDEX_NONE;
		SelStrength = 0.f;
	}

	if( IsSelected() )
	{
		GEditorModeTools().PivotLocation = GEditorModeTools().SnappedLocation = GetWidgetLocation();
	}

	GetParentObject()->bSelectionOrderDirty = 1;

	// Apply soft selection

	FEdModeGeometry* mode = GetActiveGeometryMode();
	mode->SoftSelect();
}

FVector FGeomBase::GetWidgetLocation()
{
	return FVector(0,0,0);
}

class FGeomObject* FGeomBase::GetParentObject()
{
	check( ParentObjectIndex > INDEX_NONE );

	FEdModeGeometry* mode = GetActiveGeometryMode();
	return &(mode->GeomObjects( ParentObjectIndex ));
}

/**
 * FGeomVertex
 */

FGeomVertex::FGeomVertex()
{
	X = Y = Z = 0;
	ParentObjectIndex = INDEX_NONE;
}

FGeomVertex::~FGeomVertex()
{
	ActualVertexIndices.Empty();
}

FVector FGeomVertex::GetWidgetLocation()
{
	return GetParentObject()->GetActualBrush()->LocalToWorld().TransformFVector( *this );
}

FVector FGeomVertex::GetMidPoint()
{
	return *this;
}

FVector* FGeomVertex::GetActualVertex( FPolyVertexIndex& InPVI )
{
	return &(GetParentObject()->GetActualBrush()->Brush->Polys->Element( InPVI.PolyIndex ).Vertices( InPVI.VertexIndex ));
}

/**
 * FGeomEdge
 */

FGeomEdge::FGeomEdge()
{
	ParentObjectIndex = INDEX_NONE;
	VertexIndices[0] = INDEX_NONE;
	VertexIndices[1] = INDEX_NONE;
}

FGeomEdge::~FGeomEdge()
{
	ParentPolyIndices.Empty();
}

UBOOL FGeomEdge::IsSame( FGeomEdge* InEdge )
{
	return (( VertexIndices[0] == InEdge->VertexIndices[0] && VertexIndices[1] == InEdge->VertexIndices[1] ) || ( VertexIndices[0] == InEdge->VertexIndices[1] && VertexIndices[1] == InEdge->VertexIndices[0] ));
}

FVector FGeomEdge::GetWidgetLocation()
{
	FVector dir = (GetParentObject()->VertexPool( VertexIndices[1] ) - GetParentObject()->VertexPool( VertexIndices[0] ));
	FLOAT dist = dir.Size() / 2;
	dir.Normalize();
	FVector loc = GetParentObject()->VertexPool( VertexIndices[0] ) + (dir * dist);
	return GetParentObject()->GetActualBrush()->LocalToWorld().TransformFVector( loc );
}

FVector FGeomEdge::GetMidPoint()
{
	FGeomVertex* wk0 = &(GetParentObject()->VertexPool( VertexIndices[0] )),
		*wk1 = &(GetParentObject()->VertexPool( VertexIndices[1] ));

	FVector v0( wk0->X, wk0->Y, wk0->Z ),
		v1( wk1->X, wk1->Y, wk1->Z );

	return (v0 + v1) / 2;
}

/**
 * FGeomPoly
 */

FGeomPoly::FGeomPoly()
{
	ParentObjectIndex = INDEX_NONE;
}

FGeomPoly::~FGeomPoly()
{
}

FVector FGeomPoly::GetWidgetLocation()
{
	FVector Wk;
	for( INT v = 0 ; v < GetActualPoly()->Vertices.Num() ; ++v )
	{
		Wk += GetActualPoly()->Vertices(v);
	}

	return GetParentObject()->GetActualBrush()->LocalToWorld().TransformFVector( Wk / GetActualPoly()->Vertices.Num() );
}

FVector FGeomPoly::GetMidPoint()
{
	FVector Wk(0,0,0);
	INT Count = 0;

	for( INT e = 0 ; e < EdgeIndices.Num() ; ++e )
	{
		FGeomEdge* ge = &GetParentObject()->EdgePool( EdgeIndices(e) );
		Wk += GetParentObject()->VertexPool( ge->VertexIndices[0] );
		Count++;
		Wk += GetParentObject()->VertexPool( ge->VertexIndices[1] );
		Count++;
	}

	return Wk / Count;
}

FPoly* FGeomPoly::GetActualPoly()
{
	return &(GetParentObject()->GetActualBrush()->Brush->Polys->Element(ActualPolyIndex));
}

/**
 * FGeomObject
 */

FGeomObject::FGeomObject()
{
	ActualBrush = NULL;
	bSelectionOrderDirty = 1;
	LastSelectionIndex = INDEX_NONE;
}

FGeomObject::~FGeomObject()
{
	SelectionOrder.Empty();
}

FVector FGeomObject::GetWidgetLocation()
{
	return GetActualBrush()->Location;
}

INT FGeomObject::AddVertexToPool( INT InObjectIndex, INT InParentPolyIndex, INT InPolyIndex, INT InVertexIndex )
{
	FGeomVertex* gv = NULL;
	FVector CmpVtx = GetActualBrush()->Brush->Polys->Element( InPolyIndex ).Vertices( InVertexIndex );

	// See if the vertex is already in the pool
	for( INT x = 0 ; x < VertexPool.Num() ; ++x )
	{
		if( FPointsAreNear( VertexPool(x), CmpVtx, THRESH_POINTS_ARE_NEAR ) )
		{
			gv = &VertexPool(x);
			gv->ActualVertexIndices.AddUniqueItem( FPolyVertexIndex( InPolyIndex, InVertexIndex ) );
			gv->ParentPolyIndices.AddUniqueItem( InParentPolyIndex );
			return x;
		}
	}

	// If not, add it...
	if( gv == NULL )
	{
		new( VertexPool )FGeomVertex();
		gv = &VertexPool( VertexPool.Num()-1 );
		*gv = CmpVtx;
	}

	gv->ActualVertexIndices.AddUniqueItem( FPolyVertexIndex( InPolyIndex, InVertexIndex ) );
	gv->ParentObjectIndex = InObjectIndex;
	gv->ParentPolyIndices.AddUniqueItem( InParentPolyIndex );

	return VertexPool.Num()-1;
}

INT FGeomObject::AddEdgeToPool( FGeomPoly* InPoly, INT InParentPolyIndex, INT InVectorIdxA, INT InVectorIdxB )
{
	int idx0 = AddVertexToPool( InPoly->ParentObjectIndex, InParentPolyIndex, InPoly->ActualPolyIndex, InVectorIdxA );
	int idx1 = AddVertexToPool( InPoly->ParentObjectIndex, InParentPolyIndex, InPoly->ActualPolyIndex, InVectorIdxB );

	// See if the edge is already in the pool.  If so, leave.
	FGeomEdge* ge = NULL;
	for( INT e = 0 ; e < EdgePool.Num() ; ++e )
	{
		if( EdgePool(e).VertexIndices[0] == idx0 && EdgePool(e).VertexIndices[1] == idx1 )
		{
			EdgePool(e).ParentPolyIndices.AddItem( InPoly->GetParentObject()->PolyPool.FindItemIndex( *InPoly ) );
			return e;
		}
	}

	// Add a new edge to the pool and set it up.
	new( EdgePool )FGeomEdge();
	ge = &EdgePool( EdgePool.Num()-1 );

	ge->VertexIndices[0] = idx0;
	ge->VertexIndices[1] = idx1;

	ge->ParentPolyIndices.AddItem( InPoly->GetParentObject()->PolyPool.FindItemIndex( *InPoly ) );
	ge->ParentObjectIndex = InPoly->ParentObjectIndex;

	return EdgePool.Num()-1;
}

/**
 * Removes all geometry data and reconstructs it from the source brushes.
 */

void FGeomObject::GetFromSource()
{
	PolyPool.Empty();
	EdgePool.Empty();
	VertexPool.Empty();

	for( INT p = 0 ; p < GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
	{
		FPoly* poly = &(GetActualBrush()->Brush->Polys->Element(p));

		new( PolyPool )FGeomPoly();
		FGeomPoly* gp = &PolyPool( PolyPool.Num()-1 );
		gp->ParentObjectIndex = GetObjectIndex();
		gp->ActualPolyIndex = p;

		for( int v = 1 ; v <= poly->Vertices.Num() ; ++v )
		{
			int idx = (v == poly->Vertices.Num()) ? 0 : v,
				previdx = v-1;

			INT eidx = AddEdgeToPool( gp, PolyPool.Num()-1, previdx, idx );
			gp->EdgeIndices.AddItem( eidx );
		}
	}

	ComputeData();
}

INT FGeomObject::GetObjectIndex()
{
	FEdModeGeometry* mode = GetActiveGeometryMode();

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		if( &mode->GeomObjects(o) == this )
		{
			return o;
		}
	}

	check(0);	// Should never happen
	return INDEX_NONE;
}

/**
 * Sends the vertex data that we have back to the source vertices.
 */

void FGeomObject::SendToSource()
{
	for( INT v = 0 ; v < VertexPool.Num() ; ++v )
	{
		FGeomVertex* gv = &VertexPool(v);

		for( INT x = 0 ; x < gv->ActualVertexIndices.Num() ; ++x )
		{
			FVector* vtx = gv->GetActualVertex( gv->ActualVertexIndices(x) );
			vtx->X = gv->X;
			vtx->Y = gv->Y;
			vtx->Z = gv->Z;
		}
	}
}

/**
 * Finalizes the source geometry by checking for invalid polygons,
 * updating components, etc. - anything that needs to be done
 * before the engine will accept the resulting brushes/polygons
 * as valid.
 */

UBOOL FGeomObject::FinalizeSourceData()
{
	FEdModeGeometry* mode = GetActiveGeometryMode();
	UBOOL Ret = 0;

	for( INT p = 0 ; p < GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
	{
		FPoly* Poly = &(GetActualBrush()->Brush->Polys->Element(p));
		Poly->iLink = p;
		INT SaveNumVertices = Poly->Vertices.Num();

		if( !Poly->IsCoplanar() )
		{
			// If the polygon is no longer coplanar, break it up into seperate triangles.

			FPoly WkPoly = *Poly;
			GetActualBrush()->Brush->Polys->Element.Remove( p );
			TArray<FPoly> Triangles;
			WkPoly.Triangulate(GetActualBrush(), Triangles);
			GetActualBrush()->Brush->Polys->Element.Append(Triangles);
			p = -1;
			Ret = 1;
		}
		else
		{
			INT FixResult = Poly->Fix();
			if( FixResult != SaveNumVertices )
			{
				// If the polygon collapses after running "Fix" against it, it needs to be
				// removed from the brushes polygon list.

				if( FixResult == 0 )
				{
					GetActualBrush()->Brush->Polys->Element.Remove( p );
				}

				p = -1;
				Ret = 1;
			}
			else
			{
				// If we get here, the polygon is valid and needs to be kept.  Finalize its internals.

				Poly->Finalize(GetActualBrush(),1);
			}
		}
	}

	GetActualBrush()->ForceUpdateComponents(FALSE, FALSE);

	return Ret;
}

/**
 * Recomputes data specific to the geometry data (i.e. normals, mid points, etc)
 */

void FGeomObject::ComputeData()
{
	INT Count;
	FVector Wk;

	// Polygons

	FGeomPoly* poly;
	for( INT p = 0 ; p < PolyPool.Num() ; ++p )
	{
		poly = &PolyPool(p);

		poly->Normal = poly->GetActualPoly()->Normal;
		poly->Mid = poly->GetMidPoint();

	}

	// Vertices (= average normal of all the polygons that touch it)

	FGeomVertex* gv;
	for( INT v = 0 ; v < VertexPool.Num() ; ++v )
	{
		gv = &VertexPool(v);
		Count = 0;
		Wk = FVector(0,0,0);

		for( INT e = 0 ; e < EdgePool.Num() ; ++e )
		{
			FGeomEdge* ge = &EdgePool(e);

			FGeomVertex *v0 = &VertexPool( ge->VertexIndices[0] ),
				*v1 = &VertexPool( ge->VertexIndices[1] );

			if( gv == v0 || gv == v1 )
			{
				for( INT p = 0 ; p < ge->ParentPolyIndices.Num() ; ++ p )
				{
					FGeomPoly* poly = &PolyPool( ge->ParentPolyIndices(p) );

					Wk += poly->Normal;
					Count++;
				}
			}
		}

		gv->Normal = Wk / Count;
		gv->Mid = gv->GetMidPoint();
	}

	// Edges (= average normal of all the polygons that touch it)

	FGeomEdge* ge;
	for( INT e = 0 ; e < EdgePool.Num() ; ++e )
	{
		ge = &EdgePool(e);
		Count = 0;
		Wk = FVector(0,0,0);

		for( INT e2 = 0 ; e2 < EdgePool.Num() ; ++e2 )
		{
			FGeomEdge* ge2 = &EdgePool(e2);

			if( ge->IsSame( ge2 ) )
			{
				for( INT p = 0 ; p < ge2->ParentPolyIndices.Num(); ++p )
				{
					FGeomPoly* gp = &PolyPool( ge2->ParentPolyIndices(p) );

					Wk += gp->GetActualPoly()->Normal;
					Count++;

				}
			}
		}

		ge->Normal = Wk / Count;
		ge->Mid = ge->GetMidPoint();
	}
}

void FGeomObject::ClearData()
{
	EdgePool.Empty();
	VertexPool.Empty();
}

FVector FGeomObject::GetMidPoint()
{
	return GetActualBrush()->Location;
}

INT FGeomObject::GetNewSelectionIndex()
{
	LastSelectionIndex++;
	return LastSelectionIndex;
}

void FGeomObject::SelectNone()
{
	Select( 0 );

	for( int i = 0 ; i < EdgePool.Num() ; ++i )
	{
		EdgePool(i).Select( 0 );
	}
	for( int i = 0 ; i < PolyPool.Num() ; ++i )
	{
		PolyPool(i).Select( 0 );
	}
	for( int i = 0 ; i < VertexPool.Num() ; ++i )
	{
		VertexPool(i).Select( 0 );
	}

	LastSelectionIndex = INDEX_NONE;
}

/**
 * Compiles the selection order array by putting every geometry object
 * with a valid selection index into the array, and then sorting it.
 */

static int CDECL SelectionIndexCompare(const void *InA, const void *InB)
{
	INT A = (*(FGeomBase**)InA)->GetSelectionIndex();
	INT B = (*(FGeomBase**)InB)->GetSelectionIndex();

	return (A - B);
}

void FGeomObject::CompileSelectionOrder()
{
	// Only compile the array if it's dirty.

	if( !bSelectionOrderDirty )
	{
		return;
	}

	SelectionOrder.Empty();

	for( int i = 0 ; i < EdgePool.Num() ; ++i )
	{
		FGeomEdge* ge = &EdgePool(i);
		if( ge->GetSelectionIndex() > INDEX_NONE )
		{
			SelectionOrder.AddItem( ge );
		}
	}
	for( int i = 0 ; i < PolyPool.Num() ; ++i )
	{
		FGeomPoly* gp = &PolyPool(i);
		if( gp->GetSelectionIndex() > INDEX_NONE )
		{
			SelectionOrder.AddItem( gp );
		}
	}
	for( int i = 0 ; i < VertexPool.Num() ; ++i )
	{
		FGeomVertex* gv = &VertexPool(i);
		if( gv->GetSelectionIndex() > INDEX_NONE )
		{
			SelectionOrder.AddItem( gv );
		}
	}

	if( SelectionOrder.Num() )
	{
		appQsort( &SelectionOrder(0), SelectionOrder.Num(), sizeof(FGeomBase*), (QSORT_COMPARE)SelectionIndexCompare );
	}

	bSelectionOrderDirty = 0;
}

ABrush* FGeomObject::GetActualBrush()
{
	return ActualBrush;
}

/**
 * Compiles a list of unique edges.  This runs through the edge pool
 * and only adds edges into the pool that aren't already there (the
 * difference being that this routine counts edges that share the same
 * vertices, but are wound backwards to each other, as being equal).
 *
 * @param	InEdges	The edge array to fill up
 */

void FGeomObject::CompileUniqueEdgeArray( TArray<FGeomEdge>* InEdges )
{
	InEdges->Empty();

	// Fill the array with any selected edges

	for( INT e = 0 ; e < EdgePool.Num() ; ++e )
	{
		FGeomEdge* ge = &EdgePool(e);

		if( ge->IsSelected() )
		{
			InEdges->AddItem( *ge );
		}
	}

	// Gather up any other edges that share the same position

	for( INT e = 0 ; e < EdgePool.Num() ; ++e )
	{
		FGeomEdge* ge = &EdgePool(e);

		// See if this edge is in the array already.  If so, add its parent
		// polygon indices into the transient edge arrays list.

		for( int x = 0 ; x < InEdges->Num() ; ++x )
		{
			FGeomEdge* geWk = &((*InEdges)(x));

			if( geWk->IsSame( ge ) )
			{
				// The parent polygon indices of both edges must be combined so that the resulting
				// item in the edge array will point to the complete list of polygons that share that edge.

				for( INT p = 0 ; p < ge->ParentPolyIndices.Num() ; ++p )
				{
					geWk->ParentPolyIndices.AddUniqueItem( ge->ParentPolyIndices(p) );
				}

				break;
			}
		}
	}
}

/**
 * Soft selects based on current selections.
 */

void FGeomObject::SoftSelect()
{
	FEdModeGeometry* mode = GetActiveGeometryMode();
	FGeometryToolSettings* Settings = mode->GetSettings();
	EGeometrySelectionType seltype = Settings->SelectionType;

	if( !Settings->bUseSoftSelection )
	{
		return;
	}

	switch( seltype )
	{
		case GST_Vertex:
		{
			TArray<FGeomVertex*> FullStrengthVerts;

			// Figure out which vertices are fully selected (1.0 strength) and zero out the others.

			for( INT v = 0 ; v < VertexPool.Num() ; ++v )
			{
				FGeomVertex* gv = &VertexPool(v);

				if( gv->IsFullySelected() )
				{
					FullStrengthVerts.AddItem( gv );
				}
				else
				{
					gv->SelStrength = 0.f;
					gv->ForceSelectionIndex( INDEX_NONE );
				}
			}

			// Set the selection strengths for any vertex that is is close enough to a full strength vertex

			for( INT v = 0 ; v < VertexPool.Num() ; ++v )
			{
				FGeomVertex* gv = &VertexPool(v);

				if( !gv->IsSelected() )
				{
					// Find the closest selected vertex to this one and set it's selection
					// strength based on the distance between them.

					FGeomVertex* Closest = NULL;
					FLOAT ClosestDist = WORLD_MAX;

					for( INT x = 0 ; x < FullStrengthVerts.Num() ; ++x )
					{
						FLOAT Dist = FDist( *FullStrengthVerts(x), *gv );
						if( Dist < ClosestDist )
						{
							ClosestDist = Dist;
							Closest = FullStrengthVerts(x);
						}
					}

					if( Closest )
					{
						gv->SelStrength = ClosestDist / (FLOAT)Settings->SoftSelectionRadius;
						gv->SelStrength = 1.0f - Clamp<FLOAT>( gv->SelStrength, 0.f, 1.f );

						if( gv->SelStrength > 0.f )
						{
							gv->ForceSelectionIndex( 999 );
						}
					}
				}
			}
		}
		break;

		case GST_Object:
		case GST_Poly:
		case GST_Edge:
		{
			for( INT v = 0 ; v < VertexPool.Num() ; ++v )
			{
				FGeomVertex* gv = &VertexPool(v);

				gv->SelStrength = 1.f;
			}
		}
		break;
	}
}


#if UE3_RETAIL_TD
}
#endif
