/*=============================================================================
	AssetCreationFactories.cpp: Editor create-new asset factories.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "EngineDecalClasses.h"
#include "EngineLensFlareClasses.h"
#include "EngineParticleClasses.h"
#include "EnginePhysicsClasses.h"
#include "UnTerrain.h"
#include "../Inc/MaterialFactoryNew.h"

#define IMPLEMENT_CREATE_NEW_FACTORY(Name, Asset, Label, ClassFlags, ConstructionClass) \
class U##Name : public UFactory \
{ \
	DECLARE_BASE_CLASS(U##Name, UFactory, ClassFlags, CASTCLASS_None, Editor) \
	DECLARE_SERIALIZER_AND_DTOR(U##Name) \
	DECLARE_INTRINSIC_CONSTRUCTOR(U##Name) \
	enum { IsIntrinsic = (StaticClassFlags & CLASS_Intrinsic) != 0 }; \
	void StaticConstructor() { GetClass()->HideCategories.AddItem(NAME_Object); } \
	void InitializeIntrinsicPropertyValues() \
	{ \
		SupportedClass = U##Asset::StaticClass(); \
		bCreateNew = TRUE; \
		bEditAfterNew = TRUE; \
		Description = TEXT(Label); \
	} \
	UObject* FactoryCreateNew(UClass* Class, UObject* Parent, FName NameOfAsset, EObjectFlags Flags, UObject*, FFeedbackContext*) override \
	{ \
		return StaticConstructObject(ConstructionClass, Parent, NameOfAsset, Flags); \
	} \
}; \
IMPLEMENT_CLASS(U##Name) \
static_assert(sizeof(U##Name) == 0x70); \
namespace UE3::RetailEditor { UClass* StaticClass##Name() { return U##Name::StaticClass(); } }

IMPLEMENT_CREATE_NEW_FACTORY(CurveEdPresetCurveFactoryNew, CurveEdPresetCurve, "CurveEdPresetCurve", CLASS_CollapseCategories, Class)
IMPLEMENT_CREATE_NEW_FACTORY(DecalMaterialFactoryNew, DecalMaterial, "Decal Material", CLASS_CollapseCategories, Class)
IMPLEMENT_CREATE_NEW_FACTORY(TextureCubeFactoryNew, TextureCube, "Cubemap", CLASS_CollapseCategories | CLASS_Intrinsic, Class)
IMPLEMENT_CREATE_NEW_FACTORY(MaterialInstanceConstantFactoryNew, MaterialInstanceConstant, "MaterialInstanceConstant", CLASS_CollapseCategories | CLASS_Intrinsic, Class)
IMPLEMENT_CREATE_NEW_FACTORY(MaterialInstanceTimeVaryingFactoryNew, MaterialInstanceTimeVarying, "MaterialInstanceTimeVarying(WIP)", CLASS_CollapseCategories | CLASS_Intrinsic, Class)
IMPLEMENT_CREATE_NEW_FACTORY(ParticleSystemFactoryNew, ParticleSystem, "ParticleSystem", 0, Class)
IMPLEMENT_CREATE_NEW_FACTORY(PhysicalMaterialFactoryNew, PhysicalMaterial, "Physical Material", 0, Class)
IMPLEMENT_CREATE_NEW_FACTORY(PostProcessFactoryNew, PostProcessChain, "Post Process Effect", 0, Class)
IMPLEMENT_CREATE_NEW_FACTORY(TerrainLayerSetupFactoryNew, TerrainLayerSetup, "TerrainLayerSetup", CLASS_CollapseCategories, Class)
IMPLEMENT_CREATE_NEW_FACTORY(TerrainMaterialFactoryNew, TerrainMaterial, "TerrainMaterial", CLASS_CollapseCategories, Class)
IMPLEMENT_CREATE_NEW_FACTORY(LensFlareFactoryNew, LensFlare, "LensFlare", 0, ULensFlare::StaticClass())
IMPLEMENT_CREATE_NEW_FACTORY(SoundCueFactoryNew, SoundCue, "SoundCue", 0, USoundCue::StaticClass())

#undef IMPLEMENT_CREATE_NEW_FACTORY

void UMaterialFactoryNew::StaticConstructor()
{
	new(GetClass()->HideCategories) FName(NAME_Object);
}

void UMaterialFactoryNew::InitializeIntrinsicPropertyValues()
{
	SupportedClass		= UMaterial::StaticClass();
	bCreateNew			= TRUE;
	bEditAfterNew		= TRUE;
	Description = TEXT("Material");
}

UObject* UMaterialFactoryNew::FactoryCreateNew(UClass* Class,UObject* InParent,FName Name,EObjectFlags Flags,UObject* Context,FFeedbackContext* Warn)
{
	return StaticConstructObject(Class,InParent,Name,Flags);
}

IMPLEMENT_CLASS(UMaterialFactoryNew);
static_assert(sizeof(UMaterialFactoryNew) == 0x70);

namespace UE3::RetailEditor
{
UClass* StaticClassMaterialFactoryNew() { return UMaterialFactoryNew::StaticClass(); }
}

static_assert(sizeof(UCurveEdPresetCurve) == 0x54);
static_assert(sizeof(UDecalMaterial) == 0x2bc);
