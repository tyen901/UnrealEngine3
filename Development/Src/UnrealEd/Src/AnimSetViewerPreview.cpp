#include "EnginePrivate.h"
#include "UnSkeletalDebugDraw.h"
#include "../../../Retail/Src/UnrealEd/Inc/ASVSkelComponent.h"

IMPLEMENT_CLASS(UASVSkelComponent);

static_assert(sizeof(UASVSkelComponent) == 0x460);
static_assert(offsetof(UASVSkelComponent, AnimSetViewerPtr) == 0x450);
static_assert(offsetof(UASVSkelComponent, BoneColor) == 0x458);

namespace
{
class FASVSkelSceneProxy : public FSkeletalMeshSceneProxy
{
public:
	explicit FASVSkelSceneProxy(const UASVSkelComponent* InComponent)
		: FSkeletalMeshSceneProxy(InComponent, InComponent->BoneColor)
		, Component(InComponent)
	{
	}

	virtual void DrawDynamicElements(FPrimitiveDrawInterface* PDI, const FSceneView* View, UINT DPGIndex, DWORD Flags) override
	{
		if (Component->bDrawMesh)
		{
			FSkeletalMeshSceneProxy::DrawDynamicElements(PDI, View, DPGIndex, Flags);
		}
		else if (bDisplayBones)
		{
			const FStaticLODModel& LODModel = SkeletalMesh->LODModels(GetCurrentLODIndex());
			FMatrix LocalToWorld, WorldToLocal;
			GetWorldMatrices(View, LocalToWorld, WorldToLocal);
			DrawSkeletalMeshDebugBones(PDI, LocalToWorld, *SkeletalMesh, Component->SpaceBases, LODModel);
		}
	}

	virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* View) override
	{
		FPrimitiveViewRelevance Result = FSkeletalMeshSceneProxy::GetViewRelevance(View);
		Result.SetDPG(SDPG_Foreground, TRUE);
		return Result;
	}

private:
	const UASVSkelComponent* Component;
};
}

FPrimitiveSceneProxy* UASVSkelComponent::CreateSceneProxy()
{
	if (SkeletalMesh && SkeletalMesh->LODModels.IsValidIndex(PredictedLODLevel) && !bHideSkin && MeshObject)
	{
		return ::new FASVSkelSceneProxy(this);
	}
	return NULL;
}

namespace UE3::RetailUnrealEd
{
UClass* StaticClassASVSkelComponent()
{
	return UASVSkelComponent::StaticClass();
}
}
