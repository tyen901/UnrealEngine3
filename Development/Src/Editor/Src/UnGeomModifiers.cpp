#include "EnginePrivate.h"
#include "../../UnrealEd/Inc/Editor.h"
#include "../../UnrealEd/Inc/UnEdTran.h"
#include "BSPOps.h"
#include "../Inc/RetailGeometryMode.h"

namespace UE3::RetailUnrealEd
{

IMPLEMENT_CLASS(UGeomModifier)
IMPLEMENT_CLASS(UGeomModifier_Edit)
IMPLEMENT_CLASS(UGeomModifier_Clip)
IMPLEMENT_CLASS(UGeomModifier_Extrude)
IMPLEMENT_CLASS(UGeomModifier_Lathe)
IMPLEMENT_CLASS(UGeomModifier_Delete)
IMPLEMENT_CLASS(UGeomModifier_Create)
IMPLEMENT_CLASS(UGeomModifier_Flip)
IMPLEMENT_CLASS(UGeomModifier_Split)
IMPLEMENT_CLASS(UGeomModifier_Triangulate)
IMPLEMENT_CLASS(UGeomModifier_Turn)
IMPLEMENT_CLASS(UGeomModifier_Weld)

/*------------------------------------------------------------------------------
	UGeomModifier
------------------------------------------------------------------------------*/

UBOOL UGeomModifier::InputKey(FEditorLevelViewportClient*, FViewport*, FName, EInputEvent)
{
	return FALSE;
}

UBOOL UGeomModifier::Supports(INT)
{
	return TRUE;
}

void UGeomModifier::Initialize()
{
}

UBOOL UGeomModifier::OnApply()
{
	return FALSE;
}

UBOOL UGeomModifier::Apply()
{
	if (!GetActiveGeometryMode())
	{
		return FALSE;
	}
	return OnApply();
}

UBOOL UGeomModifier::InputDelta(FEditorLevelViewportClient* InViewportClient,FViewport* InViewport,FVector& InDrag,FRotator& InRot,FVector& InScale)
{
	FEdModeGeometry* mode = GetActiveGeometryMode();

	if( mode && !bInitialized )
	{
		if( !mode->GetSettings()->bAffectWidgetOnly )
		{
			Initialize();
		}
		bInitialized = 1;
	}

	return 0;
}

void UGeomModifier::GeomError(const FString& Message) const
{
	appMsgf(AMT_OK, *FString::Printf(TEXT("Modifier (%s) : %s"), *GetModifierDescription(), *Message));
}

UBOOL UGeomModifier::StartModify()
{
	bInitialized = 0;

	return 1;
}

UBOOL UGeomModifier::EndModify()
{
	GCallbackEvent->Send( CALLBACK_RedrawAllViewports );

	return 1;
}

void UGeomModifier::StartTrans()
{
	FEdModeGeometry* mode = GetActiveGeometryMode();

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		FGeomObject* go = &mode->GeomObjects(o);
		go->CompileSelectionOrder();

		ABrush* Actor = go->GetActualBrush();

		Actor->SavedSelections.Empty();
		FGeomSelection* gs = NULL;

		for( INT v = 0 ; v < go->VertexPool.Num() ; ++v )
		{
			FGeomVertex* gv = &go->VertexPool(v);
			if( gv->IsSelected() )
			{
				gs = new( Actor->SavedSelections )FGeomSelection;
				gs->Type = GST_Vertex;
				gs->Index = v;
				gs->SelectionIndex = gv->GetSelectionIndex();
				gs->SelStrength = gv->SelStrength;
			}
		}
		for( INT e = 0 ; e < go->EdgePool.Num() ; ++e )
		{
			FGeomEdge* ge = &go->EdgePool(e);
			if( ge->IsSelected() )
			{
				gs = new( Actor->SavedSelections )FGeomSelection;
				gs->Type = GST_Edge;
				gs->Index = e;
				gs->SelectionIndex = ge->GetSelectionIndex();
				gs->SelStrength = ge->SelStrength;
			}
		}
		for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
		{
			FGeomPoly* gp = &go->PolyPool(p);
			if( gp->IsSelected() )
			{
				gs = new( Actor->SavedSelections )FGeomSelection;
				gs->Type = GST_Poly;
				gs->Index = p;
				gs->SelectionIndex = gp->GetSelectionIndex();
				gs->SelStrength = gp->SelStrength;
			}
		}
	}

