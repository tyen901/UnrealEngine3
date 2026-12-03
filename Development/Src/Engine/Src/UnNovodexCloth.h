#ifndef _INC_UNNOVODEXCLOTH
#define _INC_UNNOVODEXCLOTH

#if WITH_NOVODEX && !NX_DISABLE_CLOTH
class NxClothMesh;

// Wait for dependent cloth instances to be released before destroying their meshes.
extern TArray<NxClothMesh*> GNovodexPendingKillClothMesh;
#endif

#endif
