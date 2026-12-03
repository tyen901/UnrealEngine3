/*=============================================================================
	DecalMaterial.cpp: Decal material and its rendering resource.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "EngineDecalClasses.h"

IMPLEMENT_CLASS(UDecalMaterial);

#if UE3_RETAIL_TD
static_assert(sizeof(UDecalMaterial) == 0x2bc);

namespace UE3::RetailEngine
{
UClass* StaticClassDecalMaterial()
{
	return UDecalMaterial::StaticClass();
}
}
#endif

/*-----------------------------------------------------------------------------
	FDecalMaterial
-----------------------------------------------------------------------------*/

namespace {

struct FDecalMaterial : public FMaterialResource
{
public:
	FDecalMaterial(UMaterial* InMaterial)
		:	FMaterialResource(InMaterial)
	{}

	virtual UBOOL IsDecalMaterial() const override
	{
		return TRUE;
	}

#if !UE3_RETAIL_TD
	virtual UBOOL IsUsedWithDecals() const override
	{
		return TRUE;
	}
#endif

	virtual UBOOL ShouldCache(EShaderPlatform Platform,const FShaderType* ShaderType,const FVertexFactoryType* VertexFactoryType) const override
	{
		return TRUE;
	}

	/** Entry point for compiling a specific material property.  This must call SetMaterialProperty. */
	INT CompileProperty(EMaterialProperty Property,FMaterialCompiler* Compiler) const override
	{
#if UE3_RETAIL_TD
		Compiler->SetMaterialProperty(Property);
		const INT SelectionColor = Compiler->ComponentMask(
			Compiler->VectorParameter(NAME_SelectionColor,FLinearColor::Black),TRUE,TRUE,TRUE,FALSE);

		switch (Property)
		{
		case MP_EmissiveColor:
		{
			const INT Emissive = Compiler->ForceCast(Material->EmissiveColor.Compile(Compiler,FColor(0,0,0)),MCT_Float3);
			return Compiler->Add(Emissive,SelectionColor);
		}
		case MP_Opacity: return Material->Opacity.Compile(Compiler,1.0f);
		case MP_OpacityMask: return Material->OpacityMask.Compile(Compiler,1.0f);
		case MP_Distortion: return Material->Distortion.Compile(Compiler,FVector2D(0,0));
		case MP_TwoSidedLightingMask:
		{
			const INT LightingColor = Material->TwoSidedLightingColor.Compile(Compiler,FColor(255,255,255));
			const INT Mask = Compiler->ForceCast(Material->TwoSidedLightingMask.Compile(Compiler,0.0f),MCT_Float);
			return Compiler->Mul(Mask,LightingColor);
		}
		case MP_DiffuseColor:
		{
			const INT Unselected = Compiler->Sub(Compiler->Constant(1.0f),SelectionColor);
			const INT Diffuse = Compiler->ForceCast(Material->DiffuseColor.Compile(Compiler,FColor(128,128,128)),MCT_Float3);
			return Compiler->Mul(Diffuse,Unselected);
		}
		case MP_DiffusePower: return Material->DiffusePower.Compile(Compiler,1.0f);
		case MP_SpecularColor: return Material->SpecularColor.Compile(Compiler,FColor(128,128,128));
		case MP_SpecularPower: return Material->SpecularPower.Compile(Compiler,15.0f);
		case MP_Normal:
		{
			constexpr UINT NormalTransformRow0 = 1;
			constexpr UINT NormalTransformRow1 = 2;
			const INT Normal = Material->Normal.Compile(Compiler,FVector(0,0,1));
			const INT NormalXY0 = Compiler->ComponentMask(Normal,TRUE,TRUE,FALSE,FALSE);
			const INT NormalX = Compiler->Dot(Compiler->TextureCoordinate(NormalTransformRow0,FALSE,FALSE),NormalXY0);
			const INT NormalXY1 = Compiler->ComponentMask(Normal,TRUE,TRUE,FALSE,FALSE);
			const INT NormalY = Compiler->Dot(Compiler->TextureCoordinate(NormalTransformRow1,FALSE,FALSE),NormalXY1);
			const INT NormalZ = Compiler->ComponentMask(Normal,FALSE,FALSE,TRUE,FALSE);
			return Compiler->AppendVector(Compiler->AppendVector(NormalX,NormalY),NormalZ);
		}
		case MP_CustomLighting: return Material->CustomLighting.Compile(Compiler,FColor(0,0,0));
		default: return INDEX_NONE;
		}
#else
		// If the property is not active, don't compile it
		if (!IsActiveMaterialProperty(Material, Property))
		{
			return INDEX_NONE;
		}

		const EShaderFrequency ShaderFrequency = GetMaterialPropertyShaderFrequency(Property);
		Compiler->SetMaterialProperty(Property);
		INT SelectionColorIndex = INDEX_NONE;
		if (ShaderFrequency == SF_Pixel)
		{
			SelectionColorIndex = Compiler->Mul(Compiler->ComponentMask(Compiler->VectorParameter(NAME_SelectionColor,FLinearColor::Black),1,1,1,0), Compiler->PerInstanceSelectionMask());
		}

		switch(Property)
		{
		case MP_EmissiveColor:
			return Compiler->Add(Compiler->ForceCast(Material->EmissiveColor.Compile(Compiler,FColor(0,0,0)),MCT_Float3),SelectionColorIndex);
		case MP_Opacity: return Material->Opacity.Compile(Compiler,1.0f);
		case MP_OpacityMask: return Material->OpacityMask.Compile(Compiler,1.0f);
		case MP_Distortion: return Material->Distortion.Compile(Compiler,FVector2D(0,0));
		case MP_TwoSidedLightingMask: return Compiler->Mul(Compiler->ForceCast(Material->TwoSidedLightingMask.Compile(Compiler,0.0f),MCT_Float),Material->TwoSidedLightingColor.Compile(Compiler,FColor(255,255,255)));
		case MP_DiffuseColor:
			return Compiler->Mul(Compiler->ForceCast(Material->DiffuseColor.Compile(Compiler,FColor(128,128,128)),MCT_Float3),Compiler->Sub(Compiler->Constant(1.0f),SelectionColorIndex));
		case MP_DiffusePower: return Material->DiffusePower.Compile(Compiler,1.0f);
		case MP_SpecularColor: return Material->SpecularColor.Compile(Compiler,FColor(0,0,0));
		case MP_SpecularPower: return Material->SpecularPower.Compile(Compiler,15.0f);
		case MP_Normal: return Material->Normal.Compile(Compiler,FVector(0,0,1));
		case MP_CustomLighting: return Material->CustomLighting.Compile(Compiler,FColor(0,0,0));
		case MP_CustomLightingDiffuse: return Material->CustomSkylightDiffuse.Compile(Compiler,FColor(0,0,0));
		case MP_AnisotropicDirection: return Material->AnisotropicDirection.Compile(Compiler,FVector(0,1,0));
		default:
			return INDEX_NONE;
		};
#endif
	}
};

} // namespace

