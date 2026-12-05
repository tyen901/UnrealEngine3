#pragma once

#include "UnSkeletalMesh.h"

class UASVSkelComponent : public USkeletalMeshComponent
{
	DECLARE_BASE_CLASS(UASVSkelComponent, USkeletalMeshComponent, CLASS_Transient, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UASVSkelComponent)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UASVSkelComponent; }

	FPointer AnimSetViewerPtr;
	BITFIELD bRenderRawSkeleton : 1;
	BITFIELD bDrawMesh : 1;
	SCRIPT_ALIGN;
	FColor BoneColor;

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
};
