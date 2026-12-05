#include "EnginePrivate.h"
#include "RetailThumbnailRenderers.h"
#include "RetailThumbnailManager.h"

static_assert(sizeof(FThumbnailRenderingInfo) == 0x40);
static_assert(sizeof(UThumbnailManager) == 0xc8);
static_assert(offsetof(UThumbnailManager, RenderableThumbnailTypes) == 0x3c);
static_assert(offsetof(UThumbnailManager, NotSupported) == 0x60);
static_assert(offsetof(UThumbnailManager, ThumbnailBackgroundSolidMatInst) == 0xc4);

void UThumbnailManager::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.IsObjectReferenceCollector())
	{
		Ar << BackgroundComponent << SMPreviewComponent << SKPreviewComponent;
		Ar << TexPropCube << TexPropSphere << TexPropCylinder << TexPropPlane;
		Ar << ThumbnailBackground << ThumbnailBackgroundSolid << ThumbnailBackgroundSolidMatInst;
	}
	bMapNeedsUpdate = TRUE;
}

void UThumbnailManager::FinishDestroy()
{
	if (RenderInfoMap)
	{
		RenderInfoMap->Empty();
		delete RenderInfoMap;
	}
	if (ArchetypeRenderInfoMap)
	{
		delete ArchetypeRenderInfoMap;
		ArchetypeRenderInfoMap = NULL;
	}
	Super::FinishDestroy();
}


IMPLEMENT_CLASS(UThumbnailManager);
namespace UE3::RetailUnrealEd
{
UClass* StaticClassThumbnailManager() { return UThumbnailManager::StaticClass(); }
}

void UThumbnailManager::Initialize()
{
	if (bIsInitialized) return;

	if (!TexPropCube)
		TexPropCube = LoadObject<UStaticMesh>(NULL, TEXT("EditorMeshes.TexPropCube"), NULL, LOAD_None, NULL);
	if (!TexPropSphere)
		TexPropSphere = LoadObject<UStaticMesh>(NULL, TEXT("EditorMeshes.TexPropSphere"), NULL, LOAD_None, NULL);
	if (!TexPropCylinder)
		TexPropCylinder = LoadObject<UStaticMesh>(NULL, TEXT("EditorMeshes.TexPropCylinder"), NULL, LOAD_None, NULL);
	if (!TexPropPlane)
		TexPropPlane = LoadObject<UStaticMesh>(NULL, TEXT("EditorMeshes.TexPropPlane"), NULL, LOAD_None, NULL);
	if (!ThumbnailBackground)
		ThumbnailBackground = LoadObject<UMaterial>(NULL, TEXT("EditorMaterials.ThumbnailBack"), NULL, LOAD_None, NULL);
	if (!ThumbnailBackgroundSolid)
		ThumbnailBackgroundSolid = LoadObject<UMaterial>(NULL, TEXT("EditorMaterials.ThumbnailSolid"), NULL, LOAD_None, NULL);
	if (!ThumbnailBackgroundSolidMatInst)
		ThumbnailBackgroundSolidMatInst = LoadObject<UMaterialInstanceConstant>(NULL, TEXT("EditorMaterials.ThumbnailSolid_MATInst"), NULL, LOAD_None, NULL);

	auto InitializeRenderTypes = [](TArray<FThumbnailRenderingInfo>& Types)
	{
		for (INT Index = 0; Index < Types.Num(); ++Index)
		{
			FThumbnailRenderingInfo& Info = Types(Index);
			if (Info.ClassNeedingThumbnailName.Len())
				Info.ClassNeedingThumbnail = LoadObject<UClass>(NULL, *Info.ClassNeedingThumbnailName, NULL, LOAD_None, NULL);
			if (Info.RendererClassName.Len())
			{
				if (UClass* Class = LoadObject<UClass>(NULL, *Info.RendererClassName, NULL, LOAD_None, NULL))
				{
					Info.Renderer = ConstructObject<UThumbnailRenderer>(Class);
					if (Class->IsChildOf(UIconThumbnailRenderer::StaticClass()))
						static_cast<UIconThumbnailRenderer*>(Info.Renderer)->IconName = Info.IconName;
				}
			}
			if (Info.LabelRendererClassName.Len())
			{
				if (UClass* Class = LoadObject<UClass>(NULL, *Info.LabelRendererClassName, NULL, LOAD_None, NULL))
					Info.LabelRenderer = ConstructObject<UThumbnailLabelRenderer>(Class);
			}
		}
	};
	InitializeRenderTypes(RenderableThumbnailTypes);
	InitializeRenderTypes(ArchetypeRenderableThumbnailTypes);
	bIsInitialized = TRUE;
}

FThumbnailRenderingInfo* UThumbnailManager::GetRenderingInfo(UObject* Object)
{
	if (bMapNeedsUpdate)
	{
		if (RenderInfoMap)
			RenderInfoMap->Empty();
		if (ArchetypeRenderInfoMap)
			ArchetypeRenderInfoMap->Empty();
		bMapNeedsUpdate = FALSE;
	}

	check(Object);
	const UBOOL bArchetype = Object->IsTemplate(RF_ArchetypeObject);
	FClassToRenderInfoMap*& Map = bArchetype ? ArchetypeRenderInfoMap : RenderInfoMap;
	if (!Map)
		Map = new FClassToRenderInfoMap;

	UClass* ObjectClass = Object->GetClass();
	FThumbnailRenderingInfo* Info = Map->FindRef(ObjectClass);
	if (!Info)
	{
		TArray<FThumbnailRenderingInfo>& Types = bArchetype ? ArchetypeRenderableThumbnailTypes : RenderableThumbnailTypes;
		for (INT Index = 0; Index < Types.Num(); ++Index)
		{
			FThumbnailRenderingInfo& Candidate = Types(Index);
			if (ObjectClass->IsChildOf(Candidate.ClassNeedingThumbnail) &&
				Candidate.Renderer && Candidate.Renderer->SupportsThumbnailRendering(Object, FALSE))
			{
				Info = &Candidate;
				break;
			}
		}
		Map->Set(ObjectClass, Info ? Info : &NotSupported);
	}

	if (Info == &NotSupported || (Info && Info->Renderer &&
		!Info->Renderer->SupportsThumbnailRendering(Object, TRUE)))
		return NULL;
	return Info;
}
