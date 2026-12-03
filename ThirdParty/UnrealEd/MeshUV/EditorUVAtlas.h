#pragma once

namespace EditorUVAtlas
{
	struct FCorner
	{
		float X, Y, Z, U, V;
	};

	struct FBatch
	{
		FCorner* Corners;
		const unsigned* Adjacency;
		unsigned FaceCount;
	};

	struct FOptions
	{
		unsigned TextureSize;
		float Gutter;
		unsigned ChartLimit;
		float Stretch;
		const int* SelectedEdges;
		unsigned SelectionCount;
		bool HasSelection;
		void (*Progress)(float);
	};

	// Corners remain in source face order. Neither batch is written on failure.
	int Pack(const FBatch& Generate, const FBatch& Existing, const FOptions& Options,
		unsigned& ChartCount, float& Stretch);
}