	// Start the transaction

	GEditor->Trans->Begin( *FString::Printf( TEXT("Modifer [%s]" ), *GetModifierDescription() ) );

	// Mark all selected brushes as modified

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		FGeomObject* go = &mode->GeomObjects(o);
		ABrush* Actor = go->GetActualBrush();

		Actor->Modify();
		Actor->Brush->Modify();
		Actor->Brush->Polys->Element.ModifyAllItems();
	}
}

void UGeomModifier::EndTrans()
{
	if( GEditor->Trans->IsActive() )
	{
		GEditor->Trans->End();
	}
}

/*------------------------------------------------------------------------------
	UGeomModifier_Edit
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Edit::InputDelta(FEditorLevelViewportClient* InViewportClient,FViewport* InViewport,FVector& InDrag,FRotator& InRot,FVector& InScale)
{
	if( UGeomModifier::InputDelta( InViewportClient, InViewport, InDrag, InRot, InScale ) )
	{
		return 1;
	}

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	TArray<FGeomVertex*> VertexList;

	/**
	 * All geometry objects can be manipulated by transforming the vertices that make
	 * them up.  So based on the type of thing we're editing, we need to dig for those
	 * vertices a little differently.
	 */

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		FGeomObject* go = &mode->GeomObjects(o);

		switch( seltype )
		{
			case GST_Object:
				for( INT v = 0 ; v < go->VertexPool.Num() ; ++v )
				{
					VertexList.AddUniqueItem( &go->VertexPool(v) );
				}
				break;

			case GST_Poly:
				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);
					if( gp->IsSelected() )
					{
						for( INT e = 0 ; e < gp->EdgeIndices.Num() ; ++e )
						{
							FGeomEdge* ge = &go->EdgePool( gp->EdgeIndices(e) );
							VertexList.AddUniqueItem( &go->VertexPool( ge->VertexIndices[0] ) );
							VertexList.AddUniqueItem( &go->VertexPool( ge->VertexIndices[1] ) );
						}
					}
				}
				break;

			case GST_Edge:
				for( INT e = 0 ; e < go->EdgePool.Num() ; ++e )
				{
					FGeomEdge* ge = &go->EdgePool(e);
					if( ge->IsSelected() )
					{
						VertexList.AddUniqueItem( &go->VertexPool( ge->VertexIndices[0] ) );
						VertexList.AddUniqueItem( &go->VertexPool( ge->VertexIndices[1] ) );
					}
				}
				break;

			case GST_Vertex:
				for( INT v = 0 ; v < go->VertexPool.Num() ; ++v )
				{
					FGeomVertex* gv = &go->VertexPool(v);
					if( gv->IsSelected() )
					{
						VertexList.AddUniqueItem( gv );
					}
				}
				break;
		}
	}

	/**
	 * We first generate a list of unique vertices and then transform that list
	 * in one shot.  This prevents vertices from being touched more than once (which
	 * would result in them transforming x times as fast as others).
	 */

	for( INT x = 0 ; x < VertexList.Num() ; ++x )
	{
		mode->ApplyToVertex( VertexList(x), InDrag, InRot, InScale );
	}

	// If we didn't move any vertices, then tell the caller that we didn't handle the input.
	// This allows LDs to drag brushes around in geometry mode as along as no geometry
	// objects are selected.

	if( !VertexList.Num() )
	{
		return 0;
	}
	
	return 1;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Extrude
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Extrude::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Object:
		case GST_Edge:
		case GST_Vertex:
			return 0;
	}

	return 1;
}

void UGeomModifier_Extrude::Initialize()
{
	UGeomModifier::Initialize();

	Extrude(GEditor->Constraints.GetGridSize(), 1);
}

UBOOL UGeomModifier_Extrude::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();

	// When applying via the keyboard, we force the local coordinate system.

	ECoordSystem SaveCS = GEditorModeTools().CoordSystem;
	GEditorModeTools().CoordSystem = COORD_Local;

	
	Extrude(Length, Segments);

	GEditorModeTools().CoordSystem = SaveCS;

	EndModify();

	EndTrans();
	return TRUE;
}

