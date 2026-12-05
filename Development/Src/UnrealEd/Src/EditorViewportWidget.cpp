/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "RetailEditorFrame.h"
#else
#include "UnrealEd.h"
#endif

FWidget::FWidget()
{
	AxisColorX = FColor(255,0,0);
	AxisColorY = FColor(0,255,0);
	AxisColorZ = FColor(0,0,255);
	PlaneColorXY = FColor(255,255,0);
	CurrentColor = FColor(255,255,0);

	AxisMaterialX = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_X"),NULL,LOAD_None,NULL );
	AxisMaterialY = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Y"),NULL,LOAD_None,NULL );
	AxisMaterialZ = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Z"),NULL,LOAD_None,NULL );
#if UE3_RETAIL_TD
	PlaneMaterialXY = NULL;
	GridMaterial = NULL;
#else
	PlaneMaterialXY = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetVertexColorMaterial"),NULL,LOAD_None,NULL );
	GridMaterial = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetGridVertexColorMaterial_Mat"),NULL,LOAD_None,NULL );
	if (!GridMaterial)
	{
		GridMaterial = PlaneMaterialXY;
	}
#endif
	CurrentMaterial = (UMaterial*)UObject::StaticLoadObject( UMaterial::StaticClass(),NULL,TEXT("EditorMaterials.WidgetMaterial_Current"),NULL,LOAD_None,NULL );

	CurrentAxis = AXIS_None;

	CustomCoordSystem = FMatrix::Identity;

	bAbsoluteTranslationInitialOffsetCached = FALSE;
	InitialTranslationOffset = FVector(0,0,0);
	InitialTranslationPosition = FVector(0, 0, 0);

	bDragging = FALSE;
	bSnapEnabled = FALSE;
}