/*-----------------------------------------------------------------------------
	UDecalMaterial
-----------------------------------------------------------------------------*/

FMaterialResource* UDecalMaterial::AllocateResource()
{
	return new FDecalMaterial(this);
}

void UDecalMaterial::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
#if UE3_RETAIL_TD
	bUsedWithSkeletalMesh = TRUE;
#else
	CheckMaterialUsage(MATUSAGE_Decals);
#endif
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UDecalMaterial::PreSave()
{
	Super::PreSave();
#if UE3_RETAIL_TD
	bUsedWithSkeletalMesh = TRUE;
#endif
}

void UDecalMaterial::PostLoad()
{
#if UE3_RETAIL_TD
	bUsedWithSkeletalMesh = TRUE;
#endif
	Super::PostLoad();
}

#if !UE3_RETAIL_TD
void UDecalMaterial::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	// force recompile materials based on decal version
	if( Ar.Ver() < VER_MIN_COMPILEDMATERIAL_DECAL || Ar.LicenseeVer() < LICENSEE_VER_MIN_COMPILEDMATERIAL_DECAL )
	{
		for( INT Idx=0; Idx < MSQ_MAX; Idx++ )
		{
			if( MaterialResources[Idx] != NULL )
			{
				MaterialResources[Idx]->bValidCompilationOutput = FALSE;
			}
		}
	}
}
#endif
