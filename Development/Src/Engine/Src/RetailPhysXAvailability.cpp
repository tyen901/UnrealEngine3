#include "EnginePrivate.h"
#include "RetailPhysXAvailability.h"

bool UE3::RetailPhysics::IsSdkDisabledForBringup()
{
#if defined(UE3_RETAIL_PHYSX_UNAVAILABLE)
	return true;
#else
	return false;
#endif
}

#if defined(UE3_RETAIL_PHYSX_UNAVAILABLE)
void InitGameRBPhys()
{
	warnf(NAME_Warning, TEXT("PhysX SDK unavailable in this Faithful bring-up build; rigid-body simulation and physics cooking are disabled."));
}

void DestroyGameRBPhys()
{
}
#endif
