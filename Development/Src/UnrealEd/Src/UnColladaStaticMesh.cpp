#include "../Inc/Editor.h"
#include "UnStaticMesh.h"
#include "../Inc/UnColladaStaticMesh.h"

namespace UnCollada
{
namespace
{
bool StageTriangles(const FStaticGeometry& Geometry, TArray<FStaticMeshTriangle>& Triangles, FString& Error)
{
    if (Geometry.Triangles.empty() || Geometry.Triangles.size() > MAXINT / sizeof(FStaticMeshTriangle) ||
        Geometry.Materials.empty() || Geometry.Materials.size() > MAXINT)
    {
        Error = TEXT("COLLADA static mesh data is empty or too large");
        return false;
    }

    Triangles.AddZeroed(static_cast<INT>(Geometry.Triangles.size()));
    for (INT Index = 0; Index < Triangles.Num(); ++Index)
    {
        const FTriangle& Source = Geometry.Triangles[Index];
        FStaticMeshTriangle& Triangle = Triangles(Index);
        static_assert(sizeof(FStaticMeshTriangle) == 0x100, "Retail raw static triangle ABI");
        static_assert(MaxStaticMeshUVs == ARRAY_COUNT(Triangle.UVs[0]), "Retail raw static UV capacity");
        if (Source.MaterialSlot >= Geometry.Materials.size() || Source.UVCount > MaxStaticMeshUVs)
        {
            Error = TEXT("COLLADA static mesh has invalid triangle metadata");
            return false;
        }

        Triangle.MaterialIndex = static_cast<INT>(Source.MaterialSlot);
        Triangle.FragmentIndex = 0;
        Triangle.SmoothingMask = Source.SmoothingMask;
        Triangle.NumUVs = static_cast<INT>(Source.UVCount);
        for (INT Corner = 0; Corner < ARRAY_COUNT(Triangle.Vertices); ++Corner)
        {
            const FVertex& Vertex = Source.Vertices[Corner];
            Triangle.Vertices[Corner] = FVector(Vertex.Position[0], Vertex.Position[1], Vertex.Position[2]);
            Triangle.Colors[Corner] = FColor(FLinearColor(
                Vertex.Color[0], Vertex.Color[1], Vertex.Color[2], Vertex.Color[3]));
            for (INT Channel = 0; Channel < Triangle.NumUVs; ++Channel)
            {
                Triangle.UVs[Corner][Channel] = FVector2D(Vertex.UVs[Channel][0], Vertex.UVs[Channel][1]);
            }
        }
    }
    return true;
}

UStaticMesh* BuildStaticAsset(const FStaticGeometry& Geometry, UObject* Parent, FName Name,
    EObjectFlags Flags, FString& Error)
{
    TArray<FStaticMeshTriangle> Triangles;
    if (!StageTriangles(Geometry, Triangles, Error))
    {
        return NULL;
    }

    UStaticMesh* Mesh = CastChecked<UStaticMesh>(
        UObject::StaticConstructObject(UStaticMesh::StaticClass(), Parent, Name, Flags | RF_Public));
    FStaticMeshRenderData& LOD = *new(Mesh->LODModels) FStaticMeshRenderData();
    new(Mesh->LODInfo) FStaticMeshLODInfo();

    for (const FMaterialReference& Source : Geometry.Materials)
    {
        UMaterialInterface* Material = Source.ObjectName.empty()
            ? NULL : FindObject<UMaterialInterface>(ANY_PACKAGE, Source.ObjectName.c_str());
        const INT Slot = LOD.Elements.Num();
        FStaticMeshElement& Element = *new(LOD.Elements) FStaticMeshElement(Material, Slot);
        Element.Name = Material ? Material->GetName() : FString(TEXT("None"));
    }

    LOD.RawTriangles.Lock(LOCK_READ_WRITE);
    void* Raw = LOD.RawTriangles.Realloc(Triangles.Num());
    appMemcpy(Raw, Triangles.GetData(), LOD.RawTriangles.GetBulkDataSize());
    LOD.RawTriangles.Unlock();
    Mesh->Build();
    return Mesh;
}
}

bool ImportStaticMeshSelection(FMeshDocument& Document, const std::vector<std::wstring>& EntityNames,
    UObject* Parent, FName Name, EObjectFlags Flags, TArray<UStaticMesh*>& Assets, FString& Error)
{
    Assets.Empty();
    Error.Empty();
    if (!Parent || (Parent->GetOutermost()->PackageFlags & PKG_Cooked))
    {
        Error = TEXT("COLLADA static import needs a writable package");
        return false;
    }

    std::vector<FStaticGeometry> Meshes;
    std::string Diagnostic;
    if (!Document.ReadStaticSelection(EntityNames, Meshes, Diagnostic))
    {
        Error = UTF8_TO_TCHAR(Diagnostic.c_str());
        return false;
    }
    const FString BaseName = Name.ToString();
    TArray<FName> Names;
    for (const FStaticGeometry& Mesh : Meshes)
    {
        if (Meshes.size() == 1)
        {
            Names.AddItem(Name);
            continue;
        }
        const FString AssetName = FString::Printf(TEXT("%s_%s"), *BaseName, Mesh.EntityName.c_str());
        if (AssetName.Len() >= NAME_SIZE)
        {
            Error = TEXT("COLLADA static mesh name exceeds the UE3 name limit");
            return false;
        }
        Names.AddItem(FName(*AssetName));
    }
    for (INT Index = 0; Index < Names.Num(); ++Index)
    {
        UStaticMesh* Mesh = BuildStaticAsset(Meshes[Index], Parent, Names(Index), Flags, Error);
        if (!Mesh)
        {
            return false;
        }
        Assets.AddItem(Mesh);
    }
    return true;
}
}
