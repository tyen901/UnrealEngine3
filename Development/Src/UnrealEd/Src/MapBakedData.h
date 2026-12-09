// Native, non-reflected data that the full-map T3D factory restores after editor change notifications.
#pragma once
#include "../../WinDrv/Inc/PreWindowsApi.h"
#include <windows.h>
#include <wincrypt.h>
#include "../../WinDrv/Inc/PostWindowsApi.h"

namespace UE3::MapText
{
struct FReference
{
	FString Class, Path;
	FReference() {}
	UBOOL Read(const TCHAR* Line)
	{
		return Parse(Line, TEXT("Class="), Class) && Parse(Line, TEXT("Path="), Path);
	}
	UObject* Resolve(UPackage* AuthoredMap = NULL) const
	{
		UClass* Type = FindObject<UClass>(ANY_PACKAGE, *Class);
		if (!Type) return NULL;
		UObject* Value = UObject::StaticFindObject(Type, ANY_PACKAGE, *Path, TRUE);
		// Never load the source map to fix a missed local identity.
		if (!Value && AuthoredMap && Path != AuthoredMap->GetName() && !Path.StartsWith(AuthoredMap->GetName() + TEXT(".")))
			Value = UObject::StaticLoadObject(Type, NULL, *Path, NULL, LOAD_NoWarn, NULL);
		return Value && Value->GetClass() == Type && !(Value->GetOutermost()->PackageFlags & PKG_Cooked) ? Value : NULL;
	}
};

struct FBakedData
{
	FReference Owner;
	TArray<FReference> References;
	TArray<BYTE> Bytes;

	UBOOL Read(const TCHAR* Header, const TCHAR*& Text)
	{
		INT Size = 0;
		if (!Owner.Read(Header) || !Parse(Header, TEXT("Bytes="), Size) || Size <= 0)
			return FALSE;
		FString Line;
		while (ParseLine(&Text, Line, TRUE))
		{
			const TCHAR* Str = *Line;
			if (GetEND(&Str, TEXT("BakedData")))
				return Bytes.Num() == Size;
			if (ParseCommand(&Str, TEXT("Ref")))
			{
				if (!(new(References) FReference)->Read(Str))
					return FALSE;
			}
			else if (ParseCommand(&Str, TEXT("Data")))
			{
				while (*Str == ' ' || *Str == '\t') ++Str;
				DWORD N = 0;
				if (!CryptStringToBinaryW(Str, 0, CRYPT_STRING_BASE64, NULL, &N, NULL, NULL) || !N || N > DWORD(Size - Bytes.Num()))
					return FALSE;
				const INT Start = Bytes.Add(N);
				if (!CryptStringToBinaryW(Str, 0, CRYPT_STRING_BASE64, &Bytes(Start), &N, NULL, NULL))
					return FALSE;
			}
			else
				return FALSE;
		}
		return FALSE;
	}
};

class FBindingArchive : public FArchiveProxy
{
public:
	TArray<UObject*> Objects;
	TMap<UObject*, INT> Indices;

	explicit FBindingArchive(FArchive& Inner) : FArchiveProxy(Inner)
	{
		// The transaction representation of lighting bulk contains the samples, never package file offsets.
		ArIsTransacting = TRUE;
	}

	FArchive& operator<<(UObject*& Object) override
	{
		INT Index = INDEX_NONE;
		if (IsSaving() && Object)
		{
			const INT* Found = Indices.Find(Object);
			Index = Found ? *Found : Indices.Set(Object, Objects.AddItem(Object));
		}
		InnerArchive << Index;
		if (IsLoading())
		{
			if (Index != INDEX_NONE && !Objects.IsValidIndex(Index))
				ArIsError = TRUE;
			Object = Objects.IsValidIndex(Index) ? Objects(Index) : NULL;
		}
		return *this;
	}
};

inline UBOOL HasBinding(UObject* Object, ULevel* Level)
{
	if (Object == Level->Model || Object->IsA(UModelComponent::StaticClass()) ||
		Object->IsA(UShadowMap1D::StaticClass()))
		return TRUE;
	UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Object);
	return Mesh && Mesh->LODData.Num();
}

struct FLightingVertex
{
	FVector Position;
	FVector2D UV;
	DWORD Normal;
	friend FArchive& operator<<(FArchive& Ar, FLightingVertex& V) { return Ar << V.Position << V.UV << V.Normal; }
	static FLightingVertex From(const FStaticMeshRenderData& LOD, INT I)
	{
		FLightingVertex V = { LOD.PositionVertexBuffer.VertexPosition(I),
			LOD.VertexBuffer.GetNumTexCoords() ? LOD.VertexBuffer.GetVertexUV(I, 0) : FVector2D(0,0),
			LOD.VertexBuffer.VertexTangentZ(I).Vector.Packed & 0xffffff };
		return V;
	}
};

// Sample ordinal is the mesh render-vertex ordinal, including coincident seam
// vertices. It is never a position, UV/normal signature or polygon-corner index.
inline UBOOL RestoreSampleStorage(FUntypedBulkData& Samples, UINT Count)
{
	if (!Samples.GetElementCount() || !Samples.IsAvailableForUse()) return TRUE;
	if (Samples.GetElementCount() != Count) return FALSE;
	Samples.ClearBulkDataFlags(BULKDATA_SingleUse | BULKDATA_StoreInSeparateFile | BULKDATA_StoreOnlyPayload);
	return TRUE;
}

