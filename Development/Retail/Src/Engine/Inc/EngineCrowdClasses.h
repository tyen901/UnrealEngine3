#pragma once

class ACrowdAttractor : public AActor
{
public:
	FLOAT Attraction;
	BITFIELD bAttractorEnabled : 1;
	BITFIELD bAttractionFalloff : 1;
	BITFIELD bActionAtThisAttractor : 1;
	BITFIELD bKillWhenReached : 1;
	FLOAT ActionRadiusScale;
	UCylinderComponent* CylinderComponent;
	FLOAT AttractionRadius;
	FLOAT AttractionHeight;
	FLOAT KillDist;
	AActor* ActionTarget;

	enum ECrowdAttractorMode
	{
		ECAM_MoveTarget,
		ECAM_Repulsor,
		ECAM_MAX,
	};
	BYTE Mode;

	void PostLoad() override;
	void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	void EditorApplyScale(const FVector& DeltaScale, const FMatrix& ScaleMatrix, const FVector* PivotLocation,
		UBOOL bAltDown, UBOOL bShiftDown, UBOOL bCtrlDown) override;

	DECLARE_BASE_CLASS(ACrowdAttractor, AActor, CLASS_Placeable, CASTCLASS_None, Engine)
	DECLARE_SERIALIZER_AND_DTOR(ACrowdAttractor)
	enum { IsIntrinsic = 0 };
	static void InternalConstructor(void* Mem) { new (static_cast<EInternal*>(Mem)) ACrowdAttractor; }
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};
