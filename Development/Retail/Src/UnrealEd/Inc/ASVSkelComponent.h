#pragma once

#include "UnSkeletalMesh.h"

class UASVSkelComponent : public USkeletalMeshComponent
{
	DECLARE_CLASS(UASVSkelComponent, USkeletalMeshComponent, CLASS_Transient, UnrealEd)

	FPointer AnimSetViewerPtr;
	BITFIELD bRenderRawSkeleton : 1;
	BITFIELD bDrawMesh : 1;
	SCRIPT_ALIGN;
	FColor BoneColor;

	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
};
