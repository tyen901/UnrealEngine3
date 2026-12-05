/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/
#include "Engine.h"

#if !UE3_LEAN_AND_MEAN
#include "D3D9MeshUtils.h"
#if UE3_RETAIL_TD
#include "D3D9MeshUtilsRetail.inl"
#else
#include "EditorUVAtlas.h"

namespace D3D9MeshUtilities
{
	namespace
	{
		struct FTriangleBatch
		{
			TArray<FStaticMeshTriangle> Triangles;
			TArray<EditorUVAtlas::FCorner> Corners;
			TArray<UINT> Adjacency;

			void Add(const FStaticMeshTriangle& Triangle, UINT UVChannel)
			{
				Triangles.AddItem(Triangle);
				for (INT K = 0; K < 3; ++K)
				{
					const FVector& P = Triangle.Vertices[K];
					const FVector2D UV = INT(UVChannel) < Triangle.NumUVs ? Triangle.UVs[K][UVChannel] : FVector2D(0, 0);
					const EditorUVAtlas::FCorner Corner = {P.X, P.Y, P.Z, UV.X, UV.Y};
					Corners.AddItem(Corner);
					Adjacency.AddItem(INDEX_NONE);
				}
			}

			EditorUVAtlas::FBatch View()
			{
				const EditorUVAtlas::FBatch Batch = {Corners.GetTypedData(), Adjacency.GetTypedData(), (UINT)Triangles.Num()};
				return Batch;
			}
		};

		static UBOOL Degenerate(const FStaticMeshTriangle& T)
		{
			for (INT K = 0; K < 3; ++K)
				if ((T.Vertices[K] - T.Vertices[(K + 1) % 3]).IsNearlyZero(THRESH_POINTS_ARE_SAME * 4.0f))
					return TRUE;
			return FALSE;
		}

		static UBOOL Winding(const FStaticMeshTriangle& T, UINT Channel)
		{
			FVector A(T.UVs[0][Channel] - T.UVs[1][Channel], 0);
			FVector B(T.UVs[0][Channel] - T.UVs[2][Channel], 0);
			A.Normalize();
			B.Normalize();
			return (A ^ B).Z > 0;
		}

		static UBOOL EdgesMatch(const FStaticMeshTriangle& A, INT E, const FStaticMeshTriangle& B, INT F,
			UBOOL Existing, UINT Channel)
		{
			const INT ENext = (E + 1) % 3;
			const INT FNext = (F + 1) % 3;
			if (Existing)
			{
				const FLOAT UVTolerance = 1.0f / 1024.0f;
				return (A.UVs[E][Channel] - B.UVs[FNext][Channel]).IsNearlyZero(UVTolerance) &&
					(A.UVs[ENext][Channel] - B.UVs[F][Channel]).IsNearlyZero(UVTolerance);
			}

			if (!!A.bOverrideTangentBasis != !!B.bOverrideTangentBasis ||
				(!A.bOverrideTangentBasis && A.FragmentIndex != B.FragmentIndex))
				return FALSE;
			return (A.Vertices[E] - B.Vertices[FNext]).IsNearlyZero(THRESH_POINTS_ARE_SAME * 4.0f) &&
				(A.Vertices[ENext] - B.Vertices[F]).IsNearlyZero(THRESH_POINTS_ARE_SAME * 4.0f);
		}

		static void FindAdjacency(FTriangleBatch& Batch, UBOOL Existing, UINT Channel, UBOOL SplitMirrors)
		{
			TArray<UBOOL> Windings;
			if (SplitMirrors)
				for (INT I = 0; I < Batch.Triangles.Num(); ++I)
					Windings.AddItem(Winding(Batch.Triangles(I), Channel));
			for (INT A = 0; A < Batch.Triangles.Num(); ++A)
				for (INT B = A + 1; B < Batch.Triangles.Num(); ++B)
				{
					if (SplitMirrors && Windings(A) != Windings(B)) continue;
					for (INT E = 0; E < 3; ++E)
					{
						if (Batch.Adjacency(A * 3 + E) != UINT(INDEX_NONE)) continue;
						for (INT F = 0; F < 3; ++F)
							if (Batch.Adjacency(B * 3 + F) == UINT(INDEX_NONE) &&
								EdgesMatch(Batch.Triangles(A), E, Batch.Triangles(B), F, Existing, Channel))
							{
								Batch.Adjacency(A * 3 + E) = B;
								Batch.Adjacency(B * 3 + F) = A;
								break;
							}
					}
				}
		}

		static void UpdateProgress(float Fraction)
		{
			GWarn->UpdateProgress(INT(Fraction * 100), 100);
		}

		static void Store(const FTriangleBatch& Batch, FStaticMeshTriangle*& Dest, UINT Channel, INT NumUVs, FLOAT Border)
		{
			for (INT I = 0; I < Batch.Triangles.Num(); ++I)
			{
				FStaticMeshTriangle& Triangle = *Dest++;
				Triangle = Batch.Triangles(I);
				for (INT K = 0; K < 3; ++K)
				{
					for (INT UV = Triangle.NumUVs; UV < NumUVs; ++UV)
						Triangle.UVs[K][UV] = FVector2D(0, 0);
					const EditorUVAtlas::FCorner& Corner = Batch.Corners(3 * I + K);
					Triangle.UVs[K][Channel] = FVector2D(Corner.U, Corner.V);
					if (Border != 0.0f)
						for (INT UV = 0; UV < NumUVs; ++UV)
						{
							FVector2D& Coord = Triangle.UVs[K][UV];
							Coord.X = Border + Coord.X * (1.0f - 2.0f * Border);
							Coord.Y = Border + Coord.Y * (1.0f - 2.0f * Border);
						}
				}
				Triangle.NumUVs = NumUVs;
			}
		}

