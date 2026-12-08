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

struct FVertexOrder
{
	INT SourceCount;
	TArray<INT> NewToOld;
	TArray<FIntPoint> Ambiguous;
	UBOOL Identity;

	UBOOL Build(const TArray<FLightingVertex>& Source, const FStaticMeshRenderData& LOD)
	{
		SourceCount = Source.Num();
		Identity = SourceCount == LOD.NumVertices;
		for (INT I = 0; Identity && I < SourceCount; ++I)
		{
			const FLightingVertex V = FLightingVertex::From(LOD, I);
			const FLightingVertex& Original = Source(I);
			Identity = V.Position == Original.Position && V.UV == Original.UV && V.Normal == Original.Normal;
		}
		if (Identity)
			return TRUE;
		Identity = SourceCount == LOD.NumVertices;
		// Use UE3's weld distance for FBX unit conversion; don't choose silently between seam vertices.
		TMultiMap<DWORD, INT> Cells;
		auto Cell = [](FLOAT V) { return appFloor(V / THRESH_POINTS_ARE_SAME); };
		auto Key = [](INT X, INT Y, INT Z) { return DWORD(X)*73856093u ^ DWORD(Y)*19349663u ^ DWORD(Z)*83492791u; };
		for (INT I = 0; I < Source.Num(); ++I)
		{
			const FVector& P = Source(I).Position;
			Cells.Add(Key(Cell(P.X), Cell(P.Y), Cell(P.Z)), I);
		}
		for (UINT I = 0; I < LOD.NumVertices; ++I)
		{
			const FLightingVertex V = FLightingVertex::From(LOD, I);
			const INT X = Cell(V.Position.X), Y = Cell(V.Position.Y), Z = Cell(V.Position.Z);
			INT Best = -1;
			TArray<INT, TInlineAllocator<4> > Matches;
			for (INT A = -1; A <= 1; ++A)
			for (INT B = -1; B <= 1; ++B)
			for (INT C = -1; C <= 1; ++C)
			for (TMultiMap<DWORD, INT>::TConstKeyIterator It(Cells, Key(X+A, Y+B, Z+C)); It; ++It)
			{
				const FLightingVertex& S = Source(It.Value());
				if (!FPointsAreSame(S.Position, V.Position))
					continue;
				const INT Score = (S.Position == V.Position ? 4 : 0) + (S.Normal == V.Normal ? 2 : 0) +
					(S.UV.Equals(V.UV, KINDA_SMALL_NUMBER) ? 1 : 0);
				if (Score > Best) { Matches.Empty(); Best = Score; }
				if (Score == Best) Matches.AddUniqueItem(It.Value());
			}
			if (!Matches.Num()) return FALSE;
			const INT First = Matches(0);
			NewToOld.AddItem(First);
			Identity &= First == I;
			for (INT J = 1; J < Matches.Num(); ++J) Ambiguous.AddItem(FIntPoint(First, Matches(J)));
		}
		return TRUE;
	}

	UBOOL Remap(FUntypedBulkData& Samples) const
	{
		if (!Samples.GetElementCount() || !Samples.IsAvailableForUse()) return TRUE;
		if (Samples.GetElementCount() != SourceCount) return FALSE;
		Samples.ClearBulkDataFlags(BULKDATA_SingleUse | BULKDATA_StoreInSeparateFile | BULKDATA_StoreOnlyPayload);
		if (Identity && !Ambiguous.Num()) return TRUE;
		const INT Size = Samples.GetElementSize();
		void* Copy = NULL;
		Samples.GetCopy(&Copy, FALSE);
		const BYTE* Src = (BYTE*)Copy;
		UBOOL Good = TRUE;
		for (INT I = 0; Good && I < Ambiguous.Num(); ++I)
			Good = appMemcmp(Src + Ambiguous(I).X*Size, Src + Ambiguous(I).Y*Size, Size) == 0;
		if (Good && !Identity)
		{
			Samples.Lock(LOCK_READ_WRITE);
			BYTE* Dest = (BYTE*)Samples.Realloc(NewToOld.Num());
			for (INT I = 0; I < NewToOld.Num(); ++I)
				appMemcpy(Dest + I*Size, Src + NewToOld(I)*Size, Size);
			Samples.Unlock();
		}
		appFree(Copy);
		return Good;
	}
};

// One source vertex domain per distinct lit mesh LOD in this map, shared by all its instances.
struct FLightingDomains
{
	TMap<const FStaticMeshRenderData*, FVertexOrder> Orders;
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
			FVertexOrder* Order = Orders.Find(&LOD);
			if (!Order)
			{
				TArray<FLightingVertex> Source;
				if (Ar.IsSaving())
				{
					Source.Reserve(LOD.NumVertices);
					for (UINT V = 0; V < LOD.NumVertices; ++V) Source.AddItem(FLightingVertex::From(LOD,V));
				}
				Ar << Source;
				Order = &Orders.Set(&LOD, FVertexOrder());
				if (Ar.IsLoading() && !Order->Build(Source, LOD)) return FALSE;
			}
			if (Ar.IsLoading())
			{
				if (Light && (!Order->Remap(Light->GetDirectionalSamples()) || !Order->Remap(Light->GetSimpleSamples())))
					return FALSE;
				// A separately owned vertex shadow cannot be reordered independently for each referring component.
				if (L.ShadowVertexBuffers.Num() && (!Order->Identity || Order->Ambiguous.Num())) return FALSE;
			}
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
