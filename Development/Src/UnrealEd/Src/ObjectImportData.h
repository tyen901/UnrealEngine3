// Typed object references and inline records shared by the editable UE3 text readers.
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
	UObject* Resolve(UObject* Context) const
	{
		UClass* Type = FindObject<UClass>(ANY_PACKAGE, *Class);
		if (!Type) return NULL;
#if UE3_RETAIL_NATIVE_LOOKUP
		// Use the same typed outer traversal as tagged properties. Legal exports
		// of different classes may have the same name under the same package.
		const TCHAR* Sep = appStrchr(*Path, '.');
		UObject* Value = Sep && Sep != *Path
			? UObjectProperty::FindImportedObject(NULL, Context, Type, Type, *Path, PPF_AuthoredObjectPaths)
			: (Type == UPackage::StaticClass() ? FindObject<UPackage>(NULL, *Path, TRUE) : NULL);
#else
		UObject* Value = UObject::StaticFindObject(Type, ANY_PACKAGE, *Path, TRUE);
		UPackage* Owner = Context->GetOutermost();
		if (!Value && Path != Owner->GetName() && !Path.StartsWith(Owner->GetName() + TEXT(".")))
			Value = UObject::StaticLoadObject(Type, NULL, *Path, NULL, LOAD_NoWarn, NULL);
#endif
		return Value && Value->GetClass() == Type && !(Value->GetOutermost()->PackageFlags & PKG_Cooked) ? Value : NULL;
	}
};

struct FBakedData
{
	FReference Owner;
	TArray<FReference> References;
	TArray<BYTE> Bytes;
	INT HasStack = 0;
	INT PackageOrigin = 0;
	UBOOL HasPackageNames = FALSE;