		static UBOOL BuildAtlas(UStaticMesh* Mesh, UINT LODIndex, UINT Channel, UBOOL Layout, UBOOL Keep,
			FLOAT Gutter, FLOAT Border, UBOOL UseStretch, const TArray<INT>* Selected,
			UINT& Charts, FLOAT& Stretch)
		{
			FStaticMeshRenderData& LOD = Mesh->LODModels(LODIndex);
			const UINT OldChannels = LOD.VertexBuffer.GetNumTexCoords();
			if (Channel >= MAX_TEXCOORDS || Channel > OldChannels) return FALSE;
			const INT Count = LOD.RawTriangles.GetElementCount();
			if (!Count)
			{
				if (Layout) return TRUE;
				appMsgf(AMT_OK, *LocalizeUnrealEd(TEXT("GenerateUVs_Error_NoSourceDataAvailable")));
				return FALSE;
			}

			FTriangleBatch Generate, Existing;
			const UBOOL HasSelection = !Layout && !Keep && Selected != NULL;
			const UINT SourceChannel = Layout ? 0 : Channel;
			const FStaticMeshTriangle* Input = (const FStaticMeshTriangle*)LOD.RawTriangles.Lock(LOCK_READ_ONLY);
			UBOOL RemovedGenerate = FALSE, RemovedExisting = FALSE;
			for (INT I = 0; I < Count; ++I)
			{
				const FStaticMeshTriangle& T = Input[I];
				const UBOOL Mapped = Layout || (Keep && INT(Channel) < T.NumUVs &&
					T.UVs[0][Channel] != T.UVs[1][Channel] && T.UVs[1][Channel] != T.UVs[2][Channel] &&
					T.UVs[2][Channel] != T.UVs[0][Channel]);
				if (!HasSelection && Degenerate(T))
				{
					(Mapped ? RemovedExisting : RemovedGenerate) = TRUE;
					continue;
				}
				(Mapped ? Existing : Generate).Add(T, SourceChannel);
			}
			LOD.RawTriangles.Unlock();
			if ((RemovedGenerate && !Generate.Triangles.Num()) || (RemovedExisting && !Existing.Triangles.Num()))
				return FALSE;

			FindAdjacency(Generate, FALSE, SourceChannel, FALSE);
			FindAdjacency(Existing, TRUE, SourceChannel, Layout);
			const UINT Size = Layout ? UINT(Mesh->LightMapResolution ? Mesh->LightMapResolution : 256) : 1024;
			const EditorUVAtlas::FOptions Options = {Size, Layout ? 2.0f : Size * Gutter * 0.01f,
				UseStretch ? 0 : Charts, Stretch, HasSelection ? Selected->GetTypedData() : NULL,
				HasSelection ? (UINT)Selected->Num() : 0, HasSelection != FALSE, Layout ? NULL : &UpdateProgress};
			const INT Result = EditorUVAtlas::Pack(Generate.View(), Existing.View(), Options, Charts, Stretch);
			if (Result < 0)
			{
				appDebugMessagef(TEXT("UV atlas generation failed (0x%08x)."), Result);
				return FALSE;
			}

			const INT NumChannels = Max<INT>(OldChannels, Channel + 1);
			LOD.RawTriangles.Lock(LOCK_READ_WRITE);
			FStaticMeshTriangle* Dest = (FStaticMeshTriangle*)LOD.RawTriangles.Realloc(
				Generate.Triangles.Num() + Existing.Triangles.Num());
			Store(Generate, Dest, Channel, NumChannels, Border * 0.01f);
			Store(Existing, Dest, Channel, NumChannels, Border * 0.01f);
			LOD.RawTriangles.Unlock();
			Mesh->Build();
			return TRUE;
		}
	}

	UBOOL LayoutUVs(UStaticMesh* StaticMesh, UINT LODIndex, UINT TexCoordIndex)
	{
		UINT Charts = 0;
		FLOAT Stretch = 0;
		return BuildAtlas(StaticMesh, LODIndex, TexCoordIndex, TRUE, TRUE, 0, 0, TRUE, NULL, Charts, Stretch);
	}

	UBOOL GenerateUVs(UStaticMesh* StaticMesh, UINT LODIndex, UINT TexCoordIndex, UBOOL Keep,
		FLOAT MinChartSpacingPercent, FLOAT BorderSpacingPercent, UBOOL UseStretch,
		const TArray<INT>* SelectedEdges, UINT& MaxCharts, FLOAT& MaxDesiredStretch)
	{
		return BuildAtlas(StaticMesh, LODIndex, TexCoordIndex, FALSE, Keep, MinChartSpacingPercent,
			BorderSpacingPercent, UseStretch, SelectedEdges, MaxCharts, MaxDesiredStretch);
	}
}
#endif
#endif