void UGeomModifier_Extrude::Extrude(INT InLength, INT InSegments)
{
	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	// Force user input to be valid

	InLength = Max( 1, InLength );
	InSegments = Max( 1, InSegments );

	// Do it

	for( INT s = 0 ; s < InSegments ; ++s )
	{
		for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
		{
			FGeomObject* go = &mode->GeomObjects(o);

			switch( seltype )
			{
				case GST_Poly:
				{
					go->SendToSource();

					TArray<INT> Selections;

					for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
					{
						FGeomPoly* gp = &go->PolyPool(p);

						if( gp->IsSelected() )
						{
							Selections.AddItem( p );
							FPoly OldPoly = *gp->GetActualPoly();

							FVector Normal = gp->Normal;

							// Move the existing poly along the normal by InLength units.

							for( INT v = 0 ; v < gp->GetActualPoly()->Vertices.Num() ; ++v )
							{
								FVector* vtx = &gp->GetActualPoly()->Vertices(v);

								*vtx += Normal * InLength;
							}

							gp->GetActualPoly()->Base += Normal * InLength;

							// Create new polygons to connect the existing one back to the brush

							for( INT v = 0 ; v < OldPoly.Vertices.Num() ; ++v )
							{
								// Create new polygons from the edges of the old one

								FVector v0 = OldPoly.Vertices(v),
									v1 = OldPoly.Vertices( v+1 == OldPoly.Vertices.Num() ? 0 : v+1 );

								FPoly* NewPoly = new( gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();

								NewPoly->Init();
								NewPoly->Vertices.AddItem(v0);
								NewPoly->Vertices.AddItem(v1);
								NewPoly->Vertices.AddItem(v1 + (Normal * InLength));
								NewPoly->Vertices.AddItem(v0 + (Normal * InLength));


								NewPoly->Normal = FVector(0,0,0);
								NewPoly->Base = v0;
								NewPoly->PolyFlags = OldPoly.PolyFlags;
								NewPoly->Material = OldPoly.Material;
								NewPoly->Finalize(go->GetActualBrush(),1);
							}
						}
					}

					go->FinalizeSourceData();
					go->GetFromSource();

					for( INT x = 0 ; x < Selections.Num() ; ++x )
					{
						go->PolyPool( Selections(x) ).Select(1);
					}
				}
				break;
			}
		}
	}
}

/*------------------------------------------------------------------------------
	UGeomModifier_Lathe
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Lathe::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Object:
		case GST_Edge:
		case GST_Vertex:
			return 0;
	}

	return 1;
}

void UGeomModifier_Lathe::Initialize()
{
	UGeomModifier::Initialize();

	Lathe(TotalSegments, Segments, static_cast<EAxis>(Axis));
}

UBOOL UGeomModifier_Lathe::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();

	// When applying via the keyboard, we force the local coordinate system.

	ECoordSystem SaveCS = GEditorModeTools().CoordSystem;
	GEditorModeTools().CoordSystem = COORD_Local;

	
	Lathe(TotalSegments, Segments, static_cast<EAxis>(Axis));

	GEditorModeTools().CoordSystem = SaveCS;

	EndModify();

	EndTrans();
	return TRUE;
}

void UGeomModifier_Lathe::Lathe(INT InTotalSegments, INT InSegments, EAxis InAxis)
{
	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	// Force user input to be valid

	InTotalSegments = Max( 3, InTotalSegments );
	InSegments = Clamp( InSegments, 1, InTotalSegments );

	// Do it

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		FGeomObject* go = &mode->GeomObjects(o);

		switch( seltype )
		{
			case GST_Poly:
			{
				go->SendToSource();

				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);
					TArray<FVector> Vertices;

					if( gp->IsSelected() )
					{

						// Compute the angle step

						FLOAT Angle = 65536.f / (FLOAT)InTotalSegments;

						// If the widget is on the other side of the normal plane for this poly

						//FPlane plane(  )

						//Angle *= -1;

						FPoly OldPoly = *gp->GetActualPoly();
						for( INT s = 0 ; s <= InSegments ; ++s )
						{
							FMatrix matrix = FMatrix::Identity;
							switch( InAxis )
							{
								case AXIS_X:
									matrix = FRotationMatrix( FRotator( Angle*s, 0, 0 ) );
									break;
								case AXIS_Y:
									matrix = FRotationMatrix( FRotator( 0, Angle*s, 0 ) );
									break;
								default:
									matrix = FRotationMatrix( FRotator( 0, 0, Angle*s ) );
									break;
							}

							for( INT v = 0 ; v < OldPoly.Vertices.Num() ; ++v )
							{
								FVector Wk = go->GetActualBrush()->LocalToWorld().TransformFVector( OldPoly.Vertices(v) );

								Wk -= GEditorModeTools().SnappedLocation;
								Wk = matrix.TransformFVector( Wk );
								Wk += GEditorModeTools().SnappedLocation;

								Wk = go->GetActualBrush()->WorldToLocal().TransformFVector( Wk );

								Vertices.AddUniqueItem( Wk );
							}
						}

						// Create the new polygons

						for( INT s = 0 ; s < InSegments ; ++s )
						{
							for( INT v = 0 ; v < OldPoly.Vertices.Num() ; ++v )
							{
								FPoly* NewPoly = new( go->GetActualBrush()->Brush->Polys->Element )FPoly();
								NewPoly->Init();

								INT idx0 = (s * OldPoly.Vertices.Num()) + v;
								INT idx1 = (s * OldPoly.Vertices.Num()) + ((v+1 < OldPoly.Vertices.Num()) ? v+1 : 0);
								INT idx2 = idx1 + OldPoly.Vertices.Num();
								INT idx3 = idx0 + OldPoly.Vertices.Num();

								NewPoly->Vertices.AddItem(Vertices( idx0 ));
								NewPoly->Vertices.AddItem(Vertices( idx1 ));
								NewPoly->Vertices.AddItem(Vertices( idx2 ));
								NewPoly->Vertices.AddItem(Vertices( idx3 ));


							}
						}

						// Create a cap polygon (if we aren't doing a complete circle)

						if( InSegments < InTotalSegments )
						{
							FPoly* NewPoly = new( go->GetActualBrush()->Brush->Polys->Element )FPoly();
							NewPoly->Init();

							for( INT v = 0 ; v < OldPoly.Vertices.Num() ; ++v )
							{
								NewPoly->Vertices.AddItem(Vertices(Vertices.Num() - OldPoly.Vertices.Num() + v));
							}


							NewPoly->Normal = FVector(0,0,0);
							NewPoly->Base = Vertices(0);
							NewPoly->PolyFlags = 0;

							NewPoly->Finalize(go->GetActualBrush(),1);
						}

						// Mark the original polygon for deletion later

						go->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex ).PolyFlags |= PF_GeomMarked;
					}
				}
			}
			break;
		}

		// Remove any polys that were marked for deletion

		for( INT p = 0 ; p < go->GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
		{
			if( (go->GetActualBrush()->Brush->Polys->Element( p ).PolyFlags&PF_GeomMarked) > 0 )
			{
				go->GetActualBrush()->Brush->Polys->Element.Remove( p );
				p = -1;
			}
		}
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
}

/*------------------------------------------------------------------------------
	UGeomModifier_Delete
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Delete::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Poly:
		case GST_Vertex:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Delete::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
	{
		FGeomObject* go = &mode->GeomObjects(o);

		switch( seltype )
		{
			case GST_Poly:
			{
				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);

					if( gp->IsSelected() )
					{
						gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex ).PolyFlags |= PF_GeomMarked;
					}
				}

				for( INT p = 0 ; p < go->GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
				{
					if( (go->GetActualBrush()->Brush->Polys->Element( p ).PolyFlags&PF_GeomMarked) > 0 )
					{
						go->GetActualBrush()->Brush->Polys->Element.Remove( p );
						p = -1;
					}
				}
			}
			break;

			case GST_Vertex:
			{
				for( INT v = 0 ; v < go->VertexPool.Num() ; ++v )
				{
					FGeomVertex* gv = &go->VertexPool(v);

					if( gv->IsSelected() )
					{
						for( INT x = 0 ; x < gv->GetParentObject()->GetActualBrush()->Brush->Polys->Element.Num() ; ++x )
						{
							FPoly* Poly = &gv->GetParentObject()->GetActualBrush()->Brush->Polys->Element(x);
							Poly->RemoveVertex( *gv );
						}
					}
				}
			}
			break;
		}
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Create
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Create::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Vertex:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Create::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Vertex:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				go->CompileSelectionOrder();

				// Create an ordered list of vertices based on the selection order.

				TArray<FGeomVertex*> Verts;
				for( INT x = 0 ; x < go->SelectionOrder.Num() ; ++x )
				{
					FGeomBase* obj = go->SelectionOrder(x);
					if( obj->IsVertex() )
					{
						Verts.AddItem( (FGeomVertex*)obj );
					}
				}

				if( Verts.Num() > 2 )
				{
					// Create new geometry based on the selected vertices

					FPoly* NewPoly = new( go->GetActualBrush()->Brush->Polys->Element )FPoly();

					NewPoly->Init();

					for( INT x = 0 ; x < Verts.Num() ; ++x )
					{
						FGeomVertex* gv = Verts(x);

						NewPoly->Vertices.AddItem(*gv);
					}


					NewPoly->Normal = FVector(0,0,0);
					NewPoly->Base = *Verts(0);
					NewPoly->PolyFlags = 0;
				}
			}
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Flip
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Flip::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Poly:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Flip::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Poly:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);

					if( gp->IsSelected() )
					{
						FPoly* Poly = &go->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex );
						Poly->Reverse();
					}
				}
			}
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Split
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Split::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Vertex:
		case GST_Edge:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Split::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Vertex:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				FGeomVertex* SelectedVerts[2];

				// Make sure only 2 vertices are selected

				INT Count = 0;
				for( INT v = 0 ; v < go->VertexPool.Num() ; ++v )
				{
					FGeomVertex* gv = &go->VertexPool(v);

					if( gv->IsSelected() )
					{
						SelectedVerts[Count] = gv;
						Count++;
						if( Count == 2 )
						{
							break;
						}
					}
				}

				if( Count != 2 )
				{
					GeomError( TEXT("Requires 2 selected vertices." ) );
					break;
				}

				// Find the polygon we are splitting.

				FGeomPoly* PolyToSplit = NULL;
				for( INT i = 0 ; i < SelectedVerts[0]->ParentPolyIndices.Num() ; ++i )
				{
					if( SelectedVerts[1]->ParentPolyIndices.FindItemIndex( SelectedVerts[0]->ParentPolyIndices(i) ) != INDEX_NONE )
					{
						PolyToSplit = &go->PolyPool( SelectedVerts[0]->ParentPolyIndices(i) );
						break;
					}
				}

				if( !PolyToSplit )
				{
					GeomError( TEXT("The selected vertices must belong to the same polygon." ) );
					break;
				}

				// Create a plane that cross the selected vertices and split the polygon with it.

				FPoly SavePoly = *PolyToSplit->GetActualPoly();

				FVector PlaneBase = *SelectedVerts[0];
				FVector v0 = *SelectedVerts[0],
					v1 = *SelectedVerts[1],
					v2 = v1 + (PolyToSplit->Normal * 16);
				FVector PlaneNormal = FPlane( v0, v1, v2 );

				FPoly* Front = new( PolyToSplit->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();
				Front->Init();
				FPoly* Back = new( PolyToSplit->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();
				Back->Init();

				INT result = PolyToSplit->GetActualPoly()->SplitWithPlane( PlaneBase, PlaneNormal, Front, Back, 1 );
				check( result == SP_Split );	// Any other result means that the splitting plane was created incorrectly

				Front->Base = SavePoly.Base;
				Front->TextureU = SavePoly.TextureU;
				Front->TextureV = SavePoly.TextureV;
				Front->Material = SavePoly.Material;

				Back->Base = SavePoly.Base;
				Back->TextureU = SavePoly.TextureU;
				Back->TextureV = SavePoly.TextureV;
				Back->Material = SavePoly.Material;

				// Remove the old polygon from the brush

				go->GetActualBrush()->Brush->Polys->Element.Remove( PolyToSplit->ActualPolyIndex );
			}
		}
		break;

		case GST_Edge:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				TArray<FGeomEdge> Edges;
				go->CompileUniqueEdgeArray( &Edges );

				// Check to see that the selected edges belong to the same polygon

				FGeomPoly* PolyToSplit = NULL;

				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);

					UBOOL bOK = 1;
					for( INT s = 0 ; s < Edges.Num() ; ++s )
					{
						if( Edges(s).ParentPolyIndices.FindItemIndex( p ) == INDEX_NONE )
						{
							bOK = 0;
							break;
						}
					}

					if( bOK )
					{
						PolyToSplit = gp;
						break;
					}
				}

				if( !PolyToSplit )
				{
					GeomError( TEXT("Selected edges must all belong to the same polygon." ) );
					break;
				}

				FPoly SavePoly = *PolyToSplit->GetActualPoly();

				// Add extra vertices to the surrounding polygons.  Any polygon that has
				// any of the selected edges as a part of it needs to have an extra vertex added.

				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);

					for( INT s = 0 ; s < Edges.Num() ; ++s )
					{
						if( Edges(s).ParentPolyIndices.FindItemIndex( p ) != INDEX_NONE )
						{
							FPoly* Poly = gp->GetActualPoly();

							// Give the polygon a new set of vertices which includes the new vertex from the middle of the split edge.

							Poly->Vertices.Empty();

							for( INT i = 0 ; i < gp->EdgeIndices.Num() ; ++i )
							{
								FGeomEdge* ge = &go->EdgePool( gp->EdgeIndices(i) );

								Poly->Vertices.AddItem(go->VertexPool( ge->VertexIndices[0] ));

								if( ge->IsSame( &Edges(s) ) )
								{
									Poly->Vertices.AddItem(ge->Mid);
								}
							}

							Poly->Fix();
						}
					}
				}

				// If we are splitting 2 edges, we are splitting the polygon itself.

				if( Edges.Num() == 2 )
				{
					// Split the main poly.  This is the polygon that we determined earlier shares both
					// of the selected edges.  It needs to be removed and 2 new polygons created in its place.

					FVector Mid0 = Edges(0).Mid,
						Mid1 = Edges(1).Mid;

					FVector PlaneBase = Mid0;
					FVector v0 = Mid0,
						v1 = Mid1,
						v2 = v1 + (PolyToSplit->Normal * 16);
					FVector PlaneNormal = FPlane( v0, v1, v2 );

					FPoly* Front = new( PolyToSplit->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();
					Front->Init();
					FPoly* Back = new( PolyToSplit->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();
					Back->Init();

					INT result = PolyToSplit->GetActualPoly()->SplitWithPlane( PlaneBase, PlaneNormal, Front, Back, 1 );
					check( result == SP_Split );	// Any other result means that the splitting plane was created incorrectly

					Front->Base = SavePoly.Base;
					Front->TextureU = SavePoly.TextureU;
					Front->TextureV = SavePoly.TextureV;
					Front->Material = SavePoly.Material;

					Back->Base = SavePoly.Base;
					Back->TextureU = SavePoly.TextureU;
					Back->TextureV = SavePoly.TextureV;
					Back->Material = SavePoly.Material;

					// Remove the old polygon from the brush

					go->GetActualBrush()->Brush->Polys->Element.Remove( PolyToSplit->ActualPolyIndex );
				}
			}
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Triangulate
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Triangulate::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Poly:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Triangulate::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Poly:
		{
			// Mark the selected polygons so we can find them in the next loop, and create
			// a local list of FPolys to triangulate later.

			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				TArray<FPoly> PolyList;

				for( INT p = 0 ; p < go->PolyPool.Num() ; ++p )
				{
					FGeomPoly* gp = &go->PolyPool(p);

					if( gp->IsSelected() )
					{
						gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex ).PolyFlags |= PF_GeomMarked;
						PolyList.AddItem( gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex ) );
					}
				}

				// Delete existing polygons

				for( INT p = 0 ; p < go->GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
				{
					if( (go->GetActualBrush()->Brush->Polys->Element( p ).PolyFlags&PF_GeomMarked) > 0 )
					{
						go->GetActualBrush()->Brush->Polys->Element.Remove( p );
						p = -1;
					}
				}

				// Triangulate the old polygons into the brush

				for( INT p = 0 ; p < PolyList.Num() ; ++p )
				{
					TArray<FPoly> Triangles;
					PolyList(p).Triangulate(go->GetActualBrush(), Triangles);
					go->GetActualBrush()->Brush->Polys->Element.Append(Triangles);
				}
			}
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();	

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Turn
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Turn::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Edge:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Turn::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Edge:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				TArray<FGeomEdge> Edges;
				go->CompileUniqueEdgeArray( &Edges );

				// Make sure that all polygons involved are triangles

				for( INT e = 0 ; e < Edges.Num() ; ++e )
				{
					FGeomEdge* ge = &Edges(e);

					for( INT p = 0 ; p < ge->ParentPolyIndices.Num() ; ++p )
					{
						FGeomPoly* gp = &go->PolyPool( ge->ParentPolyIndices(p) );
						FPoly* Poly = gp->GetActualPoly();

						if( Poly->Vertices.Num() != 3 )
						{
							GeomError( TEXT("The polygons on each side of the edge you want to turn must be triangles." ) );
							EndTrans();
							return FALSE;
						}
					}
				}

				// Turn the edges, one by one

				for( INT e = 0 ; e < Edges.Num() ; ++e )
				{
					FGeomEdge* ge = &Edges(e);

					TArray<FVector> Quad;

					// Since we're doing each edge individually, they should each have exactly 2 polygon
					// parents (and each one is a triangle (verified above))

					if( ge->ParentPolyIndices.Num() == 2 )
					{
						FGeomPoly* gp = &go->PolyPool( ge->ParentPolyIndices(0) );
						FPoly* Poly = gp->GetActualPoly();
						FPoly SavePoly0 = *Poly;

						INT idx0 = Poly->GetVertexIndex( go->VertexPool( ge->VertexIndices[0] ) );
						INT idx1 = Poly->GetVertexIndex( go->VertexPool( ge->VertexIndices[1] ) );
						INT idx2 = INDEX_NONE;

						if( idx0 + idx1 == 1 )
						{
							idx2 = 2;
						}
						else if( idx0 + idx1 == 3 )
						{
							idx2 = 0;
						}
						else
						{
							idx2 = 1;
						}

						Quad.AddItem( Poly->Vertices(idx0) );
						Quad.AddItem( Poly->Vertices(idx2) );
						Quad.AddItem( Poly->Vertices(idx1) );

						gp = &go->PolyPool( ge->ParentPolyIndices(1) );
						Poly = gp->GetActualPoly();
						FPoly SavePoly1 = *Poly;

						for( INT v = 0 ; v < Poly->Vertices.Num() ; ++v )
						{
							Quad.AddUniqueItem( Poly->Vertices(v) );
						}

						// Create new polygons

						FPoly* NewPoly;

						NewPoly = new( gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();

						NewPoly->Init();
						NewPoly->Vertices.AddItem(Quad(2));
						NewPoly->Vertices.AddItem(Quad(1));
						NewPoly->Vertices.AddItem(Quad(3));


						NewPoly->Base = SavePoly0.Base;
						NewPoly->Material = SavePoly0.Material;
						NewPoly->PolyFlags = SavePoly0.PolyFlags;
						NewPoly->TextureU = SavePoly0.TextureU;
						NewPoly->TextureV = SavePoly0.TextureV;
						NewPoly->Normal = FVector(0,0,0);
						NewPoly->Finalize(go->GetActualBrush(),1);

						NewPoly = new( gp->GetParentObject()->GetActualBrush()->Brush->Polys->Element )FPoly();

						NewPoly->Init();
						NewPoly->Vertices.AddItem(Quad(3));
						NewPoly->Vertices.AddItem(Quad(1));
						NewPoly->Vertices.AddItem(Quad(0));


						NewPoly->Base = SavePoly1.Base;
						NewPoly->Material = SavePoly1.Material;
						NewPoly->PolyFlags = SavePoly1.PolyFlags;
						NewPoly->TextureU = SavePoly1.TextureU;
						NewPoly->TextureV = SavePoly1.TextureV;
						NewPoly->Normal = FVector(0,0,0);
						NewPoly->Finalize(go->GetActualBrush(),1);

						// Tag the old polygons

						for( INT p = 0 ; p < ge->ParentPolyIndices.Num() ; ++p )
						{
							FGeomPoly* gp = &go->PolyPool( ge->ParentPolyIndices(p) );

							go->GetActualBrush()->Brush->Polys->Element( gp->ActualPolyIndex ).PolyFlags |= PF_GeomMarked;
						}
					}
				}

				// Delete the old polygons

				for( INT p = 0 ; p < go->GetActualBrush()->Brush->Polys->Element.Num() ; ++p )
				{
					if( (go->GetActualBrush()->Brush->Polys->Element( p ).PolyFlags&PF_GeomMarked) > 0 )
					{
						go->GetActualBrush()->Brush->Polys->Element.Remove( p );
						p = -1;
					}
				}
			}
			
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	UGeomModifier_Weld
------------------------------------------------------------------------------*/

UBOOL UGeomModifier_Weld::Supports( int InSelType )
{
	switch( InSelType )
	{
		case GST_Vertex:
			return 1;
	}

	return 0;
}

UBOOL UGeomModifier_Weld::OnApply()
{
	StartTrans();

	FEdModeGeometry* mode = GetActiveGeometryMode();
	EGeometrySelectionType seltype = mode->GetSettings()->SelectionType;

	switch( seltype )
	{
		case GST_Vertex:
		{
			for( INT o = 0 ; o < mode->GeomObjects.Num() ; ++o )
			{
				FGeomObject* go = &mode->GeomObjects(o);

				go->CompileSelectionOrder();

				if( go->SelectionOrder.Num() > 1 )
				{
					FGeomVertex* FirstSel = (FGeomVertex*)go->SelectionOrder(0);

					// Move all selected vertices to the location of the first vertex that was selected.

					for( INT v = 1 ; v < go->SelectionOrder.Num() ; ++v )
					{
						FGeomVertex* gv = (FGeomVertex*)go->SelectionOrder(v);

						if( gv->IsSelected() )
						{
							gv->X = FirstSel->X;
							gv->Y = FirstSel->Y;
							gv->Z = FirstSel->Z;
						}
					}

					go->SendToSource();
				}
			}
			
		}
		break;
	}

	mode->FinalizeSourceData();
	mode->GetFromSource();
	EndTrans();

	EndModify();
	return TRUE;
}

/*------------------------------------------------------------------------------
	The End.
------------------------------------------------------------------------------*/

#if UE3_RETAIL_TD
static_assert(sizeof(UGeomModifier) == 0x4c);
static_assert(sizeof(UGeomModifier_Edit) == 0x4c);
static_assert(sizeof(UGeomModifier_Clip) == 0x50);
static_assert(sizeof(UGeomModifier_Extrude) == 0x54);
static_assert(sizeof(UGeomModifier_Lathe) == 0x58);
static_assert(sizeof(UGeomModifier_Create) == 0x4c);
static_assert(sizeof(UGeomModifier_Delete) == 0x4c);
static_assert(sizeof(UGeomModifier_Flip) == 0x4c);
static_assert(sizeof(UGeomModifier_Split) == 0x4c);
static_assert(sizeof(UGeomModifier_Triangulate) == 0x4c);
static_assert(sizeof(UGeomModifier_Turn) == 0x4c);
static_assert(sizeof(UGeomModifier_Weld) == 0x4c);

}

