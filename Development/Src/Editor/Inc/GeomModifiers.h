#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct FEditorLevelViewportClient;

namespace UE3::RetailUnrealEd
{

class UGeomModifier : public UObject
{
public:
	DECLARE_ABSTRACT_CLASS(UGeomModifier,UObject,0,Editor);

	FStringNoInit Description;
	BITFIELD bPushButton:1;
	BITFIELD bInitialized:1;

	virtual UBOOL InputKey(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FName Key, EInputEvent Event);
	virtual UBOOL InputDelta(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FVector& Drag, FRotator& Rotation, FVector& Scale);
	virtual UBOOL Supports(INT SelectionType);
	virtual void Initialize();
	virtual UBOOL OnApply();

	const FString& GetModifierDescription() const { return Description; }
	UBOOL Apply();
	UBOOL StartModify();
	UBOOL EndModify();
	void StartTrans();
	void EndTrans();

protected:
	void GeomError(const FString& Message) const;
};

class UGeomModifier_Edit : public UGeomModifier
{
public:
	DECLARE_CLASS(UGeomModifier_Edit,UGeomModifier,0,Editor);

	UBOOL InputDelta(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FVector& Drag, FRotator& Rotation, FVector& Scale) override;
};

class UGeomModifier_Clip : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Clip,UGeomModifier_Edit,0,Editor);

	BITFIELD bFlipNormal:1;
	BITFIELD bSplit:1;

	UBOOL InputKey(FEditorLevelViewportClient* ViewportClient, FViewport* Viewport, FName Key, EInputEvent Event) override;
	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Create : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Create,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Delete : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Delete,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Extrude : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Extrude,UGeomModifier_Edit,0,Editor);

	INT Length;
	INT Segments;

	void Initialize() override;
	void Extrude(INT Distance, INT SegmentCount);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Flip : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Flip,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Lathe : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Lathe,UGeomModifier_Edit,0,Editor);

	INT TotalSegments;
	INT Segments;
	BYTE Axis;

	void Initialize() override;
	void Lathe(INT SegmentTotal, INT SegmentCount, EAxis RotationAxis);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Split : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Split,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Triangulate : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Triangulate,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Turn : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Turn,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};

class UGeomModifier_Weld : public UGeomModifier_Edit
{
public:
	DECLARE_CLASS(UGeomModifier_Weld,UGeomModifier_Edit,0,Editor);

	UBOOL Supports(INT SelectionType) override;
	UBOOL OnApply() override;
};
}
