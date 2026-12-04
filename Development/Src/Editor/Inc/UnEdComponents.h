/*=============================================================================
	UnEdComponents.h: Scene components used by the editor modes.
	Copyright 2004 Epic Games, Inc. All Rights Reserved.

	Revision history:
		* Created by Warren Marshall.
=============================================================================*/

#pragma once

#if UE3_RETAIL_NATIVE_LOOKUP

namespace UE3::RetailUnrealEd { class FEdMode; }

class UEditorComponent : public UPrimitiveComponent
{
	DECLARE_CLASS_NOEXPORT(UEditorComponent, UPrimitiveComponent, 0, Editor)

	BITFIELD bDrawGrid:1;
	BITFIELD bDrawPivot:1;
	BITFIELD bDrawBaseInfo:1;
	BITFIELD bDrawWorldBox:1;
	BITFIELD bDrawColoredOrigin:1;
	BITFIELD bDrawKillZ:1;

	FColor GridColorHi;
	FColor GridColorLo;
	FLOAT PerspectiveGridSize;
	FColor PivotColor;
	FLOAT PivotSize;
	FColor BaseBoxColor;

	void StaticConstructor();
	virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI);
	virtual FViewport* GetViewport() { return NULL; }

private:
	void DrawBaseInfo(FPrimitiveDrawInterface* PDI);
	void DrawPivot(const FSceneView* View, FPrimitiveDrawInterface* PDI);
	void DrawGrid(const FSceneView* View, FPrimitiveDrawInterface* PDI);
	static void DrawGridSection(INT GridSize, INT LineAxis, INT OffsetAxis, INT AlphaCase,
		const FSceneView* View, FPrimitiveDrawInterface* PDI);
};

class UEdModeComponent : public UEditorComponent
{
	DECLARE_CLASS_NOEXPORT(UEdModeComponent, UEditorComponent, 0, Editor)
	friend class UE3::RetailUnrealEd::FEdMode;
};

#else

/*------------------------------------------------------------------------------
    UEditorComponent.
------------------------------------------------------------------------------*/

class UEditorComponent : public UPrimitiveComponent
{
	DECLARE_CLASS(UEditorComponent,UPrimitiveComponent,0,Editor);

	UBOOL bDrawGrid;
	UBOOL bDrawPivot;
	UBOOL bDrawBaseInfo;

	FColor GridColorHi;
	FColor GridColorLo;
	FLOAT PerspectiveGridSize;
	UBOOL bDrawWorldBox;
	UBOOL bDrawColoredOrigin;

	FColor PivotColor;
	FLOAT PivotSize;

	FColor BaseBoxColor;

	void StaticConstructor();

	virtual void GetZoneMask(UModel* Model);
	virtual DWORD GetLayerMask(const FSceneContext& Context) const;
	virtual void RenderForeground(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	virtual void RenderBackground(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	virtual void Render(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	virtual FViewport* GetViewport() { return NULL; }

	void RenderGrid(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	static void DrawGridSection(INT ViewportLocX,INT ViewportGridY,FVector* A,FVector* B,FLOAT* AX,FLOAT* BX,INT Axis,INT AlphaCase,FSceneView* View,FPrimitiveRenderInterface* PRI);

	void RenderPivot(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);

	void RenderBaseInfo(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
};

/*------------------------------------------------------------------------------
    UEdModeComponent.
------------------------------------------------------------------------------*/

class UEdModeComponent : public UEditorComponent
{
	DECLARE_CLASS(UEdModeComponent,UEditorComponent,0,Editor);

	virtual DWORD GetLayerMask(const FSceneContext& Context) const;
	virtual void RenderForeground(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	virtual void RenderBackground(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
	virtual void Render(const FSceneContext& Context,FPrimitiveRenderInterface* PRI);
};

#endif
