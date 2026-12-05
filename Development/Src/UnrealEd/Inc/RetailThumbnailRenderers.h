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

class UIconThumbnailRenderer : public UThumbnailRenderer
{
	DECLARE_CLASS(UIconThumbnailRenderer,UThumbnailRenderer,0,UnrealEd)
	FStringNoInit IconName;
	UTexture2D* Icon;
	UTexture2D* GetIcon();
	void GetThumbnailSize(UObject*, EThumbnailPrimType, FLOAT Zoom, DWORD& Width, DWORD& Height) override;
	void Draw(UObject*, EThumbnailPrimType, INT X, INT Y, DWORD Width, DWORD Height, FRenderTarget*, FCanvas* Canvas, EThumbnailBackgroundType) override;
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
DECLARE_THUMBNAIL_LABEL(AnimSetLabelRenderer)
DECLARE_THUMBNAIL_LABEL(AnimTreeLabelRenderer)
DECLARE_THUMBNAIL_LABEL(PostProcessLabelRenderer)
DECLARE_THUMBNAIL_LABEL(SkeletalMeshLabelRenderer)
#undef DECLARE_THUMBNAIL_LABEL

#pragma pack(pop)
