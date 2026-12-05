#pragma once

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

#pragma pack(push, 4)

enum EThumbnailPrimType { TPT_None, TPT_Sphere, TPT_Cube, TPT_Plane, TPT_Cylinder, TPT_MAX };
enum EThumbnailBackgroundType { TBT_None, TBT_DefaultBackground, TBT_SolidBackground, TBT_MAX };

class UThumbnailRenderer : public UObject
{
	DECLARE_ABSTRACT_CLASS(UThumbnailRenderer,UObject,0,UnrealEd)
	virtual UBOOL SupportsThumbnailRendering(UObject*, UBOOL) { return TRUE; }
	virtual void GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT, DWORD&, DWORD&)
		PURE_VIRTUAL(UThumbnailRenderer::GetThumbnailSize,);
	virtual void Draw(UObject*, EThumbnailPrimType, INT, INT, DWORD, DWORD, FRenderTarget*, FCanvas*, EThumbnailBackgroundType)
		PURE_VIRTUAL(UThumbnailRenderer::Draw,);
};

class UTextureThumbnailRenderer : public UThumbnailRenderer
{
	DECLARE_CLASS(UTextureThumbnailRenderer,UThumbnailRenderer,0,UnrealEd)
	void GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class ULensFlareThumbnailRenderer : public UTextureThumbnailRenderer
{
	DECLARE_CLASS(ULensFlareThumbnailRenderer,UTextureThumbnailRenderer,0,UnrealEd)
	UTexture2D* NoImage;
	UTexture2D* OutOfDate;

	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
	void GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UDefaultSizedThumbnailRenderer : public UThumbnailRenderer
{
	DECLARE_ABSTRACT_CLASS(UDefaultSizedThumbnailRenderer,UThumbnailRenderer,CLASS_Config,UnrealEd)
	INT DefaultSizeX;
	INT DefaultSizeY;
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
	void GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT Zoom,DWORD& Width,DWORD& Height) override;
};

class UMaterialInstanceThumbnailRenderer : public UDefaultSizedThumbnailRenderer
{
	DECLARE_CLASS(UMaterialInstanceThumbnailRenderer,UDefaultSizedThumbnailRenderer,CLASS_Config,UnrealEd)
	void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType Background) override;
};

class UIconThumbnailRenderer : public UThumbnailRenderer
{
	DECLARE_CLASS(UIconThumbnailRenderer,UThumbnailRenderer,0,UnrealEd)
	FStringNoInit IconName;
	UTexture2D* Icon;
	UTexture2D* GetIcon();
	void GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject*, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UArchetypeThumbnailRenderer : public UIconThumbnailRenderer
{
	DECLARE_CLASS(UArchetypeThumbnailRenderer,UIconThumbnailRenderer,0,UnrealEd)
	UBOOL SupportsThumbnailRendering(UObject* Object, UBOOL bCheckObjectState) override;
};

class UFontThumbnailRenderer : public UTextureThumbnailRenderer
{
	DECLARE_CLASS(UFontThumbnailRenderer,UTextureThumbnailRenderer,0,UnrealEd)
	void GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UTextureCubeThumbnailRenderer : public UTextureThumbnailRenderer
{
	DECLARE_CLASS(UTextureCubeThumbnailRenderer,UTextureThumbnailRenderer,0,UnrealEd)
	void GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UPrefabThumbnailRenderer : public UIconThumbnailRenderer
{
	DECLARE_CLASS(UPrefabThumbnailRenderer,UIconThumbnailRenderer,0,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
	void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType Background) override;
};

class UUISceneThumbnailRenderer : public UIconThumbnailRenderer
{
	DECLARE_CLASS(UUISceneThumbnailRenderer,UIconThumbnailRenderer,0,UnrealEd)
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
	void Draw(UObject* Object, EThumbnailPrimType PrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType Background) override;
};

class UParticleSystemThumbnailRenderer : public UTextureThumbnailRenderer
{
	DECLARE_CLASS(UParticleSystemThumbnailRenderer,UTextureThumbnailRenderer,0,UnrealEd)
	UTexture2D* NoImage;
	UTexture2D* OutOfDate;
	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }
	void GetThumbnailSize(UObject* Object, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UStaticMeshThumbnailRenderer : public UDefaultSizedThumbnailRenderer
{
	DECLARE_CLASS(UStaticMeshThumbnailRenderer,UDefaultSizedThumbnailRenderer,CLASS_Config,UnrealEd)
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class USkeletalMeshThumbnailRenderer : public UDefaultSizedThumbnailRenderer
{
	DECLARE_CLASS(USkeletalMeshThumbnailRenderer,UDefaultSizedThumbnailRenderer,CLASS_Config,UnrealEd)
	void Draw(UObject* Object, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget* Target, FCanvas* Canvas, EThumbnailBackgroundType) override;
};

class UThumbnailLabelRenderer : public UObject
{
	DECLARE_ABSTRACT_CLASS(UThumbnailLabelRenderer,UObject,0,UnrealEd)
	virtual void BuildLabelList(UObject*, TArray<FString>&) PURE_VIRTUAL(UThumbnailLabelRenderer::BuildLabelList,);
	virtual void GetThumbnailLabelSize(UObject*, UFont*, FRenderTarget*, FCanvas*, DWORD&, DWORD&);
	virtual void DrawThumbnailLabels(UObject*, UFont*, INT, INT, FRenderTarget*, FCanvas*, const FColor&);
};

#define DECLARE_THUMBNAIL_LABEL(Name) \
class U##Name : public UThumbnailLabelRenderer \
{ \
	DECLARE_CLASS(U##Name,UThumbnailLabelRenderer,0,UnrealEd) \
	void BuildLabelList(UObject* Object, TArray<FString>& Labels) override; \
};

DECLARE_THUMBNAIL_LABEL(GenericThumbnailLabelRenderer)
DECLARE_THUMBNAIL_LABEL(MaterialInstanceLabelRenderer)
DECLARE_THUMBNAIL_LABEL(AnimSetLabelRenderer)
DECLARE_THUMBNAIL_LABEL(AnimTreeLabelRenderer)
DECLARE_THUMBNAIL_LABEL(PostProcessLabelRenderer)
DECLARE_THUMBNAIL_LABEL(SkeletalMeshLabelRenderer)
DECLARE_THUMBNAIL_LABEL(PhysicsAssetLabelRenderer)
DECLARE_THUMBNAIL_LABEL(SoundLabelRenderer)
DECLARE_THUMBNAIL_LABEL(StaticMeshLabelRenderer)
#undef DECLARE_THUMBNAIL_LABEL

class UFracturedStaticMeshLabelRenderer : public UStaticMeshLabelRenderer
{
	DECLARE_CLASS(UFracturedStaticMeshLabelRenderer,UStaticMeshLabelRenderer,0,UnrealEd)
	void BuildLabelList(UObject* Object, TArray<FString>& Labels) override;
};

class UMemCountThumbnailLabelRenderer : public UThumbnailLabelRenderer
{
	DECLARE_CLASS(UMemCountThumbnailLabelRenderer,UThumbnailLabelRenderer,0,UnrealEd)
	UThumbnailLabelRenderer* AggregatedLabelRenderer;
	void BuildLabelList(UObject* Object, TArray<FString>& Labels) override;
	void GetThumbnailLabelSize(UObject* Object, UFont* Font, FRenderTarget*, FCanvas* Canvas, DWORD& Width, DWORD& Height) override;
};

#pragma pack(pop)
