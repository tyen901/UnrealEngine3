#pragma once

#include <array>
#include <span>
#include <vector>

namespace UE3::Navigation
{
struct FPoint
{
	float X, Y, Z;
};

struct FExportedVertex
{
	float X, Y, Z;
};

struct FExclusion
{
	std::span<const FPoint> Vertices;
	float MinZ, MaxZ;
};

struct FBuildSettings
{
	float CellSize;
	float CellHeight;
	float AgentHeight;
	float MaxClearance;
	float MaxSlope;
	float MaxStep;
	float MaxDrop;
	float ContourError;
	int MaxVerticesPerPolygon;
};

struct FPolygon
{
	std::vector<int> Vertices;
	float Height;
	bool Border;
};

struct FDrop
{
	FPoint Top;
	float Height;
};

struct FBuildInput
{
	std::span<const FExportedVertex> Vertices;
	std::span<const std::array<int, 3>> Triangles;
	std::span<const FExclusion> Exclusions;
	std::span<const FPoint> Seeds;
	FPoint SeedExtent;
	bool (*WithinBounds)(float X, float Y, float MinZ, float MaxZ, void* Context);
	void* BoundsContext;
};

struct FBuildOutput
{
	std::vector<FPoint> Vertices;
	std::vector<FPolygon> Polygons;
	std::vector<FDrop> Drops;
};

bool BuildPylonMesh(const FBuildSettings& Settings, const FBuildInput& Input, FBuildOutput& Output);
}