namespace UE3::RetailEditor
{
using namespace UE3::RetailUnrealEd;
UClass* StaticClassGeomModifier() { return UGeomModifier::StaticClass(); }
UClass* StaticClassGeomModifier_Clip() { return UGeomModifier_Clip::StaticClass(); }
UClass* StaticClassGeomModifier_Create() { return UGeomModifier_Create::StaticClass(); }
UClass* StaticClassGeomModifier_Delete() { return UGeomModifier_Delete::StaticClass(); }
UClass* StaticClassGeomModifier_Edit() { return UGeomModifier_Edit::StaticClass(); }
UClass* StaticClassGeomModifier_Extrude() { return UGeomModifier_Extrude::StaticClass(); }
UClass* StaticClassGeomModifier_Flip() { return UGeomModifier_Flip::StaticClass(); }
UClass* StaticClassGeomModifier_Lathe() { return UGeomModifier_Lathe::StaticClass(); }
UClass* StaticClassGeomModifier_Split() { return UGeomModifier_Split::StaticClass(); }
UClass* StaticClassGeomModifier_Triangulate() { return UGeomModifier_Triangulate::StaticClass(); }
UClass* StaticClassGeomModifier_Turn() { return UGeomModifier_Turn::StaticClass(); }
UClass* StaticClassGeomModifier_Weld() { return UGeomModifier_Weld::StaticClass(); }
}
#endif
