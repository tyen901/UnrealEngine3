#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

#pragma pack(push, 4)

struct FViewportDimension
{
	INT X;
	INT Y;
	INT Width;
	INT Height;
};

struct FKismetKeyBind
{
	FName Key;
	BITFIELD bControl:1;
	BITFIELD bShift:1;
	FName SeqObjClassName;
};

struct FKismetCommentPreset
{
	FName PresetName;
	INT BorderWidth;
	FColor BorderColor;
	BITFIELD bFilled:1;
	FColor FillColor;
};

struct FEditorKeyBinding
{
	BITFIELD bCtrlDown:1;
	BITFIELD bAltDown:1;
	BITFIELD bShiftDown:1;
	FName Key;
	FName CommandName;
};

class UCascadeOptions : public UObject
{
public:
	BITFIELD bShowModuleDump:1;
	BITFIELD bUseSubMenus:1;
	BITFIELD bUseSpaceBarReset:1;
	BITFIELD bUseSpaceBarResetInLevel:1;
	BITFIELD bShowGrid:1;
	BITFIELD bShowParticleCounts:1;
	BITFIELD bShowParticleTimes:1;
	BITFIELD bShowParticleDistance:1;
	BITFIELD bShowFloor:1;
	BITFIELD bUseSlimCascadeDraw:1;
	BITFIELD bCenterCascadeModuleText:1;
	FColor BackgroundColor;
	FColor Empty_Background;
	FColor Emitter_Background;
	FColor Emitter_Unselected;
	FColor Emitter_Selected;
	FColor ModuleColor_General_Unselected;
	FColor ModuleColor_General_Selected;
	FColor ModuleColor_TypeData_Unselected;
	FColor ModuleColor_TypeData_Selected;
	FColor ModuleColor_Beam_Unselected;
	FColor ModuleColor_Beam_Selected;
	FColor ModuleColor_Trail_Unselected;
	FColor ModuleColor_Trail_Selected;
	FColor ModuleColor_Spawn_Unselected;
	FColor ModuleColor_Spawn_Selected;
	FColor ModuleColor_Required_Unselected;
	FColor ModuleColor_Required_Selected;
	FColor GridColor_Hi;
	FColor GridColor_Low;
	FLOAT GridPerspectiveSize;
	FStringNoInit FloorMesh;
	FVector FloorPosition;
	FRotator FloorRotation;
	FLOAT FloorScale;
	FVector FloorScale3D;
	FStringNoInit PostProcessChainName;
	INT ShowPPFlags;
	INT SlimCascadeDrawHeight;

