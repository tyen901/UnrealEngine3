#pragma once

#include "EngineMaterialClasses.h"
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

struct FEditorParameterValue
{
	BITFIELD bOverride:1;
	FName ParameterName;
	FGuid ExpressionId;
};

struct FComponentMaskParameter
{
	BITFIELD R:1;
	BITFIELD G:1;
	BITFIELD B:1;
	BITFIELD A:1;
};

struct FEditorVectorParameterValue : public FEditorParameterValue
{
	FLinearColor ParameterValue;
};

struct FEditorScalarParameterValue : public FEditorParameterValue
{
	FLOAT ParameterValue;
};

struct FEditorTextureParameterValue : public FEditorParameterValue
{
	UTexture* ParameterValue;
};

struct FEditorFontParameterValue : public FEditorParameterValue
{
	UFont* FontValue;
	INT FontPage;
};

struct FEditorStaticSwitchParameterValue : public FEditorParameterValue
{
	BITFIELD ParameterValue:1;
};

struct FEditorStaticComponentMaskParameterValue : public FEditorParameterValue
{
	FComponentMaskParameter ParameterValue;
};

class UMaterialEditorInstanceConstant : public UObject
{
public:
	UPhysicalMaterial* PhysMaterial;
	BITFIELD BakerColorOverride:1;
	BITFIELD BakerBleedBounceAmountOverride:1;
	BITFIELD BakerBleedEmissiveAmountOverride:1;
	BITFIELD BakerAlphaOverride:1;
	BITFIELD BakerAlphaTextureOverride:1;
	FColor BakerColor;
	FLOAT BakerBleedBounceAmount;
	FLOAT BakerBleedEmissiveAmount;
	FLOAT BakerAlpha;
	UTexture* BakerAlphaTexture;
	UMaterialInterface* Parent;
	TArrayNoInit<FEditorVectorParameterValue> VectorParameterValues;
	TArrayNoInit<FEditorScalarParameterValue> ScalarParameterValues;
	TArrayNoInit<FEditorTextureParameterValue> TextureParameterValues;
	TArrayNoInit<FEditorFontParameterValue> FontParameterValues;
	TArrayNoInit<FEditorStaticSwitchParameterValue> StaticSwitchParameterValues;
	TArrayNoInit<FEditorStaticComponentMaskParameterValue> StaticComponentMaskParameterValues;
	UMaterialInstanceConstant* SourceInstance;
	TArrayNoInit<FGuid> VisibleExpressions;

	DECLARE_CLASS(UMaterialEditorInstanceConstant,UObject,0,UnrealEd)
	void SetSourceInstance(UMaterialInstanceConstant* Instance);
	void RegenerateArrays();
	void CopyToSourceInstance();
	void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
};

struct FEditorParameterValueOverTime
{
	FGuid ExpressionId;
	BITFIELD bOverride:1;
	FName ParameterName;
	BITFIELD bLoop:1;
	BITFIELD bAutoActivate:1;
	FLOAT CycleTime;
	BITFIELD bNormalizeTime:1;
	FLOAT OffsetTime;
	BITFIELD bOffsetFromEnd:1;
};

struct FComponentMaskParameterOverTime
{
	BITFIELD R:1;
	BITFIELD G:1;
	BITFIELD B:1;
	BITFIELD A:1;
};

struct FEditorVectorParameterValueOverTime : public FEditorParameterValueOverTime
{
	FLinearColor ParameterValue;
	FInterpCurveVector ParameterValueCurve;
};

struct FEditorScalarParameterValueOverTime : public FEditorParameterValueOverTime
{
	FLOAT ParameterValue;
	FInterpCurveFloat ParameterValueCurve;
};

struct FEditorTextureParameterValueOverTime : public FEditorParameterValueOverTime
{
	UTexture* ParameterValue;
};

struct FEditorFontParameterValueOverTime : public FEditorParameterValueOverTime
{
	UFont* FontValue;
	INT FontPage;
};

struct FEditorStaticSwitchParameterValueOverTime : public FEditorParameterValueOverTime
{
	BITFIELD ParameterValue:1;
};

struct FEditorStaticComponentMaskParameterValueOverTime : public FEditorParameterValueOverTime
{
	FComponentMaskParameterOverTime ParameterValue;
};

class UMaterialEditorInstanceTimeVarying : public UObject
{
public:
	UPhysicalMaterial* PhysMaterial;
	UMaterialInterface* Parent;
	BITFIELD BakerColorOverride:1;
	BITFIELD BakerBleedBounceAmountOverride:1;
	BITFIELD BakerBleedEmissiveAmountOverride:1;
	BITFIELD BakerAlphaOverride:1;
	BITFIELD BakerAlphaTextureOverride:1;
	BITFIELD bAutoActivateAll:1;
	FColor BakerColor;
	FLOAT BakerBleedBounceAmount;
	FLOAT BakerBleedEmissiveAmount;
	FLOAT BakerAlpha;
	UTexture* BakerAlphaTexture;
	TArrayNoInit<FEditorVectorParameterValueOverTime> VectorParameterValues;
	TArrayNoInit<FEditorScalarParameterValueOverTime> ScalarParameterValues;
	TArrayNoInit<FEditorTextureParameterValueOverTime> TextureParameterValues;
	TArrayNoInit<FEditorFontParameterValueOverTime> FontParameterValues;
	TArrayNoInit<FEditorStaticSwitchParameterValueOverTime> StaticSwitchParameterValues;
	TArrayNoInit<FEditorStaticComponentMaskParameterValueOverTime> StaticComponentMaskParameterValues;
	UMaterialInstanceTimeVarying* SourceInstance;
	TArrayNoInit<FGuid> VisibleExpressions;

	DECLARE_CLASS(UMaterialEditorInstanceTimeVarying,UObject,0,UnrealEd)
	void SetSourceInstance(UMaterialInstanceTimeVarying* Instance);
	void RegenerateArrays();
	void CopyToSourceInstance();
	void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
};

