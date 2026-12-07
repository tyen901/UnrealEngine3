#include "EnginePrivate.h"
#include "UnSkeletalMesh.h"
#include "../../UnrealEd/Inc/SkelImport.h"
#include "SkeletalMeshPSK.h"

namespace
{
struct FRetailPSKWedge
{
	WORD PointIndex;
	UINT NumUVSets;
	FVector2D UVs[3];
	BYTE MaterialIndex;
	BYTE Reserved;
};

struct FPSKWedge
{
	DWORD PointIndex;
	FVector2D UV;
	BYTE MaterialIndex;
	BYTE Reserved;
	WORD Padding;
};

struct FPSKTriangle
{
	WORD WedgeIndex[3];
	BYTE MaterialIndex;
	BYTE AuxMaterialIndex;
	DWORD SmoothingGroups;
};

#pragma pack(push, 1)
struct FPSKTriangle32
{
	DWORD WedgeIndex[3];
	BYTE MaterialIndex;
	BYTE AuxMaterialIndex;
	DWORD SmoothingGroups;
};
#pragma pack(pop)

static_assert(sizeof(FRetailPSKWedge) == 36 && offsetof(FRetailPSKWedge, MaterialIndex) == 32);
static_assert(sizeof(FPSKWedge) == 16 && offsetof(FPSKWedge, MaterialIndex) == 12);
static_assert(sizeof(FPSKTriangle) == 12 && sizeof(FPSKTriangle32) == 18 && sizeof(VMaterial) == 88);
static_assert(sizeof(VChunkHeader) == 32 && sizeof(VBone) == 120 && sizeof(VRawBoneInfluence) == 12);

struct FPSKChunk
{
	VChunkHeader Header;
	const BYTE* Payload;

	UBOOL Read(const BYTE*& Cursor, const BYTE* End)
	{
		if (SIZE_T(End - Cursor) < sizeof(Header))
			return FALSE;
		appMemcpy(&Header, Cursor, sizeof(Header));
		Cursor += sizeof(Header);
		if (Header.DataCount < 0 || Header.DataSize <= 0 ||
			SIZE_T(Header.DataCount) > SIZE_T(End - Cursor) / SIZE_T(Header.DataSize))
			return FALSE;
		Payload = Cursor;
		Cursor += SIZE_T(Header.DataCount) * SIZE_T(Header.DataSize);
		return TRUE;
	}

	template<size_t N>
	UBOOL Is(const ANSICHAR (&Name)[N]) const
	{
		static_assert(N <= sizeof(Header.ChunkID));
		return appMemcmp(Header.ChunkID, Name, N) == 0;
	}

	template<class T>
	void Get(INT Index, T& Item) const
	{
		appMemcpy(&Item, Payload + SIZE_T(Index) * sizeof(T), sizeof(T));
	}

