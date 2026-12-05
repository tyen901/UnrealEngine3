#pragma once

#pragma pack(push, 4)

struct FThumbnailRenderingInfo
{
	FStringNoInit ClassNeedingThumbnailName;
	UClass* ClassNeedingThumbnail;
	FStringNoInit RendererClassName;
	class UThumbnailRenderer* Renderer;
	FStringNoInit LabelRendererClassName;
	class UThumbnailLabelRenderer* LabelRenderer;
	FColor BorderColor;
	FStringNoInit IconName;
};

class UThumbnailManager : public UObject
{
	DECLARE_BASE_CLASS(UThumbnailManager, UObject, CLASS_Config, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UThumbnailManager)
	DECLARE_INTRINSIC_CONSTRUCTOR(UThumbnailManager)
	enum { IsIntrinsic = 0 };

	typedef TMap<UClass*, FThumbnailRenderingInfo*> FClassToRenderInfoMap;

	TArrayNoInit<FThumbnailRenderingInfo> RenderableThumbnailTypes;
	TArrayNoInit<FThumbnailRenderingInfo> ArchetypeRenderableThumbnailTypes;
	BITFIELD bIsInitialized:1;
	BITFIELD bMapNeedsUpdate:1;
	BITFIELD bPSysRealTime:1;
	FClassToRenderInfoMap* RenderInfoMap;
	FClassToRenderInfoMap* ArchetypeRenderInfoMap;
	FThumbnailRenderingInfo NotSupported;
	class UStaticMeshComponent* BackgroundComponent;
	class UStaticMeshComponent* SMPreviewComponent;
	class USkeletalMeshComponent* SKPreviewComponent;
	class UStaticMesh* TexPropCube;
	class UStaticMesh* TexPropSphere;
	class UStaticMesh* TexPropCylinder;
	class UStaticMesh* TexPropPlane;
	class UMaterial* ThumbnailBackground;
	class UMaterial* ThumbnailBackgroundSolid;
	class UMaterialInstanceConstant* ThumbnailBackgroundSolidMatInst;

	static const TCHAR* StaticConfigName() { return TEXT("Editor"); }

	void FinishDestroy() override;
	void Serialize(FArchive& Ar) override;
	void Initialize();
	FThumbnailRenderingInfo* GetRenderingInfo(UObject* Object);
};

#pragma pack(pop)
