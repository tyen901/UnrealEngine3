#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "../../UnrealEd/Inc/SkelImport.h"
#include "SkeletalMeshPSK.h"

namespace
{
struct FPSKWedge
{
	WORD PointIndex;
	UINT NumUVSets;
	FVector2D UVs[3];
	BYTE MaterialIndex;
	BYTE Reserved;
};

struct FPSKTriangle
{
	WORD WedgeIndex[3];
	BYTE MaterialIndex;
	BYTE AuxMaterialIndex;
	DWORD SmoothingGroups;
};

static_assert(sizeof(FPSKWedge) == 36 && offsetof(FPSKWedge, MaterialIndex) == 32);
static_assert(sizeof(FPSKTriangle) == 12 && sizeof(VMaterial) == 88);
static_assert(sizeof(VChunkHeader) == 32 && sizeof(VBone) == 120 && sizeof(VRawBoneInfluence) == 12);

template<class T>
UBOOL ReadChunk(const BYTE*& Cursor, const BYTE* End, TArray<T>& Items)
{
	if (SIZE_T(End - Cursor) < sizeof(VChunkHeader))
		return FALSE;
	VChunkHeader Header;
	appMemcpy(&Header, Cursor, sizeof(Header));
	Cursor += sizeof(Header);
	if (Header.DataCount < 0 || Header.DataSize != sizeof(T) ||
		SIZE_T(Header.DataCount) > SIZE_T(End - Cursor) / sizeof(T))
		return FALSE;
	if (Header.DataCount)
	{
		Items.Add(Header.DataCount);
		const SIZE_T Bytes = SIZE_T(Header.DataCount) * sizeof(T);
		appMemcpy(Items.GetData(), Cursor, Bytes);
		Cursor += Bytes;
	}
	return TRUE;
}
}

UBOOL ReadSkeletalMeshPSK(const BYTE* Buffer, const BYTE* End, FSkeletalMeshBinaryImport& Data)
{
	if (!Buffer || End < Buffer || SIZE_T(End - Buffer) < sizeof(VChunkHeader))
		return FALSE;
	Buffer += sizeof(VChunkHeader);
	TArray<FPSKWedge> Wedges;
	TArray<FPSKTriangle> Faces;
	if (!ReadChunk(Buffer, End, Data.Points) || !ReadChunk(Buffer, End, Wedges) ||
		!ReadChunk(Buffer, End, Faces) || !ReadChunk(Buffer, End, Data.Materials) ||
		!ReadChunk(Buffer, End, Data.RefBonesBinary) || !ReadChunk(Buffer, End, Data.Influences))
		return FALSE;
	if (!Data.Points.Num() || !Wedges.Num() || !Faces.Num() || !Data.RefBonesBinary.Num() || !Data.Influences.Num())
		return FALSE;
	for (INT I = 0; I < Data.RefBonesBinary.Num(); ++I)
	{
		VBone& Bone = Data.RefBonesBinary(I);
		if (Bone.ParentIndex < 0 || Bone.ParentIndex > I || (I && Bone.ParentIndex == I))
			return FALSE;
		Bone.Name[ARRAY_COUNT(Bone.Name)-1] = 0;
		Bone.BonePos.Orientation.Y = -Bone.BonePos.Orientation.Y;
		if (!I)
			Bone.BonePos.Orientation.W = -Bone.BonePos.Orientation.W;
		Bone.BonePos.Position.Y = -Bone.BonePos.Position.Y;
	}
	for (INT I = 0; I < Data.Points.Num(); ++I)
		Data.Points(I).Y = -Data.Points(I).Y;
	for (INT I = 0; I < Data.Materials.Num(); ++I)
		Data.Materials(I).MaterialName[ARRAY_COUNT(Data.Materials(I).MaterialName)-1] = 0;
	for (INT I = 0; I < Data.Influences.Num(); ++I)
	{
		const VRawBoneInfluence& Inf = Data.Influences(I);
		if (!Data.RefBonesBinary.IsValidIndex(Inf.BoneIndex) || !Data.Points.IsValidIndex(Inf.VertexIndex))
			return FALSE;
	}
	Data.NumTexCoords = 1;
	for (INT I = 0; I < Wedges.Num(); ++I)
	{
		const FPSKWedge& Src = Wedges(I);
		if (!Data.Points.IsValidIndex(Src.PointIndex) || Src.NumUVSets > ARRAY_COUNT(Src.UVs))
			return FALSE;
		VVertex& Wedge = *new(Data.Wedges) VVertex;
		Wedge.VertexIndex = Src.PointIndex;
		appMemcpy(Wedge.UVs, Src.UVs, sizeof(Src.UVs));
		Wedge.MatIndex = Src.MaterialIndex;
		Wedge.Reserved = Src.Reserved;
		Wedge.Color = FColor(255, 255, 255);
		Data.NumTexCoords = Max(Data.NumTexCoords, Src.NumUVSets);
	}
	for (INT I = 0; I < Faces.Num(); ++I)
	{
		const FPSKTriangle& Src = Faces(I);
		if (!Wedges.IsValidIndex(Src.WedgeIndex[0]) || !Wedges.IsValidIndex(Src.WedgeIndex[1]) ||
			!Wedges.IsValidIndex(Src.WedgeIndex[2]))
			return FALSE;
		VTriangle& Face = Data.Faces(Data.Faces.AddZeroed());
		Face.WedgeIndex[0] = Src.WedgeIndex[0];
		Face.WedgeIndex[1] = Src.WedgeIndex[2];
		Face.WedgeIndex[2] = Src.WedgeIndex[1];
		Face.MatIndex = Wedges(Src.WedgeIndex[0]).MaterialIndex;
		Face.SmoothingGroups = Src.SmoothingGroups;
	}
	return TRUE;
}
