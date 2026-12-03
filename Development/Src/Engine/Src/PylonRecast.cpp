#if UE3_GENERIC_EDITOR && WITH_RECAST

#include "PylonRecast.h"

#pragma pack(push,8)
#include "Recast.h"
#pragma pack(pop)

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <vector>

namespace UE3::Navigation
{
namespace
{
constexpr int DirectionCount = 4;

struct FCell
{
	int X, Z;
};

int CellIndex(const rcCompactHeightfield& Mesh, FCell Cell)
{
	return Cell.X + Cell.Z * Mesh.width;
}

float WorldX(const rcCompactHeightfield& Mesh, int X)
{
	return -(Mesh.bmin[0] + (X + 0.5f) * Mesh.cs);
}

float WorldY(const rcCompactHeightfield& Mesh, int Z)
{
	return -(Mesh.bmin[2] + (Z + 0.5f) * Mesh.cs);
}

float WorldZ(const rcCompactHeightfield& Mesh, int Y)
{
	return Mesh.bmin[1] + Y * Mesh.ch;
}

std::vector<float> ToRecast(std::span<const FPoint> Points)
{
	std::vector<float> Result;
	Result.reserve(Points.size() * 3);
	for (const auto& Point : Points)
	{
		Result.push_back(-Point.X);
		Result.push_back(Point.Z);
		Result.push_back(-Point.Y);
	}
	return Result;
}

void ApplyBounds(rcHeightfield& Heightfield, const FBuildInput& Input)
{
	if (!Input.WithinBounds)
	{
		return;
	}
	for (int Z = 0; Z < Heightfield.height; ++Z)
	{
		const float Y = -(Heightfield.bmin[2] + (Z + 0.5f) * Heightfield.cs);
		for (int X = 0; X < Heightfield.width; ++X)
		{
			const float WorldX = -(Heightfield.bmin[0] + (X + 0.5f) * Heightfield.cs);
			for (auto* Span = Heightfield.spans[X + Z * Heightfield.width]; Span; Span = Span->next)
			{
				const float MinZ = Heightfield.bmin[1] + Span->smin * Heightfield.ch;
				const float MaxZ = Heightfield.bmin[1] + Span->smax * Heightfield.ch;
				if (Span->area != RC_NULL_AREA && !Input.WithinBounds(WorldX, Y, MinZ, MaxZ, Input.BoundsContext))
				{
					Span->area = RC_NULL_AREA;
				}
			}
		}
	}
}

void ApplyExclusions(rcContext& Context, rcCompactHeightfield& Mesh, std::span<const FExclusion> Exclusions)
{
	for (const auto& Exclusion : Exclusions)
	{
		if (Exclusion.Vertices.size() >= 3 && Exclusion.MinZ <= Exclusion.MaxZ)
		{
			const auto Outline = ToRecast(Exclusion.Vertices);
			rcMarkConvexPolyArea(&Context, Outline.data(), static_cast<int>(Exclusion.Vertices.size()),
				Exclusion.MinZ, Exclusion.MaxZ, RC_NULL_AREA, Mesh);
		}
	}
}

struct FSpanAt
{
	int Index;
	FCell Cell;
};

FSpanAt ClosestWalkableSpan(const rcCompactHeightfield& Mesh, FPoint Point, FPoint Extent)
{
	const auto Coordinate = [](float World, float Origin, float CellSize, int Last)
	{
		const float Grid = std::floor((World - Origin) / CellSize);
		return static_cast<int>(std::clamp(Grid, 0.0f, static_cast<float>(Last)));
	};
	const int FirstX = Coordinate(-Point.X - Extent.X, Mesh.bmin[0], Mesh.cs, Mesh.width - 1);
	const int LastX = Coordinate(-Point.X + Extent.X, Mesh.bmin[0], Mesh.cs, Mesh.width - 1);
	const int FirstZ = Coordinate(-Point.Y - Extent.Y, Mesh.bmin[2], Mesh.cs, Mesh.height - 1);
	const int LastZ = Coordinate(-Point.Y + Extent.Y, Mesh.bmin[2], Mesh.cs, Mesh.height - 1);
	float BestScore = std::numeric_limits<float>::infinity();
	FSpanAt Best{-1, {0, 0}};
	for (int Z = FirstZ; Z <= LastZ; ++Z)
	{
		const float DY = WorldY(Mesh, Z) - Point.Y;
		if (std::abs(DY) > Extent.Y)
		{
			continue;
		}
		for (int X = FirstX; X <= LastX; ++X)
		{
			const float DX = WorldX(Mesh, X) - Point.X;
			if (std::abs(DX) > Extent.X)
			{
				continue;
			}
			const auto& Cell = Mesh.cells[CellIndex(Mesh, {X, Z})];
			for (int I = Cell.index, End = I + Cell.count; I < End; ++I)
			{
				const float DZ = WorldZ(Mesh, Mesh.spans[I].y) - Point.Z;
				const float Score = DX * DX + DY * DY + DZ * DZ;
				if (Mesh.areas[I] != RC_NULL_AREA && std::abs(DZ) <= Extent.Z && Score < BestScore)
				{
					BestScore = Score;
					Best = {static_cast<int>(I), {X, Z}};
				}
			}
		}
	}
	return Best;
}

FCell NeighborCell(FCell Cell, int Direction)
{
	return {Cell.X + rcGetDirOffsetX(Direction), Cell.Z + rcGetDirOffsetY(Direction)};
}

FSpanAt FindLanding(const rcCompactHeightfield& Mesh, FSpanAt From, int Direction, const FBuildSettings& Settings)
{
	const auto Next = NeighborCell(From.Cell, Direction);
	const FSpanAt None{-1, Next};
	if (Next.X < 0 || Next.Z < 0 || Next.X >= Mesh.width || Next.Z >= Mesh.height)
	{
		return None;
	}
	const auto& Source = Mesh.spans[From.Index];
	const auto& Cell = Mesh.cells[CellIndex(Mesh, Next)];
	for (int I = static_cast<int>(Cell.index + Cell.count) - 1; I >= static_cast<int>(Cell.index); --I)
	{
		const auto& Landing = Mesh.spans[I];
		const int Rise = static_cast<int>(Source.y) - Landing.y;
		if (Rise <= 0)
		{
			continue;
		}
		const float Drop = Rise * Mesh.ch;
		const float CrossingClearance = std::min<int>(Source.h, static_cast<int>(Landing.h) - Rise) * Mesh.ch;
		if (Mesh.areas[I] != RC_NULL_AREA && Drop > Settings.MaxStep && Drop <= Settings.MaxDrop
			&& CrossingClearance >= Settings.AgentHeight)
		{
			return {I, Next};
		}
	}
	return None;
}

void KeepSeededSpans(rcCompactHeightfield& Mesh, const FBuildInput& Input, const FBuildSettings& Settings)
{
	std::vector<unsigned char> Seen(Mesh.spanCount, 0);
	std::vector<FSpanAt> Queue;
	const auto Add = [&](FSpanAt Candidate)
	{
		if (Candidate.Index >= 0 && !Seen[Candidate.Index] && Mesh.areas[Candidate.Index] != RC_NULL_AREA)
		{
			Seen[Candidate.Index] = 1;
			Queue.push_back(Candidate);
		}
	};
	for (auto Seed : Input.Seeds)
	{
		Add(ClosestWalkableSpan(Mesh, Seed, Input.SeedExtent));
	}
	for (std::size_t I = 0; I < Queue.size(); ++I)
	{
		const auto Current = Queue[I];
		const auto& Span = Mesh.spans[Current.Index];
		for (int Direction = 0; Direction < DirectionCount; ++Direction)
		{
			const int Link = rcGetCon(Span, Direction);
			if (Link == RC_NOT_CONNECTED)
			{
				Add(FindLanding(Mesh, Current, Direction, Settings));
			}
			else
			{
				const auto Next = NeighborCell(Current.Cell, Direction);
				const auto& Cell = Mesh.cells[CellIndex(Mesh, Next)];
				Add({static_cast<int>(Cell.index) + Link, Next});
			}
		}
	}
	for (int I = 0; I < Mesh.spanCount; ++I)
	{
		if (!Seen[I])
		{
			Mesh.areas[I] = RC_NULL_AREA;
		}
	}
}

void FindDrops(const rcCompactHeightfield& Mesh, const FBuildSettings& Settings, FBuildOutput& Output)
{
	for (int Z = 0; Z < Mesh.height; ++Z)
	{
		for (int X = 0; X < Mesh.width; ++X)
		{
			const auto& Cell = Mesh.cells[CellIndex(Mesh, {X, Z})];
			for (int I = Cell.index, End = I + Cell.count; I < End; ++I)
			{
				if (Mesh.areas[I] == RC_NULL_AREA)
				{
					continue;
				}
				const auto& Source = Mesh.spans[I];
				for (int Direction = 0; Direction < DirectionCount; ++Direction)
				{
					if (rcGetCon(Source, Direction) != RC_NOT_CONNECTED)
					{
						continue;
					}
					const auto Landing = FindLanding(Mesh, {I, {X, Z}}, Direction, Settings);
					if (Landing.Index >= 0)
					{
						Output.Drops.push_back({{
							(WorldX(Mesh, X) + WorldX(Mesh, Landing.Cell.X)) * 0.5f,
							(WorldY(Mesh, Z) + WorldY(Mesh, Landing.Cell.Z)) * 0.5f,
							WorldZ(Mesh, Source.y)},
							(Source.y - Mesh.spans[Landing.Index].y) * Mesh.ch});
					}
				}
			}
		}
	}
}

bool InsidePolygon(float X, float Z, const rcPolyMesh& Polys, const unsigned short* Vertices, int Count)
{
	bool Inside = false;
	for (int I = 0, J = Count - 1; I < Count; J = I++)
	{
		const auto* A = &Polys.verts[Vertices[I] * 3];
		const auto* B = &Polys.verts[Vertices[J] * 3];
		if ((A[2] > Z) != (B[2] > Z) &&
			X < A[0] + (B[0] - static_cast<float>(A[0])) * (Z - A[2]) / (B[2] - static_cast<float>(A[2])))
		{
			Inside = !Inside;
		}
	}
	return Inside;
}

float PolygonClearance(const rcPolyMesh& Polys, const unsigned short* Vertices, int Count,
	unsigned short Region, const rcCompactHeightfield& Heightfield, float MaxClearance, float MaxStep)
{
	int MinX = Heightfield.width, MinZ = Heightfield.height, MaxX = 0, MaxZ = 0;
	int MinY = std::numeric_limits<int>::max(), MaxY = 0;
	for (int I = 0; I < Count; ++I)
	{
		const auto* V = &Polys.verts[Vertices[I] * 3];
		MinX = std::min(MinX, static_cast<int>(V[0]));
		MinY = std::min(MinY, static_cast<int>(V[1]));
		MinZ = std::min(MinZ, static_cast<int>(V[2]));
		MaxX = std::max(MaxX, static_cast<int>(V[0]));
		MaxY = std::max(MaxY, static_cast<int>(V[1]));
		MaxZ = std::max(MaxZ, static_cast<int>(V[2]));
	}
	const int HeightTolerance = static_cast<int>(std::ceil(MaxStep / Heightfield.ch));
	float Clearance = MaxClearance;
	for (int Z = MinZ; Z < std::min(MaxZ, Heightfield.height); ++Z)
	{
		for (int X = MinX; X < std::min(MaxX, Heightfield.width); ++X)
		{
			if (!InsidePolygon(X + 0.5f, Z + 0.5f, Polys, Vertices, Count))
			{
				continue;
			}
			const auto& Cell = Heightfield.cells[CellIndex(Heightfield, {X, Z})];
			for (int I = Cell.index, End = I + Cell.count; I < End; ++I)
			{
				const auto& Span = Heightfield.spans[I];
				if (Heightfield.areas[I] != RC_NULL_AREA && (Region == RC_MULTIPLE_REGS || Region == Span.reg)
					&& Span.y >= MinY - HeightTolerance && Span.y <= MaxY + HeightTolerance)
				{
					Clearance = std::min(Clearance, Span.h * Heightfield.ch);
				}
			}
		}
	}
	return Clearance;
}

bool ValidInput(const FBuildSettings& Settings, const FBuildInput& Input)
{
	const auto Finite = [](auto P)
	{
		return std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z);
	};
	if (!std::isfinite(Settings.CellSize) || !std::isfinite(Settings.CellHeight) ||
		!std::isfinite(Settings.AgentHeight) || !std::isfinite(Settings.MaxClearance) ||
		!std::isfinite(Settings.MaxStep) || !std::isfinite(Settings.MaxDrop) ||
		!std::isfinite(Settings.MaxSlope) || !std::isfinite(Settings.ContourError) ||
		Settings.CellSize <= 0 || Settings.CellHeight <= 0 || Settings.AgentHeight <= 0 ||
		Settings.MaxClearance < Settings.AgentHeight || Settings.MaxStep < 0 || Settings.MaxDrop < 0 ||
		Settings.MaxSlope < 0 || Settings.MaxSlope >= 90 || Settings.ContourError < 0 ||
		Settings.MaxVerticesPerPolygon < 3 || !Finite(Input.SeedExtent) ||
		Input.SeedExtent.X < 0 || Input.SeedExtent.Y < 0 || Input.SeedExtent.Z < 0 ||
		Input.Vertices.empty() || Input.Triangles.empty() ||
		Input.Vertices.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() / 3) ||
		Input.Triangles.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() / 3))
	{
		return false;
	}
	for (const auto& Triangle : Input.Triangles)
	{
		for (int Index : Triangle)
		{
			if (Index < 0 || static_cast<std::size_t>(Index) >= Input.Vertices.size())
			{
				return false;
			}
		}
	}
	return std::all_of(Input.Vertices.begin(), Input.Vertices.end(), Finite) &&
		std::all_of(Input.Seeds.begin(), Input.Seeds.end(), Finite);
}
}