// One source vertex domain per distinct lit mesh LOD in this map, shared by all its instances.
struct FLightingDomains
{
	TSet<const FStaticMeshRenderData*> Seen;
	UBOOL Serialize(FArchive& Ar, UStaticMeshComponent* Mesh)
	{
		for (INT I = 0; I < Mesh->LODData.Num(); ++I)
		{
			FStaticMeshComponentLODInfo& L = Mesh->LODData(I);
			FLightMap1D* Light = L.LightMap ? L.LightMap->GetLightMap1D() : NULL;
			if (!Light && !L.ShadowVertexBuffers.Num()) continue;
			// Native LODData retains these bytes, but a detached component has no vertices to remap.
			if (!Mesh->StaticMesh || !Mesh->StaticMesh->LODModels.IsValidIndex(I)) continue;
			const FStaticMeshRenderData& LOD = Mesh->StaticMesh->LODModels(I);
			if (!Seen.Contains(&LOD))
			{
				Seen.Add(&LOD);
				INT Count = LOD.NumVertices;
				Ar << Count;
				if (Count != LOD.NumVertices)
				{
					warnf(NAME_Error, TEXT("%s LOD %i: baked mesh has %i vertices, authored mesh has %u"),
						*Mesh->GetPathName(), I, Count, LOD.NumVertices);
					return FALSE;
				}
				for (INT V = 0; V < Count; ++V)
				{
					const FLightingVertex Actual = FLightingVertex::From(LOD, V);
					FLightingVertex Stored = Actual;
					Ar << Stored;
					if (Ar.IsLoading() && (Stored.Position != Actual.Position || !(Stored.UV == Actual.UV) || Stored.Normal != Actual.Normal))
					{
						warnf(NAME_Error, TEXT("%s LOD %i: authored vertex %i differs from its baked mesh vertex"),
							*Mesh->GetPathName(), I, V);
						return FALSE;
					}
				}
			}
			if (Ar.IsLoading() && Light && (!RestoreSampleStorage(Light->GetDirectionalSamples(), LOD.NumVertices) ||
				!RestoreSampleStorage(Light->GetSimpleSamples(), LOD.NumVertices)))
				return FALSE;
		}
		return TRUE;
	}
};

inline UBOOL SerializeBinding(FArchive& Ar, UObject* Object, FLightingDomains& Domains)
{
	if (UModel* Model = Cast<UModel>(Object))
	{
		Model->SerializeBspSurfaces(Ar);
		Model->SerializeBspHulls(Ar);
		Ar << Model->NumUniqueVertices;
	}
	else if (UModelComponent* Component = Cast<UModelComponent>(Object))
		Component->SerializeModelElements(Ar);
	else if (UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Object))
	{
		Ar << Mesh->LODData;
		if (!Domains.Serialize(Ar, Mesh)) return FALSE;
	}
	else if (UShadowMap1D* Shadow = Cast<UShadowMap1D>(Object))
		Shadow->SerializeSamples(Ar);
	else
		return FALSE;
	return !Ar.IsError() && !Ar.GetError();
}

inline UBOOL Write(UObject* Object, FOutputDevice& Out, INT Indent, FLightingDomains& Domains)
{
	TArray<BYTE> Bytes;
	FMemoryWriter Writer(Bytes);
	FBindingArchive Ar(Writer);
	if (!SerializeBinding(Ar, Object, Domains))
		return FALSE;
	Out.Logf(TEXT("%sBegin BakedData Class=\"%s\" Path=\"%s\" Bytes=%i\r\n"), appSpc(Indent),
		*Object->GetClass()->GetPathName(), *Object->GetPathName(), Bytes.Num());
	for (INT I = 0; I < Ar.Objects.Num(); ++I)
		Out.Logf(TEXT("%s   Ref Class=\"%s\" Path=\"%s\"\r\n"), appSpc(Indent),
			*Ar.Objects(I)->GetClass()->GetPathName(), *Ar.Objects(I)->GetPathName());
	for (INT I = 0; I < Bytes.Num(); I += 1536)
	{
		TCHAR Encoded[2049];
		DWORD N = ARRAY_COUNT(Encoded);
		if (!CryptBinaryToStringW(&Bytes(I), Min(1536, Bytes.Num()-I), CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, Encoded, &N))
			return FALSE;
		Out.Logf(TEXT("%s   Data %s\r\n"), appSpc(Indent), Encoded);
	}
	Out.Logf(TEXT("%sEnd BakedData\r\n"), appSpc(Indent));
	return TRUE;
}

inline UBOOL Apply(FBakedData& Block, UObject* Object, FFeedbackContext* Warn, FLightingDomains& Domains)
{
	FMemoryReader Reader(Block.Bytes);
	FBindingArchive Ar(Reader);
	for (INT I = 0; I < Block.References.Num(); ++I)
	{
		const FReference& Ref = Block.References(I);
		UObject* Value = Ref.Resolve(Object->GetOutermost());
		if (!Value)
		{
			Warn->Logf(NAME_Error, TEXT("%s: unresolved baked %s reference %s"), *Block.Owner.Path, *Ref.Class, *Ref.Path);
			return FALSE;
		}
		Ar.Objects.AddItem(Value);
	}
	return SerializeBinding(Ar, Object, Domains) && Reader.AtEnd();
}
}