	template<class T>
	UBOOL Copy(TArray<T>& Items) const
	{
		if (Header.DataSize != sizeof(T))
			return FALSE;
		if (Header.DataCount)
		{
			Items.Add(Header.DataCount);
			appMemcpy(Items.GetData(), Payload, SIZE_T(Header.DataCount) * sizeof(T));
		}
		return TRUE;
	}
};

template<class T>
UBOOL ReadChunk(const BYTE*& Cursor, const BYTE* End, TArray<T>& Items)
{
	FPSKChunk Chunk;
	return Chunk.Read(Cursor, End) && Chunk.Copy(Items);
}

UBOOL ReadWedges(const FPSKChunk& Chunk, UBOOL bStandard, FSkeletalMeshBinaryImport& Data)
{
	if (!bStandard && Chunk.Header.DataSize != sizeof(FRetailPSKWedge))
		return FALSE;
	Data.NumTexCoords = 1;
	Data.Wedges.Reserve(Chunk.Header.DataCount);
	for (INT I = 0; I < Chunk.Header.DataCount; ++I)
	{
		VVertex& Wedge = *new(Data.Wedges) VVertex;
		Wedge.Color = FColor(255, 255, 255);
		if (bStandard)
		{
			FPSKWedge Source;
			Chunk.Get(I, Source);
			Wedge.VertexIndex = Source.PointIndex;
			Wedge.UVs[0] = Source.UV;
			Wedge.MatIndex = Source.MaterialIndex;
			Wedge.Reserved = Source.Reserved;
		}
		else
		{
			FRetailPSKWedge Source;
			Chunk.Get(I, Source);
			if (Source.NumUVSets > ARRAY_COUNT(Source.UVs))
				return FALSE;
			Wedge.VertexIndex = Source.PointIndex;
			appMemcpy(Wedge.UVs, Source.UVs, sizeof(Source.UVs));
			Wedge.MatIndex = Source.MaterialIndex;
			Wedge.Reserved = Source.Reserved;
			Data.NumTexCoords = Max(Data.NumTexCoords, Source.NumUVSets);
		}
		if (Wedge.VertexIndex >= DWORD(Data.Points.Num()))
			return FALSE;
	}
	return Data.Wedges.Num() != 0;
}

template<class T>
UBOOL ReadFaces(const FPSKChunk& Chunk, UBOOL bStandard, FSkeletalMeshBinaryImport& Data)
{
	if (Chunk.Header.DataSize != sizeof(T))
		return FALSE;
	Data.Faces.Reserve(Chunk.Header.DataCount);
	for (INT I = 0; I < Chunk.Header.DataCount; ++I)
	{
		T Source;
		Chunk.Get(I, Source);
		for (INT Corner = 0; Corner < 3; ++Corner)
			if (DWORD(Source.WedgeIndex[Corner]) >= DWORD(Data.Wedges.Num()))
				return FALSE;

		VTriangle& Face = Data.Faces(Data.Faces.AddZeroed());
		Face.WedgeIndex[0] = Source.WedgeIndex[0];
		Face.WedgeIndex[1] = Source.WedgeIndex[2];
		Face.WedgeIndex[2] = Source.WedgeIndex[1];
		// ActorX face sections are authoritative even when adjacent faces share wedges.
		Face.MatIndex = bStandard ? Source.MaterialIndex : Data.Wedges(Source.WedgeIndex[0]).MatIndex;
		if (bStandard && !Data.Materials.IsValidIndex(Face.MatIndex))
			return FALSE;
		Face.SmoothingGroups = Source.SmoothingGroups;
	}
	return Data.Faces.Num() != 0;
}

UBOOL ReadExtraWedgeData(const BYTE*& Cursor, const BYTE* End, FSkeletalMeshBinaryImport& Data)
{
	while (Cursor != End)
	{
		FPSKChunk Chunk;
		if (!Chunk.Read(Cursor, End) || Chunk.Header.DataCount != Data.Wedges.Num())
			return FALSE;
		if (Chunk.Is("VERTEXCOLOR") && Chunk.Header.DataSize == 4 && !Data.bHasVertexColors)
		{
			for (INT I = 0; I < Data.Wedges.Num(); ++I)
			{
				const BYTE* RGBA = Chunk.Payload + SIZE_T(I) * 4;
				Data.Wedges(I).Color = FColor(RGBA[0], RGBA[1], RGBA[2], RGBA[3]);
			}
			Data.bHasVertexColors = TRUE;
		}
		else if (Data.NumTexCoords < MAX_TEXCOORDS && Chunk.Header.DataSize == sizeof(FVector2D) &&
			appMemcmp(Chunk.Header.ChunkID, "EXTRAUVS", 8) == 0 &&
			Chunk.Header.ChunkID[8] == '0' + Data.NumTexCoords - 1 && Chunk.Header.ChunkID[9] == 0)
		{
			for (INT I = 0; I < Data.Wedges.Num(); ++I)
				Chunk.Get(I, Data.Wedges(I).UVs[Data.NumTexCoords]);
			++Data.NumTexCoords;
		}
		else
			return FALSE;
	}
	return TRUE;
}
}

UBOOL ReadSkeletalMeshPSK(const BYTE* Buffer, const BYTE* End, FSkeletalMeshBinaryImport& Data)
{
	if (!Buffer || End < Buffer || SIZE_T(End - Buffer) < sizeof(VChunkHeader))
		return FALSE;
	Buffer += sizeof(VChunkHeader);
	FPSKChunk Wedges, Faces;
	if (!ReadChunk(Buffer, End, Data.Points) || !Wedges.Read(Buffer, End) || !Faces.Read(Buffer, End) ||
		!ReadChunk(Buffer, End, Data.Materials) || !ReadChunk(Buffer, End, Data.RefBonesBinary) ||
		!ReadChunk(Buffer, End, Data.Influences) || !Data.Points.Num() || !Data.RefBonesBinary.Num() ||
		!Data.Influences.Num())
		return FALSE;

	const UBOOL bStandard = Wedges.Header.DataSize == sizeof(FPSKWedge) && Wedges.Is("VTXW0000");
	if ((bStandard && Data.Materials.Num() > MAXBYTE + 1) || !ReadWedges(Wedges, bStandard, Data))
		return FALSE;
	if (bStandard && Faces.Is("FACE3200"))
	{
		if (!ReadFaces<FPSKTriangle32>(Faces, TRUE, Data))
			return FALSE;
	}
	else if ((bStandard && !Faces.Is("FACE0000")) || !ReadFaces<FPSKTriangle>(Faces, bStandard, Data))
		return FALSE;
	if (bStandard && !ReadExtraWedgeData(Buffer, End, Data))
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
	return TRUE;
}
