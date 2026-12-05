#pragma once

#include "UnSkeletalMesh.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UFaceFXStudioSkelComponent : public USkeletalMeshComponent
{
	DECLARE_CLASS(UFaceFXStudioSkelComponent, USkeletalMeshComponent, 0, UnrealEd)

	FPointer RenderWidgetUE3Ptr;

	FPrimitiveSceneProxy* CreateSceneProxy() override;
};
