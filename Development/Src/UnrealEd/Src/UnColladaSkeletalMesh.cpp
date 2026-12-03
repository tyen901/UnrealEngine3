#include "../Inc/UnColladaSkeletalGeometry.h"
#include "../Inc/Editor.h"
#include "SkelImport.h"
#include "UnColladaSkeletalMesh.h"
#include "UnSkeletalMeshImport.h"

namespace UnCollada
{
namespace
{
FVector ToVector(const std::array<float, 3>& Value)
{
    return FVector(Value[0], Value[1], Value[2]);
}

BYTE ToColorChannel(float Value)
{
    return static_cast<BYTE>(appRound(Clamp(Value, 0.0f, 1.0f) * 255.0f));
}

bool CopySkeleton(const FSkeletalGeometry& Geometry, FSkeletalMeshBinaryImport& Data,
    TArray<FName>& BoneNames, FString& Error)
{
    TSet<FName> Seen;
    for (const FJoint& Joint : Geometry.Joints)
    {
        const INT Index = Data.RefBonesBinary.Num();
        if ((Index == 0 && Joint.ParentIndex != 0) ||
            (Index != 0 && Joint.ParentIndex >= static_cast<std::size_t>(Index)))
        {
            Error = TEXT("COLLADA skeletal mesh has invalid joint order");
            return false;
        }
        const FString NameText(UTF8_TO_TCHAR(Joint.Name.c_str()));
        if (NameText.Len() >= NAME_SIZE)
        {
            Error = TEXT("COLLADA joint name is too long");
            return false;
        }
        const FName BoneName(*NameText, FNAME_Add, TRUE);
        if (BoneName == NAME_None || Seen.Contains(BoneName))
        {
            Error = FString::Printf(TEXT("COLLADA joint name '%s' is empty or ambiguous"), *NameText);
            return false;
        }
        Seen.Add(BoneName);
        BoneNames.AddItem(BoneName);

        VBone& Bone = Data.RefBonesBinary(Data.RefBonesBinary.AddZeroed());
        Bone.ParentIndex = static_cast<INT>(Joint.ParentIndex);
        if (Index != 0)
        {
            ++Data.RefBonesBinary(Bone.ParentIndex).NumChildren;
        }
        const FVector X = ToVector(Joint.LocalAxes[0]);
        const FVector Y = ToVector(Joint.LocalAxes[1]);
        const FVector Z = ToVector(Joint.LocalAxes[2]);
        const FVector Origin = ToVector(Joint.LocalTranslation);
        Bone.BonePos.Position = Origin;
        FQuat Orientation(FMatrix(X, Y, Z, Origin));
        Orientation.Normalize();
        Bone.BonePos.Orientation = Orientation;
    }
    return true;
}

bool CopyTriangles(const FSkeletalGeometry& Geometry, FSkeletalMeshBinaryImport& Data, FString& Error)
{
    Data.Wedges.Reserve(static_cast<INT>(Geometry.Mesh.Triangles.size() * 3));
    Data.Faces.Reserve(static_cast<INT>(Geometry.Mesh.Triangles.size()));
    Data.NumTexCoords = 1;
    for (const FTriangle& Source : Geometry.Mesh.Triangles)
    {
        if (Source.MaterialSlot >= Geometry.Mesh.Materials.size() || Source.UVCount > MAX_TEXCOORDS)
        {
            Error = TEXT("COLLADA skeletal mesh has invalid material or UV indices");
            return false;
        }
        VTriangle& Face = Data.Faces(Data.Faces.AddZeroed());
        Face.MatIndex = static_cast<BYTE>(Source.MaterialSlot);
        Data.NumTexCoords = Max(Data.NumTexCoords, static_cast<UINT>(Source.UVCount));
        Data.bHasVertexColors |= Source.HasVertexColors;
        for (INT Corner = 0; Corner < ARRAY_COUNT(Face.WedgeIndex); ++Corner)
        {
            const FVertex& SourceVertex = Source.Vertices[Corner];
            if (SourceVertex.PositionIndex >= Geometry.Points.size())
            {
                Error = TEXT("COLLADA skeletal mesh wedge has no point");
                return false;
            }
            const INT WedgeIndex = Data.Wedges.Num();
            VVertex& Wedge = *new(Data.Wedges) VVertex();
            Wedge.VertexIndex = static_cast<DWORD>(SourceVertex.PositionIndex);
            Wedge.MatIndex = Face.MatIndex;
            Wedge.Color = FColor(ToColorChannel(SourceVertex.Color[0]), ToColorChannel(SourceVertex.Color[1]),
                ToColorChannel(SourceVertex.Color[2]), ToColorChannel(SourceVertex.Color[3]));
            for (std::size_t Channel = 0; Channel < Source.UVCount; ++Channel)
            {
                Wedge.UVs[Channel] = FVector2D(SourceVertex.UVs[Channel][0], SourceVertex.UVs[Channel][1]);
            }
            Face.WedgeIndex[Corner] = static_cast<DWORD>(WedgeIndex);
        }
        if (Source.HasNormals)
        {
            const auto& P = Source.Vertices;
            const FVector Edge1 = ToVector(P[1].Position) - ToVector(P[0].Position);
            const FVector Edge2 = ToVector(P[2].Position) - ToVector(P[0].Position);
            const FVector2D UV1(P[1].UVs[0][0] - P[0].UVs[0][0], P[1].UVs[0][1] - P[0].UVs[0][1]);
            const FVector2D UV2(P[2].UVs[0][0] - P[0].UVs[0][0], P[2].UVs[0][1] - P[0].UVs[0][1]);
            const FLOAT UVArea = UV1.X * UV2.Y - UV1.Y * UV2.X;
            const FLOAT UVSign = UVArea < 0.0f ? -1.0f : 1.0f;
            const FVector U = UVSign * (UV2.Y * Edge1 - UV1.Y * Edge2);
            const FVector V = UVSign * (UV1.X * Edge2 - UV2.X * Edge1);
            Face.bOverrideTangentBasis = TRUE;
            for (INT Corner = 0; Corner < ARRAY_COUNT(Face.WedgeIndex); ++Corner)
            {
                FVector& Normal = Face.TangentZ[Corner];
                Normal = ToVector(P[Corner].Normal);
                if (!Normal.Normalize())
                {
                    Error = TEXT("COLLADA skeletal mesh has a zero-length corner normal");
                    return false;
                }
                FVector& X = Face.TangentX[Corner];
                FVector& Y = Face.TangentY[Corner];
                X = U - Normal * (U | Normal);
                if (UVArea == 0.0f || !X.Normalize())
                {
                    Normal.FindBestAxisVectors(X, Y);
                }
                else
                {
                    Y = Normal ^ X;
                    if ((Y | V) < 0.0f)
                    {
                        Y = -Y;
                    }
                }
            }
        }
    }
    return true;
}
}

static USkeletalMesh* CreateSkeletalMeshAsset(const FSkeletalGeometry& Geometry,
    UObject* Parent, FName Name, EObjectFlags Flags, FString& Error)
{
    Error.Empty();
    if (!Parent || Geometry.Points.empty() || Geometry.Points.size() > MAXINT ||
        Geometry.Mesh.Triangles.empty() || Geometry.Mesh.Triangles.size() > MAXINT / 3 ||
        Geometry.Mesh.Materials.empty() || Geometry.Mesh.Materials.size() > MAXBYTE + 1 ||
        Geometry.Joints.empty() || Geometry.Joints.size() > MAXBYTE + 1 ||
        Geometry.Influences.empty() || Geometry.Influences.size() > MAXINT)
    {
        Error = TEXT("COLLADA skeletal mesh data is empty or exceeds UE3 LOD limits");
        return NULL;
    }

    TArray<UMaterialInterface*> BoundMaterials;
    for (const FMaterialReference& Source : Geometry.Mesh.Materials)
    {
        BoundMaterials.AddItem(Source.ObjectName.empty()
            ? NULL : FindObject<UMaterialInterface>(ANY_PACKAGE, Source.ObjectName.c_str()));
    }

    FSkeletalMeshBinaryImport Data;
    TArray<FName> BoneNames;
    if (!CopySkeleton(Geometry, Data, BoneNames, Error) || !CopyTriangles(Geometry, Data, Error))
    {
        return NULL;
    }
    for (const auto& Point : Geometry.Points)
    {
        Data.Points.AddItem(ToVector(Point));
    }
    for (const FInfluence& Influence : Geometry.Influences)
    {
        if (Influence.PointIndex >= Geometry.Points.size() || Influence.JointIndex >= Geometry.Joints.size() ||
            !appIsFinite(Influence.Weight) || Influence.Weight <= 0.0f)
        {
            Error = TEXT("COLLADA skeletal mesh has an invalid skin weight");
            return NULL;
        }
        VRawBoneInfluence& Weight = Data.Influences(Data.Influences.Add());
        Weight.VertexIndex = static_cast<INT>(Influence.PointIndex);
        Weight.BoneIndex = static_cast<INT>(Influence.JointIndex);
        Weight.Weight = Influence.Weight;
    }

    USkeletalMesh* Mesh = CastChecked<USkeletalMesh>(
        UObject::StaticConstructObject(USkeletalMesh::StaticClass(), Parent, Name, Flags | RF_Public));
    Mesh->PreEditChange(NULL);
    if (!BuildSkeletalMeshFromImportData(Mesh, Data, NULL, FALSE, &BoundMaterials, &BoneNames, 0))
    {
        Error = TEXT("UE3 could not build COLLADA skeletal mesh skinning streams");
        return NULL;
    }
    FinalizeSkeletalMeshImport(Mesh);
    return Mesh;
}
USkeletalMesh* ImportSkeletalMeshSelection(FMeshDocument& Document, const std::vector<std::wstring>& EntityNames,
    UObject* Parent, FName Name, EObjectFlags Flags, FString& Error)
{
    FSkeletalGeometry Geometry;
    std::string Diagnostic;
    if (!Document.ReadSkeletalSelection(EntityNames, Geometry, Diagnostic))
    {
        Error = UTF8_TO_TCHAR(Diagnostic.c_str());
        return NULL;
    }
    return CreateSkeletalMeshAsset(Geometry, Parent, Name, Flags, Error);
}

}