	DECLARE_CLASS(UCascadeOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UCurveEdOptions : public UObject
{
public:
	FLOAT MinViewRange;
	FLOAT MaxViewRange;
	FLinearColor BackgroundColor;
	FLinearColor LabelColor;
	FLinearColor SelectedLabelColor;
	FLinearColor GridColor;
	FLinearColor GridTextColor;
	FLinearColor LabelBlockBkgColor;
	FLinearColor SelectedKeyColor;

	DECLARE_CLASS(UCurveEdOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UInterpEdOptions : public UObject
{
public:
	TArrayNoInit<FInterpEdSelKey> SelectedKeys;

	DECLARE_CLASS(UInterpEdOptions,UObject,0,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class ULensFlareEditorOptions : public UObject
{
public:
	FLinearColor LFED_BackgroundColor;
	FLinearColor LFED_Empty_Background;
	FLinearColor LFED_Source_ElementEd_Background;
	FLinearColor LFED_Source_Unselected;
	FLinearColor LFED_Source_Selected;
	FLinearColor LFED_ElementEd_Background;
	FLinearColor LFED_Element_Unselected;
	FLinearColor LFED_Element_Selected;
	BITFIELD bShowGrid:1;
	FColor GridColor_Hi;
	FColor GridColor_Low;
	FLOAT GridPerspectiveSize;
	FStringNoInit PostProcessChainName;
	INT ShowPPFlags;

	DECLARE_CLASS(ULensFlareEditorOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UMaterialEditorOptions : public UObject
{
public:
	BITFIELD bShowGrid:1;
	BITFIELD bShowBackground:1;
	BITFIELD bHideUnusedConnectors:1;
	BITFIELD bDrawCurves:1;
	BITFIELD bRealtimeMaterialViewport:1;
	BITFIELD bRealtimeExpressionViewport:1;
	BITFIELD bAlwaysRefreshAllPreviews:1;

	DECLARE_CLASS(UMaterialEditorOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("EditorUserSettings"); }
};

class UPhATSimOptions : public UObject
{
public:
	class UAnimSet* PreviewAnimSet;
	FLOAT PhysicsBlend;
	BITFIELD bBlendOnPoke:1;
	BITFIELD bDrawContacts:1;
	BITFIELD bPromptOnBoneDelete:1;
	BITFIELD bShowConstraintsAsPoints:1;
	BITFIELD bShowNamesInHierarchy:1;
	FLOAT PokePauseTime;
	FLOAT PokeBlendTime;
	FLOAT AngularSpringScale;
	FLOAT AngularDampingScale;
	FLOAT SimSpeed;
	FLOAT FloorGap;
	FLOAT GravScale;
	FLOAT HandleLinearDamping;
	FLOAT HandleLinearStiffness;
	FLOAT HandleAngularDamping;
	FLOAT HandleAngularStiffness;
	FLOAT PokeStrength;
	FLOAT SkyBrightness;
	FLOAT Brightness;
	FLOAT AngularSnap;
	FLOAT LinearSnap;

	DECLARE_CLASS(UPhATSimOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UTerrainEditOptions : public UObject
{
public:
	INT Solid1_Strength;
	INT Solid1_Radius;
	INT Solid1_Falloff;
	INT Solid2_Strength;
	INT Solid2_Radius;
	INT Solid2_Falloff;
	INT Solid3_Strength;
	INT Solid3_Radius;
	INT Solid3_Falloff;
	INT Solid4_Strength;
	INT Solid4_Radius;
	INT Solid4_Falloff;
	INT Solid5_Strength;
	INT Solid5_Radius;
	INT Solid5_Falloff;
	INT Noisy1_Strength;
	INT Noisy1_Radius;
	INT Noisy1_Falloff;
	INT Noisy2_Strength;
	INT Noisy2_Radius;
	INT Noisy2_Falloff;
	INT Noisy3_Strength;
	INT Noisy3_Radius;
	INT Noisy3_Falloff;
	INT Noisy4_Strength;
	INT Noisy4_Radius;
	INT Noisy4_Falloff;
	INT Noisy5_Strength;
	INT Noisy5_Radius;
	INT Noisy5_Falloff;
	INT Current_Tool;
	INT Current_Brush;
	INT Current_Strength;
	INT Current_Radius;
	INT Current_Falloff;
	BITFIELD bSoftSelectEnabled:1;
	BITFIELD bConstrainedEditing:1;
	BITFIELD bShowFoliageMeshes:1;
	BITFIELD bShowDecoarationMeshes:1;
	INT Current_MirrorFlag;
	INT SliderRange_Low_Strength;
	INT SliderRange_High_Strength;
	INT SliderRange_Low_Radius;
	INT SliderRange_High_Radius;
	INT SliderRange_Low_Falloff;
	INT SliderRange_High_Falloff;
	FColor TerrainLayerBrowser_BackgroundColor;
	FColor TerrainLayerBrowser_BackgroundColor2;
	FColor TerrainLayerBrowser_BackgroundColor3;
	FColor TerrainLayerBrowser_SelectedColor;
	FColor TerrainLayerBrowser_SelectedColor2;
	FColor TerrainLayerBrowser_SelectedColor3;
	FColor TerrainLayerBrowser_BorderColor;

	DECLARE_CLASS(UTerrainEditOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UUIEditorOptions : public UObject
{
public:
	FViewportDimension WindowPosition;
	INT DataStoreBrowserSashPosition;
	INT ViewportGutterSize;
	INT VirtualSizeX;
	INT VirtualSizeY;
	BITFIELD bRenderViewportOutline:1;
	BITFIELD bRenderContainerOutline:1;
	BITFIELD bRenderSelectionOutline:1;
	BITFIELD bRenderPerWidgetSelectionOutline:1;
	BITFIELD bRenderTitleSafeRegionOutline:1;
	BITFIELD mViewDrawBkgnd:1;
	BITFIELD mViewDrawGrid:1;
	BITFIELD bViewShowWireframe:1;
	BITFIELD bSnapToGrid:1;
	BITFIELD bShowDockHandles:1;
	INT ToolMode;
	INT GridSize;

	DECLARE_CLASS(UUIEditorOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UKismetBindings : public UObject
{
public:
	TArrayNoInit<FKismetKeyBind> Bindings;
	TArrayNoInit<FKismetCommentPreset> CommentPresets;

	DECLARE_CLASS(UKismetBindings,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
};

class UUnrealEdKeyBindings : public UObject
{
public:
	TArrayNoInit<FEditorKeyBinding> KeyBindings;

	DECLARE_CLASS(UUnrealEdKeyBindings,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("EditorKeyBindings"); }
};

struct FEditorCommandCategory
{
	FName Parent;
	FName Name;
};

struct FEditorCommand
{
	FName Parent;
	FName CommandName;
	FStringNoInit ExecCommand;
	FStringNoInit Description;
};

class UUnrealEdOptions : public UObject
{
public:
	TArrayNoInit<FEditorCommandCategory> EditorCategories;
	TArrayNoInit<FEditorCommand> EditorCommands;
	UUnrealEdKeyBindings* EditorKeyBindings;
	TMap<FName, INT> CommandMap;

	DECLARE_CLASS(UUnrealEdOptions,UObject,CLASS_Config,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }

	void GenerateCommandMap();
	UBOOL IsKeyBound(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet);
	void BindKey(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName Command);
	void ExecuteBinding(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet);
	FString GetExecCommand(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet);
	FName GetCommand(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet);
	FEditorKeyBinding* GetKeyBinding(FName Command);

private:
	const FEditorCommand* FindCommand(FName Command) const;
	const FEditorCommand* FindBoundCommand(FName Key, UBOOL bAlt, UBOOL bCtrl, UBOOL bShift, FName EditorSet) const;
};

#pragma pack(pop)
