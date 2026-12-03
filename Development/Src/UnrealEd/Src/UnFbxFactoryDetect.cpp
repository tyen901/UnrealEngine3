#include "UnrealEd.h"

#if WITH_FBX

#include "Factories.h"
#include "UnFbxSource.h"

UBOOL UFbxFactory::DetectImportType(const FFilename& InFilename)
{
	switch (UnFbx::DetectSourceMesh(TCHAR_TO_UTF8(*InFilename)))
	{
	case UnFbx::ESourceMeshKind::Static:
		ImportUI->MeshTypeToImport = 0;
		return TRUE;
	case UnFbx::ESourceMeshKind::Deformed:
		ImportUI->MeshTypeToImport = 1;
		return TRUE;
	case UnFbx::ESourceMeshKind::Invalid:
		return FALSE;
	}
	return FALSE;
}

#endif
