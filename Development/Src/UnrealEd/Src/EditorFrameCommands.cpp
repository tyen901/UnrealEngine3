/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#include "RetailUnrealEdEngine.h"
#include "RetailEditorResourceIds.h"
#include "Dialogs.h"
#else
#include "UnrealEd.h"
#endif

void WxEditorFrame::MenuFileExit( wxCommandEvent& In )
{
	// By calling Close instead of destroy, our Close Event handler will get called
	Close(false);
}

void WxEditorFrame::MenuEditUndo( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("TRANSACTION UNDO"), *GLog );
}

void WxEditorFrame::MenuEditRedo( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("TRANSACTION REDO"), *GLog );
}

void WxEditorFrame::MenuEditDuplicate( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("DUPLICATE"), *GLog );
}

void WxEditorFrame::MenuEditDelete( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("DELETE"), *GLog );
}

void WxEditorFrame::MenuEditSelectNone( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("SELECT NONE"), *GLog );
}

void WxEditorFrame::MenuEditSelectAll( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT ALL"), *GLog );
}

void WxEditorFrame::MenuEditSelectByProperty( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT BYPROPERTY"), *GLog );
}

void WxEditorFrame::MenuEditSelectInvert( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT INVERT"), *GLog );
}

void WxEditorFrame::MenuAlignWall( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY TEXALIGN WALL"), *GLog );
}

void WxEditorFrame::MenuToolCheckErrors( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP CHECK"), *GLog );
}

void WxEditorFrame::MenuSelectAllSurfs( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ALL"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectMatchingGroups( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MATCHING GROUPS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectMatchingItems( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MATCHING ITEMS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectMatchingBrush( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MATCHING BRUSH"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectMatchingTexture( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MATCHING TEXTURE"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectAllAdjacents( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ADJACENT ALL"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectAdjacentCoplanars( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ADJACENT COPLANARS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectAdjacentWalls( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ADJACENT WALLS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectAdjacentFloors( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ADJACENT FLOORS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectAdjacentSlants( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT ADJACENT SLANTS"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectReverse( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT REVERSE"), *GLog );
}

void WxEditorFrame::MenuSurfPopupSelectMemorize( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MEMORY SET"), *GLog );
}

void WxEditorFrame::MenuSurfPopupRecall( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MEMORY RECALL"), *GLog );
}

void WxEditorFrame::MenuSurfPopupOr( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MEMORY INTERSECTION"), *GLog );
}

void WxEditorFrame::MenuSurfPopupAnd( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MEMORY UNION"), *GLog );
}

void WxEditorFrame::MenuSurfPopupXor( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("POLY SELECT MEMORY XOR"), *GLog );
}

void WxEditorFrame::MenuActorPopupSelectMatchingStaticMeshesThisClass( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT MATCHINGSTATICMESH"), *GLog );
}

void WxEditorFrame::MenuActorPopupSelectMatchingStaticMeshesAllClasses( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT MATCHINGSTATICMESH ALLCLASSES"), *GLog );
}

void WxEditorFrame::MenuActorPopupSelectKismetUnreferenced( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT KISMETREF 0"), *GLog );
}

void WxEditorFrame::MenuActorPopupSelectKismetReferenced( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT KISMETREF 1"), *GLog );
}

void WxEditorFrame::MenuActorPopupSnapViewToActor( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("CAMERA SNAP"), *GLog );
}

void WxEditorFrame::MenuActorPopupMerge( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("BRUSH MERGEPOLYS"), *GLog );
}

void WxEditorFrame::MenuActorPopupSeparate( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("BRUSH SEPARATEPOLYS"), *GLog );
}

void WxEditorFrame::MenuActorPopupToFirst( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SENDTO FIRST"), *GLog );
}

void WxEditorFrame::MenuActorPopupToLast( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SENDTO LAST"), *GLog );
}

void WxEditorFrame::MenuActorPopupToBrush( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP BRUSH GET"), *GLog );
}

void WxEditorFrame::MenuActorPopupFromBrush( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP BRUSH PUT"), *GLog );
}

void WxEditorFrame::MenuMoveToGrid( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR ALIGN MOVETOGRID"), *GLog );
}

void WxEditorFrame::MenuSaveBrushAsCollision( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("STATICMESH SAVEBRUSHASCOLLISION"), *GLog );
}

