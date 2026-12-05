#pragma once

#include "EngineAnimClasses.h"
#include "UnSkeletalMesh.h"

class WxAnimTreeEditor;
class WxAnimAimOffsetEditor;

class UAnimNodeEditInfo : public UObject
{
	DECLARE_BASE_CLASS(UAnimNodeEditInfo, UObject, CLASS_Abstract, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UAnimNodeEditInfo)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UAnimNodeEditInfo; }

	UClass* AnimNodeClass;

	virtual void OnDoubleClickNode(UAnimNode*, WxAnimTreeEditor*) {}
	virtual void OnCloseAnimTreeEditor() {}
	virtual UBOOL ShouldDrawWidget() { return FALSE; }
	virtual UBOOL IsRotationWidget() { return TRUE; }
	virtual FMatrix GetWidgetTM() { return FMatrix::Identity; }
	virtual void HandleWidgetDrag(const FQuat&, const FVector&) {}
	virtual void Draw3DInfo(const FSceneView*, FPrimitiveDrawInterface*) {}
};

class UAnimNodeEditInfo_AimOffset : public UAnimNodeEditInfo
{
	DECLARE_BASE_CLASS(UAnimNodeEditInfo_AimOffset, UAnimNodeEditInfo, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UAnimNodeEditInfo_AimOffset)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UAnimNodeEditInfo_AimOffset; }

	WxAnimAimOffsetEditor* EditWindow;
	UAnimNodeAimOffset* EditNode;

	void OnDoubleClickNode(UAnimNode* InNode, WxAnimTreeEditor* InEditor) override;
	void OnCloseAnimTreeEditor() override;
	UBOOL ShouldDrawWidget() override;
	UBOOL IsRotationWidget() override;
	FMatrix GetWidgetTM() override;
	void HandleWidgetDrag(const FQuat& DeltaQuat, const FVector& DeltaTranslate) override;
	void Draw3DInfo(const FSceneView* View, FPrimitiveDrawInterface* PDI) override;
};

class UAnimTreeEdSkelComponent : public USkeletalMeshComponent
{
	DECLARE_BASE_CLASS(UAnimTreeEdSkelComponent, USkeletalMeshComponent, 0, CASTCLASS_None, UnrealEd)
	DECLARE_SERIALIZER_AND_DTOR(UAnimTreeEdSkelComponent)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) UAnimTreeEdSkelComponent; }

	FPointer AnimTreeEdPtr;

	void Render(const FSceneView* View, FPrimitiveDrawInterface* PDI);
	UBOOL LegLineCheck(const FVector& Start, const FVector& End, FVector& HitLocation, FVector& HitNormal) override;
};

static_assert(sizeof(UAnimNodeEditInfo) == 0x40);
static_assert(sizeof(UAnimNodeEditInfo_AimOffset) == 0x48);
static_assert(offsetof(UAnimNodeEditInfo_AimOffset, EditWindow) == 0x40);
static_assert(offsetof(UAnimNodeEditInfo_AimOffset, EditNode) == 0x44);
static_assert(sizeof(UAnimTreeEdSkelComponent) == 0x460);
static_assert(offsetof(UAnimTreeEdSkelComponent, AnimTreeEdPtr) == 0x450);
