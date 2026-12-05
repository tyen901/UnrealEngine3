#pragma pack(push, 8)
#include "../../../External/DirectX9/Include/d3dx9.h"
#pragma pack(pop)

extern IDirect3DDevice9* GLegacyDirect3DDevice9;

namespace D3D9MeshUtilities
{
	namespace
	{
		enum { AtlasSize = 256 };
		const FLOAT AtlasGutter = 2.0f;
		const FLOAT AdjacencyEpsilon = 1.0e-6f;

		struct FUtilVertex
		{
			FVector Position;
			FVector2D UVs[MaxUVChannels];
			FColor Color;
			DWORD SmoothingMask;
		};

		static_assert(sizeof(FUtilVertex) == 0x34);
		const D3DVERTEXELEMENT9 UtilVertexDeclaration[] =
		{
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, Position)), D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, UVs[0])), D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, UVs[1])), D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, UVs[2])), D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 2},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, UVs[3])), D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 3},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, Color)), D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
			{0, static_cast<WORD>(STRUCT_OFFSET(FUtilVertex, SmoothingMask)), D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 1},
			D3DDECL_END()
		};

		class FD3DXMeshAPI
		{
			HMODULE Module;

		public:
			decltype(&D3DXCreateMesh) CreateMesh;
			decltype(&D3DXCleanMesh) CleanMesh;
			decltype(&D3DXUVAtlasCreate) UVAtlasCreate;

			FD3DXMeshAPI()
				: Module(LoadLibraryExW(L"d3dx9_35.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32))
				, CreateMesh(Module ? reinterpret_cast<decltype(CreateMesh)>(GetProcAddress(Module, "D3DXCreateMesh")) : NULL)
				, CleanMesh(Module ? reinterpret_cast<decltype(CleanMesh)>(GetProcAddress(Module, "D3DXCleanMesh")) : NULL)
				, UVAtlasCreate(Module ? reinterpret_cast<decltype(UVAtlasCreate)>(GetProcAddress(Module, "D3DXUVAtlasCreate")) : NULL)
			{}

			~FD3DXMeshAPI()
			{
				if (Module)
				{
					FreeLibrary(Module);
				}
			}
		};

		class FD3DXMeshLock
		{
			ID3DXMesh* Mesh;
			void* VertexData;
			void* IndexData;
			DWORD* AttributeData;

		public:
			FD3DXMeshLock(ID3DXMesh* InMesh, DWORD Flags)
				: Mesh(InMesh), VertexData(NULL), IndexData(NULL), AttributeData(NULL)
			{
				if (SUCCEEDED(Mesh->LockVertexBuffer(Flags, &VertexData)) &&
					SUCCEEDED(Mesh->LockIndexBuffer(Flags, &IndexData)))
				{
					Mesh->LockAttributeBuffer(Flags, &AttributeData);
				}
			}

			~FD3DXMeshLock()
			{
				if (AttributeData)
				{
					Mesh->UnlockAttributeBuffer();
				}
				if (IndexData)
				{
					Mesh->UnlockIndexBuffer();
				}
				if (VertexData)
				{
					Mesh->UnlockVertexBuffer();
				}
			}

			UBOOL IsLocked() const { return VertexData && IndexData && AttributeData; }
			FUtilVertex* Vertices() const { return static_cast<FUtilVertex*>(VertexData); }
			WORD* Indices() const { return static_cast<WORD*>(IndexData); }
			DWORD* Attributes() const { return AttributeData; }
		};

		static UBOOL ConvertStaticMeshTrianglesToD3DXMesh(
			const FD3DXMeshAPI& API, FStaticMeshTriangleBulkData& Triangles, TRefCountPtr<ID3DXMesh>& Mesh)
		{
			const INT NumFaces = Triangles.GetElementCount();
			if (!GLegacyDirect3DDevice9 || NumFaces <= 0 || NumFaces > INT(MAXWORD / 3) ||
				FAILED(API.CreateMesh(NumFaces, NumFaces * 3, D3DXMESH_SYSTEMMEM, UtilVertexDeclaration,
					GLegacyDirect3DDevice9, Mesh.GetInitReference())))
			{
				return FALSE;
			}

			const FD3DXMeshLock Buffers(Mesh, 0);
			if (!Buffers.IsLocked())
			{
				return FALSE;
			}

			const FStaticMeshTriangle* Source = static_cast<const FStaticMeshTriangle*>(Triangles.Lock(LOCK_READ_ONLY));
			for (INT FaceIndex = 0; FaceIndex < NumFaces; ++FaceIndex)
			{
				const FStaticMeshTriangle& Face = Source[FaceIndex];
				Buffers.Attributes()[FaceIndex] = Face.MaterialIndex;
				for (INT CornerIndex = 0; CornerIndex < 3; ++CornerIndex)
				{
					const INT VertexIndex = FaceIndex * 3 + CornerIndex;
					Buffers.Indices()[VertexIndex] = static_cast<WORD>(VertexIndex);
					FUtilVertex& Vertex = Buffers.Vertices()[VertexIndex];
					Vertex.Position = Face.Vertices[CornerIndex];
					Vertex.Color = Face.Colors[CornerIndex];
					Vertex.SmoothingMask = Face.SmoothingMask;
					for (INT UVIndex = 0; UVIndex < MaxUVChannels; ++UVIndex)
					{
						Vertex.UVs[UVIndex] = UVIndex < Face.NumUVs
							? Face.UVs[CornerIndex][UVIndex] : FVector2D(0.0f, 0.0f);
					}
				}
			}
			Triangles.Unlock();
			return TRUE;
		}

		static UBOOL ConvertD3DXMeshToStaticMesh(ID3DXMesh* Mesh, FStaticMeshTriangleBulkData& Triangles, INT NumUVs)
		{
			const FD3DXMeshLock Buffers(Mesh, D3DLOCK_READONLY);
			if (!Buffers.IsLocked())
			{
				return FALSE;
			}

			const UINT NumFaces = Mesh->GetNumFaces();
			Triangles.Lock(LOCK_READ_WRITE);
			FStaticMeshTriangle* Dest = static_cast<FStaticMeshTriangle*>(Triangles.Realloc(NumFaces));
			for (UINT FaceIndex = 0; FaceIndex < NumFaces; ++FaceIndex)
			{
				FStaticMeshTriangle& Face = Dest[FaceIndex];
				appMemzero(&Face, sizeof Face);
				Face.MaterialIndex = Buffers.Attributes()[FaceIndex];
				Face.SmoothingMask = Buffers.Vertices()[Buffers.Indices()[FaceIndex * 3]].SmoothingMask;
				Face.NumUVs = NumUVs;
				for (INT CornerIndex = 0; CornerIndex < 3; ++CornerIndex)
				{
					const FUtilVertex& Vertex = Buffers.Vertices()[Buffers.Indices()[FaceIndex * 3 + CornerIndex]];
					Face.Vertices[CornerIndex] = Vertex.Position;
					Face.Colors[CornerIndex] = Vertex.Color;
					for (INT UVIndex = 0; UVIndex < NumUVs; ++UVIndex)
					{
						Face.UVs[CornerIndex][UVIndex] = Vertex.UVs[UVIndex];
					}
				}
			}
			Triangles.Unlock();
			return TRUE;
		}
	}

	UBOOL GenerateUVs(UStaticMesh* StaticMesh, UINT LODIndex, UINT TexCoordIndex, FLOAT& MaxDesiredStretch, UINT& NumCharts)
	{
		FStaticMeshRenderData& LOD = StaticMesh->LODModels(LODIndex);
		const UINT NumUVs = LOD.VertexBuffer.GetNumTexCoords();
		if (NumUVs > MaxUVChannels || TexCoordIndex >= MaxUVChannels || TexCoordIndex > NumUVs)
		{
			return FALSE;
		}

		const FD3DXMeshAPI API;
		if (!API.CreateMesh || !API.CleanMesh || !API.UVAtlasCreate)
		{
			warnf(TEXT("GenerateUVs failed, couldn't load the D3DX9 mesh tools (d3dx9_35.dll)."));
			return FALSE;
		}

		TRefCountPtr<ID3DXMesh> SourceMesh;
		if (!ConvertStaticMeshTrianglesToD3DXMesh(API, LOD.RawTriangles, SourceMesh))
		{
			warnf(TEXT("GenerateUVs failed, couldn't convert to a D3DXMesh."));
			return FALSE;
		}

		const INT NumAdjacency = SourceMesh->GetNumFaces() * 3;
		TArray<DWORD> Adjacency;
		Adjacency.Add(NumAdjacency);
		if (FAILED(SourceMesh->GenerateAdjacency(AdjacencyEpsilon, Adjacency.GetTypedData())))
		{
			warnf(TEXT("GenerateUVs failed, couldn't generate adjacency info."));
			return FALSE;
		}

		TArray<DWORD> CleanedAdjacency;
		CleanedAdjacency.Add(NumAdjacency);
		TRefCountPtr<ID3DXMesh> CleanedMesh;
		if (FAILED(API.CleanMesh(D3DXCLEAN_SIMPLIFICATION, SourceMesh, Adjacency.GetTypedData(),
			CleanedMesh.GetInitReference(), CleanedAdjacency.GetTypedData(), NULL)))
		{
			warnf(TEXT("GenerateUVs failed, couldn't clean mesh."));
			return FALSE;
		}

		TRefCountPtr<ID3DXMesh> AtlasMesh;
		if (FAILED(API.UVAtlasCreate(CleanedMesh, 0, MaxDesiredStretch, AtlasSize, AtlasSize, AtlasGutter,
			TexCoordIndex, CleanedAdjacency.GetTypedData(), NULL, NULL, NULL, 0.0f, NULL, 0,
			AtlasMesh.GetInitReference(), NULL, NULL, &MaxDesiredStretch, &NumCharts)))
		{
			warnf(TEXT("GenerateUVs failed, D3DXUVAtlasCreate failed."));
			return FALSE;
		}

		if (!ConvertD3DXMeshToStaticMesh(AtlasMesh, LOD.RawTriangles, Max(NumUVs, TexCoordIndex + 1)))
		{
			warnf(TEXT("GenerateUVs failed, couldn't convert the D3DXMesh back to a static mesh."));
			return FALSE;
		}

		StaticMesh->Build();
		return TRUE;
	}
}