void WxEditorFrame::MenuActorSelectShow( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR HIDE UNSELECTED"), *GLog );
}

void WxEditorFrame::MenuActorSelectHide( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR HIDE SELECTED"), *GLog );
}

void WxEditorFrame::MenuActorSelectInvert( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR SELECT INVERT"), *GLog );
}

void WxEditorFrame::MenuActorShowAll( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR UNHIDE ALL"), *GLog );
}

void WxEditorFrame::MenuActorPivotReset( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR RESET PIVOT"), *GLog );
}

void WxEditorFrame::MenuActorMirrorX( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR MIRROR X=-1"), *GLog );
}

void WxEditorFrame::MenuActorMirrorY( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR MIRROR Y=-1"), *GLog );
}

void WxEditorFrame::MenuActorMirrorZ( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("ACTOR MIRROR Z=-1"), *GLog );
}

void WxEditorFrame::MenuActorPopupBrushSelectAdd( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SELECT ADDS"), *GLog );
}

void WxEditorFrame::MenuActorPopupBrushSelectSubtract( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SELECT SUBTRACTS"), *GLog );
}

void WxEditorFrame::MenuActorPopupBrushSelectNonSolid( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SELECT NONSOLIDS"), *GLog );
}

void WxEditorFrame::MenuActorPopupBrushSelectSemiSolid( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("MAP SELECT SEMISOLIDS"), *GLog );
}

void WxEditorFrame::MenuActorPivotMoveHere( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("PIVOT HERE"), *GLog );
}

void WxEditorFrame::MenuActorPivotMoveHereSnapped( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("PIVOT SNAPPED"), *GLog );
}

void WxEditorFrame::MenuActorPivotMoveCenterOfSelection( wxCommandEvent& In )
{
	GUnrealEd->Exec( TEXT("PIVOT CENTERSELECTION"), *GLog );
}

void WxEditorFrame::MenuCleanBSPMaterials(wxCommandEvent& In)
{
	GUnrealEd->Exec( TEXT("CLEANBSPMATERIALS"), *GLog );
}

#if UE3_RETAIL_TD
void WxEditorFrame::MenuEditCut(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("EDIT CUT"), *GLog);
}

void WxEditorFrame::MenuEditCopy(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("EDIT COPY"), *GLog);
}

void WxEditorFrame::MenuEditPasteOriginalLocation(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("EDIT PASTE"), *GLog);
}

void WxEditorFrame::MenuEditPasteWorldOrigin(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("EDIT PASTE TO=ORIGIN"), *GLog);
}

void WxEditorFrame::MenuEditPasteHere(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("EDIT PASTE TO=HERE"), *GLog);
}

void WxEditorFrame::MenuBrushAdd(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("BRUSH ADD"), *GLog);
	GUnrealEd->RedrawLevelEditingViewports();
}

void WxEditorFrame::MenuBrushSubtract(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("BRUSH SUBTRACT"), *GLog);
	GUnrealEd->RedrawLevelEditingViewports();
}

void WxEditorFrame::MenuBrushIntersect(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("BRUSH FROM INTERSECTION"), *GLog);
	GUnrealEd->RedrawLevelEditingViewports();
}

void WxEditorFrame::MenuBrushDeintersect(wxCommandEvent&)
{
	GUnrealEd->Exec(TEXT("BRUSH FROM DEINTERSECTION"), *GLog);
	GUnrealEd->RedrawLevelEditingViewports();
}

void WxEditorFrame::MenuBrushCSG(wxCommandEvent& Event)
{
	using namespace UE3::RetailUnrealEd;
	switch (Event.GetId())
	{
	case IDM_BRUSH_CSG_ADD: MenuBrushAdd(Event); break;
	case IDM_BRUSH_CSG_SUBTRACT: MenuBrushSubtract(Event); break;
	case IDM_BRUSH_CSG_INTERSECT: MenuBrushIntersect(Event); break;
	case IDM_BRUSH_CSG_DEINTERSECT: MenuBrushDeintersect(Event); break;
	}
}

extern WxDlgAddSpecial* GDlgAddSpecial;

void WxEditorFrame::MenuBrushAddSpecial(wxCommandEvent&)
{
	GDlgAddSpecial->Show();
}
#endif
