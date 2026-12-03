/*=============================================================================
	UnStaticMeshCreate.cpp: Create a static mesh from imported triangles.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "Editor.h"
#include "UnStaticMesh.h"

IMPLEMENT_COMPARE_CONSTREF(FStaticMeshTriangle, StaticMeshCreate, { return A.MaterialIndex - B.MaterialIndex; })

UStaticMesh* CreateStaticMesh(TArray<FStaticMeshTriangle>& Triangles, TArray<FStaticMeshElement>& Materials,
	UObject* Outer, FName Name)
{
	if (!Triangles.Num())
	{
		return NULL;
	}
	if (Outer->GetOutermost()->PackageFlags & PKG_Cooked)
	{
		appMsgf(AMT_OK, *LocalizeUnrealEd("Error_OperationDisallowedOnCookedContent"));
		return NULL;
	}

	FStaticMeshComponentReattachContext Reattach(FindObject<UStaticMesh>(Outer, *Name.ToString()));
	UStaticMesh* Mesh = new(Outer, Name, RF_Public | RF_Standalone) UStaticMesh;
	FStaticMeshRenderData& BaseLOD = *new(Mesh->LODModels) FStaticMeshRenderData();
	Mesh->LODInfo.AddItem(FStaticMeshLODInfo());

	Sort<USE_COMPARE_CONSTREF(FStaticMeshTriangle, StaticMeshCreate)>(Triangles.GetData(), Triangles.Num());
	BaseLOD.RawTriangles.RemoveBulkData();
	BaseLOD.RawTriangles.Lock(LOCK_READ_WRITE);
	void* Bulk = BaseLOD.RawTriangles.Realloc(Triangles.Num());
	const INT Size = BaseLOD.RawTriangles.GetBulkDataSize();
	check(Size == Triangles.Num() * Triangles.GetTypeSize());
	appMemcpy(Bulk, Triangles.GetData(), Size);
	BaseLOD.RawTriangles.Unlock();

	for (INT Index = 0; Index < Materials.Num(); ++Index)
	{
		new(BaseLOD.Elements) FStaticMeshElement(Materials(Index));
	}

	Mesh->Build();
	Mesh->MarkPackageDirty();
	return Mesh;
}
