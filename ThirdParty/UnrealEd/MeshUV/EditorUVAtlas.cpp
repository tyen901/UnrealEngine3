#include "EditorUVAtlas.h"
#include <UVAtlas.h>
#include <DirectXMesh.h>
#include <cstring>
#include <numeric>
#include <stdexcept>

namespace EditorUVAtlas
{
	namespace
	{
		using namespace DirectX;

		struct FMesh
		{
			std::vector<UVAtlasVertex> Vertices;
			std::vector<uint32_t> Indices, Adjacency;
		};

		HRESULT Read(const FBatch& Source, bool CleanMesh, FMesh& Mesh)
		{
			const size_t Corners = static_cast<size_t>(Source.FaceCount) * 3;
			Mesh.Indices.resize(Corners);
			std::iota(Mesh.Indices.begin(), Mesh.Indices.end(), 0u);
			Mesh.Adjacency.assign(Source.Adjacency, Source.Adjacency + Corners);
			Mesh.Vertices.reserve(Corners);
			for (size_t I = 0; I != Corners; ++I)
			{
				const auto& C = Source.Corners[I];
				Mesh.Vertices.push_back({{C.X, C.Y, C.Z}, {C.U, C.V}});
			}

			if (CleanMesh)
			{
				std::vector<uint32_t> Duplicates;
				HRESULT Hr = Clean(Mesh.Indices.data(), Source.FaceCount, Corners, Mesh.Adjacency.data(),
					nullptr, Duplicates, true);
				if (FAILED(Hr)) return Hr;
				Mesh.Vertices.reserve(Corners + Duplicates.size());
				for (auto SourceVertex : Duplicates)
					Mesh.Vertices.push_back(Mesh.Vertices[SourceVertex]);
			}
			return S_OK;
		}

		HRESULT Partition(FMesh& Mesh, const FOptions& Options,
			const std::function<HRESULT(float)>& Progress, unsigned& ChartCount, float& Stretch)
		{
			std::vector<XMFLOAT3> Positions;
			Positions.reserve(Mesh.Vertices.size());
			for (const auto& Vertex : Mesh.Vertices)
				Positions.push_back(Vertex.pos);

			std::vector<uint32_t> FalseEdges;
			if (Options.HasSelection)
			{
				FalseEdges.assign(Mesh.Adjacency.size(), UINT32_MAX);
				for (unsigned I = 0; I < Options.SelectionCount; ++I)
				{
					const auto Edge = static_cast<unsigned>(Options.SelectedEdges[I]);
					if (Edge >= FalseEdges.size()) return E_INVALIDARG;
					const auto OtherFace = Mesh.Adjacency[Edge];
					if (OtherFace == UINT32_MAX) continue;
					FalseEdges[Edge] = OtherFace;
					for (size_t J = size_t(OtherFace) * 3; J < size_t(OtherFace) * 3 + 3; ++J)
						if (Mesh.Adjacency[J] == Edge / 3) FalseEdges[J] = Edge / 3;
				}
			}

			FMesh Result;
			std::vector<uint8_t> IndexBytes;
			size_t Charts = ChartCount;
			const HRESULT Hr = UVAtlasPartition(Positions.data(), Positions.size(), Mesh.Indices.data(),
				DXGI_FORMAT_R32_UINT, Mesh.Indices.size() / 3, Options.ChartLimit, Options.Stretch,
				Mesh.Adjacency.data(), Options.HasSelection ? FalseEdges.data() : nullptr, nullptr, Progress,
				0.01f, UVATLAS_GEODESIC_QUALITY, Result.Vertices, IndexBytes, nullptr, nullptr,
				Result.Adjacency, &Stretch, &Charts);
			ChartCount = static_cast<unsigned>(Charts);
			if (FAILED(Hr)) return Hr;

			Result.Indices.resize(Mesh.Indices.size());
			std::memcpy(Result.Indices.data(), IndexBytes.data(), IndexBytes.size());
			for (auto& Vertex : Result.Vertices)
			{
				Vertex.uv.x /= 2048.0f;
				Vertex.uv.y /= 2048.0f;
			}
			Mesh = std::move(Result);
			return S_OK;
		}

		HRESULT Build(const FBatch& Generate, const FBatch& Existing, const FOptions& Options,
			unsigned& ChartCount, float& Stretch)
		{
			if (uint64_t(Generate.FaceCount) + Existing.FaceCount >= UINT32_MAX / 3) return E_INVALIDARG;
			if (!Generate.FaceCount && !Existing.FaceCount) return E_INVALIDARG;

			std::function<HRESULT(float)> Progress;
			if (Options.Progress)
				Progress = [&](float Fraction) -> HRESULT { Options.Progress(Fraction); return S_OK; };

			FMesh Atlas;
			if (Generate.FaceCount)
			{
				auto Hr = Read(Generate, !Options.HasSelection, Atlas);
				if (FAILED(Hr)) return Hr;
				Hr = Partition(Atlas, Options, Progress, ChartCount, Stretch);
				if (FAILED(Hr)) return Hr;
			}
			if (Existing.FaceCount)
			{
				FMesh Charted;
				auto Hr = Read(Existing, true, Charted);
				if (FAILED(Hr)) return Hr;
				const size_t BaseVertex = Atlas.Vertices.size();
				if (BaseVertex + uint64_t(Charted.Vertices.size()) >= UINT32_MAX) return E_INVALIDARG;
				Atlas.Vertices.insert(Atlas.Vertices.end(), Charted.Vertices.begin(), Charted.Vertices.end());
				for (auto I : Charted.Indices) Atlas.Indices.push_back(static_cast<uint32_t>(BaseVertex + I));
				for (auto Other : Charted.Adjacency)
					Atlas.Adjacency.push_back(Other == UINT32_MAX ? UINT32_MAX : Generate.FaceCount + Other);
			}

			std::vector<uint8_t> Bytes(Atlas.Indices.size() * sizeof(uint32_t));
			std::memcpy(Bytes.data(), Atlas.Indices.data(), Bytes.size());
			const auto Hr = UVAtlasPack(Atlas.Vertices, Bytes, DXGI_FORMAT_R32_UINT, Options.TextureSize,
				Options.TextureSize, Options.Gutter, Atlas.Adjacency, Progress, 0.01f);
			if (FAILED(Hr)) return Hr;

			// UVAtlas writes UVs to indexed vertices; UE3 stores them on independent face corners.
			size_t Index = 0;
			for (const FBatch* Batch : {&Generate, &Existing})
			{
				for (size_t I = 0; I < size_t(Batch->FaceCount) * 3; ++I, ++Index)
				{
					auto& Corner = Batch->Corners[I];
					const auto& UV = Atlas.Vertices[Atlas.Indices[Index]].uv;
					Corner.U = UV.x;
					Corner.V = UV.y;
				}
			}
			return S_OK;
		}
	}

	int Pack(const FBatch& Generate, const FBatch& Existing, const FOptions& Options,
		unsigned& ChartCount, float& Stretch)
	{
		try { return Build(Generate, Existing, Options, ChartCount, Stretch); }
		catch (const std::bad_alloc&) { return E_OUTOFMEMORY; }
		catch (const std::length_error&) { return E_OUTOFMEMORY; }
	}
}
