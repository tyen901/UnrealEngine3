#include "EnginePrivate.h"
#include "EnginePhysicsClasses.h"

#if UE3_RETAIL_TD
#if WITH_NOVODEX && !defined(UE3_RETAIL_PHYSX_UNAVAILABLE)
#include "UnNovodexSupport.h"
#endif

IMPLEMENT_CLASS(UPhysicalMaterial);
IMPLEMENT_CLASS(UPhysicalMaterialPropertyBase);

#if PLATFORM_32BITS
static_assert(sizeof(UPhysicalMaterial) == 0x98);
static_assert(sizeof(UPhysicalMaterialPropertyBase) == 0x3c);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(UPhysicalMaterial, MaterialIndex) == 0x3c);
static_assert(offsetof(UPhysicalMaterial, Parent) == 0x90);
static_assert(offsetof(UPhysicalMaterial, PhysicalMaterialProperty) == 0x94);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#endif

void UPhysicalMaterial::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
#if WITH_NOVODEX && !defined(UE3_RETAIL_PHYSX_UNAVAILABLE)
	if (GWorld && GWorld->RBPhysScene)
	{
		FRBPhysScene* Scene = GWorld->RBPhysScene;
		const UINT MaterialIndex = Scene->FindPhysMaterialIndex(this);
		if (NxScene* PrimaryScene = Scene->GetNovodexPrimaryScene())
		{
			NxMaterial* Material = PrimaryScene->getMaterialFromIndex(MaterialIndex);
			Material->setDynamicFriction(Friction);
			Material->setStaticFriction(Friction);
			Material->setRestitution(Restitution);
		}
	}
#endif

	UPhysicalMaterial* Slow = this;
	UPhysicalMaterial* Fast = this;
	while (Fast && Fast->Parent)
	{
		Slow = Slow->Parent;
		Fast = Fast->Parent->Parent;
		if (Fast && Slow == Fast)
		{
			appMsgf(AMT_OK, TEXT("%s"), *LocalizeUnrealEd("Error_PhysicalMaterialCycleInHierarchy"));
			Parent = NULL;
			break;
		}
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

UBOOL UPhysicalMaterial::Rename(const TCHAR* InName, UObject* NewOuter, ERenameFlags Flags)
{
	// Repair older material packages that made the inline property a sibling.
	if (PhysicalMaterialProperty && PhysicalMaterialProperty->GetOuter() == GetOuter())
	{
		for (TFieldIterator<UObjectProperty> It(PhysicalMaterialProperty->GetClass()); It; ++It)
		{
			UObject* Value = *reinterpret_cast<UObject**>(reinterpret_cast<BYTE*>(PhysicalMaterialProperty) + It->Offset);
			if (Value && Value->GetOuter() == GetOuter())
			{
				Value->Rename(NULL, PhysicalMaterialProperty);
			}
		}
		if (!PhysicalMaterialProperty->Rename(*MakeUniqueObjectName(this, PhysicalMaterialProperty->GetClass()).ToString(), this))
		{
			return FALSE;
		}
	}
	return Super::Rename(InName, NewOuter, Flags);
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace UE3::RetailEngine
{
UClass* StaticClassPhysicalMaterial()
{
	return UPhysicalMaterial::StaticClass();
}

UClass* StaticClassPhysicalMaterialPropertyBase()
{
	return UPhysicalMaterialPropertyBase::StaticClass();
}
}
#endif
#endif