	UBOOL Read(const TCHAR* Header, const TCHAR*& Text, const TCHAR* EndTag = TEXT("BakedData"))
	{
		INT Size = 0;
		Parse(Header, TEXT("HasStack="), HasStack);
		HasPackageNames = Parse(Header, TEXT("PackageOrigin="), PackageOrigin);
		if (!Owner.Read(Header) || !Parse(Header, TEXT("Bytes="), Size) || Size <= 0)
			return FALSE;
		FString Line;
		while (ParseLine(&Text, Line, TRUE))
		{
			const TCHAR* Str = *Line;
			if (GetEND(&Str, EndTag))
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

	explicit FBindingArchive(FArchive& Inner, UBOOL bTransaction = TRUE) : FArchiveProxy(Inner)
	{
		// The transaction representation of lighting bulk contains the samples, never package file offsets.
		ArIsTransacting = bTransaction;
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


// The native archive reads a detached object body, never physical replication slots.
// Names keep the base and instance number separate; object indices use authored identities.
class FNativeBodyReader : public FBindingArchive
{
public:
	TArray<FString> Names;
	INT OffsetBias;
	UBOOL UsePackageNames;

	FNativeBodyReader(FArchive& Reader, const FBakedData& Block)
		: FBindingArchive(Reader, FALSE), OffsetBias(0), UsePackageNames(Block.HasPackageNames)
	{
		if (UsePackageNames)
		{
			Reader << Names;
			OffsetBias = Block.PackageOrigin - Reader.Tell();
		}
	}
	virtual INT Tell() { return InnerArchive.Tell() + OffsetBias; }
	virtual INT TotalSize() { return InnerArchive.TotalSize() + OffsetBias; }
	virtual void Seek(INT Position) { InnerArchive.Seek(Position - OffsetBias); }
	FArchive& operator<<(FName& Value) override
	{
		INT Number = 0;
		if (UsePackageNames)
		{
			INT Slot = INDEX_NONE;
			InnerArchive << Slot << Number;
			if (!Names.IsValidIndex(Slot)) { ArIsError = TRUE; return *this; }
			Value = FName(*Names(Slot), Number);
			return *this;
		}
		FString Base;
		InnerArchive << Base << Number;
		Value = FName(Base.Len() ? *Base : TEXT("None"), Number);
		return *this;
	}
};

// Retail cooked static meshes may contain the original render topology but no editor
// triangles. Recover only the missing source representation; never rebuild the
// already-authored tangent bases, buffers or collision from guessed smoothing groups.
inline UBOOL RestoreStaticMeshSource(UStaticMesh& Mesh)
{
	while (Mesh.LODInfo.Num() < Mesh.LODModels.Num())
		Mesh.LODInfo.AddItem(FStaticMeshLODInfo());
	for (INT L = 0; L < Mesh.LODModels.Num(); ++L)
	{
		FStaticMeshRenderData& LOD = Mesh.LODModels(L);
		FStaticMeshLODInfo& Info = Mesh.LODInfo(L);
		Info.Elements.Empty();
		for (INT S = 0; S < LOD.Elements.Num(); ++S)
		{
			const FStaticMeshElement& Section = LOD.Elements(S);
			FStaticMeshLODElement& Settings = Info.Elements(Info.Elements.AddZeroed());
			Settings.Material = Section.Material;
			Settings.bEnableCollision = Section.EnableCollision;
			Settings.bEnableShadowCasting = Section.bEnableShadowCasting;
		}
		if (LOD.RawTriangles.GetElementCount() || !LOD.IndexBuffer.Indices.Num())
			continue;

		const INT UVs = LOD.VertexBuffer.GetNumTexCoords();
		if (UVs < 0 || UVs > 8)
			return FALSE;
		TArray<FStaticMeshTriangle> Recovered;
		Recovered.Reserve(LOD.IndexBuffer.Indices.Num() / 3);
		for (INT S = 0; S < LOD.Elements.Num(); ++S)
		{
			const FStaticMeshElement& Section = LOD.Elements(S);
			if (QWORD(Section.FirstIndex) + QWORD(Section.NumTriangles) * 3 > QWORD(LOD.IndexBuffer.Indices.Num()))
				return FALSE;
			INT Fragment = 0, FacesInFragment = 0;
			for (UINT Face = 0; Face < Section.NumTriangles; ++Face)
			{
				if (Section.Fragments.Num())
				{
					while (Fragment < Section.Fragments.Num() && FacesInFragment >= Section.Fragments(Fragment).NumPrimitives)
					{
						++Fragment;
						FacesInFragment = 0;
					}
					if (!Section.Fragments.IsValidIndex(Fragment)) return FALSE;
					++FacesInFragment;
				}
				FStaticMeshTriangle& Triangle = Recovered(Recovered.AddZeroed());
				Triangle.MaterialIndex = S;
				Triangle.FragmentIndex = Fragment;
				Triangle.NumUVs = UVs;
				for (INT C = 0; C < 3; ++C)
				{
					const UINT V = LOD.IndexBuffer.Indices(Section.FirstIndex + Face * 3 + C);
					if (V >= LOD.VertexBuffer.GetNumVertices() || V >= LOD.PositionVertexBuffer.GetNumVertices())
						return FALSE;
					Triangle.Vertices[C] = LOD.PositionVertexBuffer.VertexPosition(V);
					Triangle.Colors[C] = LOD.VertexBuffer.VertexColor(V);
					for (INT U = 0; U < UVs; ++U)
						Triangle.UVs[C][U] = LOD.VertexBuffer.GetVertexUV(V, U);
				}
			}
		}
		if (Recovered.Num() * 3 != LOD.IndexBuffer.Indices.Num()) return FALSE;
		LOD.RawTriangles.Lock(LOCK_READ_WRITE);
		appMemcpy(LOD.RawTriangles.Realloc(Recovered.Num()), Recovered.GetTypedData(), Recovered.Num() * sizeof(FStaticMeshTriangle));
		LOD.RawTriangles.Unlock();
	}
	return TRUE;
}

inline UBOOL ImportNativeBody(FBakedData& Block, UObject* Object, FFeedbackContext* Warn)
{
	if (!Object || Object->GetClass()->GetPathName() != Block.Owner.Class ||
		Object->GetPathName() != Block.Owner.Path)
	{
		Warn->Logf(NAME_Error, TEXT("Native body for %s %s cannot be applied to %s"),
			*Block.Owner.Class, *Block.Owner.Path, Object ? *Object->GetFullName() : TEXT("None"));
		return FALSE;
	}
	FMemoryReader Reader(Block.Bytes, TRUE);
	FNativeBodyReader Ar(Reader, Block);
	for (INT I = 0; I < Block.References.Num(); ++I)
	{
		UObject* Target = Block.References(I).Resolve(Object);
		if (!Target)
		{
			Warn->Logf(NAME_Error, TEXT("%s: unresolved native reference %s %s"), *Block.Owner.Path,
				*Block.References(I).Class, *Block.References(I).Path);
			return FALSE;
		}
		Ar.Objects.AddItem(Target);
	}
	if (Block.HasStack) Object->SetFlags(RF_HasStack);
	else Object->ClearFlags(RF_HasStack);
	// An incremental import replaces the buffers of an already-loaded mesh. Its
	// native editor hook retires render resources and waits before LOD arrays resize.
	UStaticMesh* ExistingStatic = Cast<UStaticMesh>(Object);
	USkeletalMesh* ExistingSkin = Cast<USkeletalMesh>(Object);
	if ((ExistingStatic && ExistingStatic->LODModels.Num()) || (ExistingSkin && ExistingSkin->LODModels.Num()))
		Object->PreEditChange(NULL);
	Object->Serialize(Ar);
	if (Ar.IsError() || Reader.IsError() || !Reader.AtEnd())
	{
		Warn->Logf(NAME_Error, TEXT("%s: native reader consumed %d/%d bytes"), *Block.Owner.Path,
			Reader.Tell(), Reader.TotalSize());
		return FALSE;
	}
	if (USkeletalMesh* Mesh = Cast<USkeletalMesh>(Object))
	{
		// Native package loading establishes this pose cache in PostLoad; detached
		// bodies must do so before collision editing or saving reads it.
		Mesh->RefBasesInvMatrix.Empty();
		Mesh->CalculateInvRefMatrices();
	}
	if (UStaticMesh* Mesh = Cast<UStaticMesh>(Object))
		if (!RestoreStaticMeshSource(*Mesh))
		{
			Warn->Logf(NAME_Error, TEXT("%s: cannot rebuild editable source triangles from the authored LOD sections"), *Block.Owner.Path);
			return FALSE;
		}
	return TRUE;
}
}
