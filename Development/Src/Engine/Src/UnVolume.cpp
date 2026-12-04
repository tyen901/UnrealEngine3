/*=============================================================================
	UnVolume.cpp: Volume queries and native registration.
=============================================================================*/

#include "EnginePrivate.h"

IMPLEMENT_CLASS(AGravityVolume);

void AVolume::SetVolumes()
{
}

void AVolume::SetVolumes(const TArray<AVolume*>& Volumes)
{
}

void APhysicsVolume::SetZone( UBOOL bTest, UBOOL bForceRefresh )
{
	if( bDeleteMe )
	{
		return;
	}

	PhysicsVolume = this;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	Register();
#endif
}

FLOAT APhysicsVolume::GetGravityZ()
{
	return GWorld->GetGravityZ();
}

FVector APhysicsVolume::GetZoneVelocityForActor(AActor *TheActor)
{
	return ZoneVelocity;
}

UBOOL APhysicsVolume::WillHurt(APawn *P)
{
	if (!bPainCausing || DamagePerSec <= 0)
	{
		return FALSE;
	}
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (bAIShouldIgnorePain)
	{
		return FALSE;
	}
#endif

	return P->HurtByDamageType(DamageType);
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
INT AVolume::Encompasses(FVector Point)
{
	const FVector Extent(0.f);
#else
INT AVolume::Encompasses(FVector Point, FVector Extent)
{
	if (!CollisionComponent)
	{
		return FALSE;
	}
#endif

	FCheckResult Hit(1.f);
	if (Brush)
	{
		return !Brush->PointCheck(Hit, this, NULL, Point, Extent);
	}
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (!CollisionComponent || CollisionComponent->IsA(UBrushComponent::StaticClass()))
	{
		return FALSE;
	}
#endif
	return !CollisionComponent->PointCheck(Hit, Point, Extent, 0);
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(AGravityVolume) == 0x23c);
static_assert(offsetof(AGravityVolume, GravityZ) == 0x238);

namespace UE3::RetailEngine
{
UClass* StaticClassGravityVolume()
{
	return AGravityVolume::StaticClass();
}
}

namespace
{
const Native* FindVolumeNative(const TCHAR* Name)
{
	static const Native Encompasses = static_cast<Native>(&AVolume::execEncompasses);
	return appStrcmp(Name, TEXT("intAVolumeexecEncompasses")) == 0 ? &Encompasses : NULL;
}

const Native* FindPhysicsVolumeNative(const TCHAR* Name)
{
	static const Native GetGravityZ = static_cast<Native>(&AActor::execGetGravityZ);
	return appStrcmp(Name, TEXT("intAPhysicsVolumeexecGetGravityZ")) == 0 ? &GetGravityZ : NULL;
}
}

void InitializeRetailVolumeRegistrant(INT& Lookup)
{
	AVolume::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindVolumeNative);
}

void InitializeRetailPhysicsVolumeRegistrant(INT& Lookup)
{
	APhysicsVolume::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindPhysicsVolumeNative);
}
#endif