bool BuildPylonMesh(const FBuildSettings& Settings, const FBuildInput& Input, FBuildOutput& Output)
{
	Output = {};
	if (!ValidInput(Settings, Input))
	{
		return false;
	}

	rcContext Context(false);
	std::vector<float> Vertices;
	Vertices.reserve(Input.Vertices.size() * 3);
	for (const auto& Vertex : Input.Vertices)
	{
		Vertices.insert(Vertices.end(), {Vertex.X, Vertex.Y, Vertex.Z});
	}
	std::vector<int> Triangles;
	Triangles.reserve(Input.Triangles.size() * 3);
	for (const auto& Triangle : Input.Triangles)
	{
		Triangles.insert(Triangles.end(), Triangle.begin(), Triangle.end());
	}
	const int VertexCount = static_cast<int>(Input.Vertices.size());
	const int TriangleCount = static_cast<int>(Input.Triangles.size());
	if (Settings.AgentHeight / Settings.CellHeight >= RC_SPAN_MAX_HEIGHT
		|| Settings.MaxStep / Settings.CellHeight >= RC_SPAN_MAX_HEIGHT)
	{
		return false;
	}
	const int WalkableHeight = static_cast<int>(std::ceil(Settings.AgentHeight / Settings.CellHeight));
	const int WalkableClimb = static_cast<int>(std::floor(Settings.MaxStep / Settings.CellHeight));

	float Min[3], Max[3];
	rcCalcBounds(Vertices.data(), VertexCount, Min, Max);
	// Leave room for the floor voxel and agent clearance when the highest surface is flat.
	Min[1] -= Settings.CellHeight;
	Max[1] += Settings.MaxClearance + Settings.CellHeight;
	if ((Max[1] - Min[1]) / Settings.CellHeight >= RC_SPAN_MAX_HEIGHT ||
		(Max[0] - Min[0]) / Settings.CellSize >= RC_MESH_NULL_IDX ||
		(Max[2] - Min[2]) / Settings.CellSize >= RC_MESH_NULL_IDX)
	{
		return false;
	}
	int Width, Depth;
	rcCalcGridSize(Min, Max, Settings.CellSize, &Width, &Depth);
	if (Width <= 0 || Depth <= 0 || Width > std::numeric_limits<int>::max() / Depth)
	{
		return false;
	}

	std::unique_ptr<rcHeightfield, decltype(&rcFreeHeightField)> Heightfield(rcAllocHeightfield(), rcFreeHeightField);
	if (!Heightfield || !rcCreateHeightfield(&Context, *Heightfield, Width, Depth, Min, Max,
		Settings.CellSize, Settings.CellHeight))
	{
		return false;
	}
	std::vector<unsigned char> Areas(TriangleCount, RC_NULL_AREA);
	rcMarkWalkableTriangles(&Context, Settings.MaxSlope, Vertices.data(), VertexCount, Triangles.data(), TriangleCount, Areas.data());
	if (!rcRasterizeTriangles(&Context, Vertices.data(), VertexCount, Triangles.data(), Areas.data(), TriangleCount,
		*Heightfield, WalkableClimb))
	{
		return false;
	}
	rcFilterLowHangingWalkableObstacles(&Context, WalkableClimb, *Heightfield);
	rcFilterWalkableLowHeightSpans(&Context, WalkableHeight, *Heightfield);
	ApplyBounds(*Heightfield, Input);

	std::unique_ptr<rcCompactHeightfield, decltype(&rcFreeCompactHeightfield)> Compact(
		rcAllocCompactHeightfield(), rcFreeCompactHeightfield);
	if (!Compact || !rcBuildCompactHeightfield(&Context, WalkableHeight, WalkableClimb, *Heightfield, *Compact))
	{
		return false;
	}
	Heightfield.reset();
	if (Compact->spanCount == 0)
	{
		return true;
	}
	ApplyExclusions(Context, *Compact, Input.Exclusions);
	KeepSeededSpans(*Compact, Input, Settings);

	std::unique_ptr<rcContourSet, decltype(&rcFreeContourSet)> Contours(rcAllocContourSet(), rcFreeContourSet);
	std::unique_ptr<rcPolyMesh, decltype(&rcFreePolyMesh)> Polys(rcAllocPolyMesh(), rcFreePolyMesh);
	if (!Contours || !Polys || !rcBuildDistanceField(&Context, *Compact) ||
		!rcBuildRegions(&Context, *Compact, 0, 0, 0) ||
		!rcBuildContours(&Context, *Compact, Settings.ContourError, 0, *Contours))
	{
		return false;
	}
	if (Contours->nconts == 0)
	{
		return true;
	}
	if (!rcBuildPolyMesh(&Context, *Contours, Settings.MaxVerticesPerPolygon, *Polys)
		|| Polys->nverts >= RC_MESH_NULL_IDX)
	{
		return false;
	}

	for (int I = 0; I < Polys->nverts; ++I)
	{
		const auto* V = &Polys->verts[I * 3];
		Output.Vertices.push_back({-(Polys->bmin[0] + V[0] * Polys->cs),
			-(Polys->bmin[2] + V[2] * Polys->cs), Polys->bmin[1] + V[1] * Polys->ch});
	}
	for (int I = 0; I < Polys->npolys; ++I)
	{
		const auto* V = &Polys->polys[I * Polys->nvp * 2];
		FPolygon Polygon{{}, Settings.MaxClearance, false};
		int Count = 0;
		for (; Count < Polys->nvp && V[Count] != RC_MESH_NULL_IDX; ++Count)
		{
			Polygon.Vertices.push_back(V[Count]);
			Polygon.Border |= (V[Polys->nvp + Count] & RC_BORDER_REG) != 0;
		}
		// The editor exporter reflects the horizontal basis; restore UE3 winding on import.
		std::reverse(Polygon.Vertices.begin(), Polygon.Vertices.end());
		Polygon.Height = PolygonClearance(*Polys, V, Count, Polys->regs[I], *Compact, Settings.MaxClearance, Settings.MaxStep);
		Output.Polygons.push_back(std::move(Polygon));
	}
	FindDrops(*Compact, Settings, Output);
	return true;
}
}

#endif
